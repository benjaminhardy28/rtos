// USART1 driver. RX is interrupt-driven: at 115200 baud, bytes arrive every
// ~87us, far faster than this RTOS's 1ms tick can poll for, so
// USART1_IRQHandler pushes each received byte into a ring buffer that a task
// drains at its own pace (see uart_read_byte()). This is the only
// SPSC-between-ISR-and-task buffer in the project; it follows the same
// wr_off/rd_off pattern as kernel/rtt.c and kernel/lfqueue.c.
//
// Hand-rolled register access, same reasoning as spi.c: no LL/CMSIS F4
// vendor headers exist in this tree yet. Register addresses/offsets and the
// USART1 NVIC IRQ number (37) were checked against ST's actual
// cmsis_device_f4 stm32f411xe.h, not reconstructed from memory alone --
// a wrong IRQ number here wouldn't fail to build, it would just silently
// never fire.
#include "uart.h"
#include "../../arch/arm_cm/port.h"

#define RCC_AHB1ENR (*(volatile uint32_t *)0x40023830u)
#define RCC_APB2ENR (*(volatile uint32_t *)0x40023844u)

#define RCC_AHB1ENR_GPIOAEN (1u << 0)
#define RCC_APB2ENR_USART1EN (1u << 4)

// GPIOx register block -- same layout as spi.c's, see there for field notes.
typedef struct {
    volatile uint32_t MODER;
    volatile uint32_t OTYPER;
    volatile uint32_t OSPEEDR;
    volatile uint32_t PUPDR;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t LCKR;
    volatile uint32_t AFR[2];
} gpio_regs_t;

#define GPIOA ((gpio_regs_t *)0x40020000u)

// USART1 register block.
typedef struct {
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
} usart_regs_t;

#define USART1_REGS ((usart_regs_t *)0x40011000u)

#define USART_SR_FE   (1u << 1)
#define USART_SR_NE   (1u << 2)
#define USART_SR_ORE  (1u << 3)
#define USART_SR_RXNE (1u << 5)
#define USART_SR_TXE  (1u << 7)

#define USART_CR1_RE     (1u << 2)
#define USART_CR1_TE     (1u << 3)
#define USART_CR1_RXNEIE (1u << 5)
#define USART_CR1_UE     (1u << 13)

#define GPIO_MODE_AF   (2u)
#define GPIO_AF7_USART (7u) // RM0383 Table 9: USART1/2/3 all live on AF7

#define NVIC_ISER1       (*(volatile uint32_t *)0xE000E104u) // covers IRQ32-63
#define USART1_IRQ_BIT   (1u << 5)                            // USART1_IRQn == 37 -> bit (37-32) in ISER1

#define UART_RX_BUF_SIZE 128u

static volatile uint8_t g_rx_buf[UART_RX_BUF_SIZE];
static volatile uint32_t g_rx_wr; // written only by USART1_IRQHandler
static volatile uint32_t g_rx_rd; // written only by uart_read_byte()

// Diagnostics -- inspect in GDB to tell "nothing is arriving" (wiring/baud)
// apart from "bytes arrive but never form a valid frame" (parser/protocol).
volatile uint32_t g_uart_isr_byte_count;  // bumped once per byte actually captured
volatile uint32_t g_uart_overrun_count;   // bumped on ORE (we couldn't drain fast enough)
volatile uint32_t g_uart_framing_error_count; // bumped on FE -- usually means baud mismatch, not noise
volatile uint32_t g_uart_noise_error_count;   // bumped on NE
volatile uint8_t  g_uart_last_byte;       // most recent byte received, regardless of buffer state

static void gpio_set_mode(gpio_regs_t *gpio, uint32_t pin, uint32_t mode)
{
    gpio->MODER = (gpio->MODER & ~(0x3u << (pin * 2u))) | (mode << (pin * 2u));
}

static void gpio_set_af(gpio_regs_t *gpio, uint32_t pin, uint32_t af)
{
    uint32_t idx = pin / 8u;
    uint32_t shift = (pin % 8u) * 4u;

    gpio->AFR[idx] = (gpio->AFR[idx] & ~(0xFu << shift)) | (af << shift);
}

// USARTDIV = fck / (16 * baud), fck = PCLK2 here (USART1 is on APB2), stored
// as a 12.4 fixed-point value (BRR = mantissa<<4 | fraction). Worked in
// hundredths to round to the nearest 1/16th without floating point --
// same result ST's LL driver's UART_DIV_SAMPLING16 macro computes.
static uint32_t usart_brr(uint32_t pclk_hz, uint32_t baud_hz)
{
    uint32_t div100 = (25u * pclk_hz) / (4u * baud_hz); // USARTDIV * 100
    uint32_t mantissa = div100 / 100u;
    uint32_t fraction = ((div100 - mantissa * 100u) * 16u + 50u) / 100u;

    if (fraction >= 16u) {
        mantissa += 1u;
        fraction -= 16u;
    }
    return (mantissa << 4) | fraction;
}

void uart_init(uint32_t baud_hz)
{
    RCC_AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC_APB2ENR |= RCC_APB2ENR_USART1EN;

    gpio_set_mode(GPIOA, 9u, GPIO_MODE_AF);  // PA9 = TX
    gpio_set_mode(GPIOA, 10u, GPIO_MODE_AF); // PA10 = RX
    gpio_set_af(GPIOA, 9u, GPIO_AF7_USART);
    gpio_set_af(GPIOA, 10u, GPIO_AF7_USART);

    // Disable before reconfiguring -- without this, a later re-init (e.g.
    // uart_baud_scan() trying a new baud) would be ignored entirely and the
    // old config would stick, same reasoning as the F103 driver's
    // LL_USART_Disable() call.
    USART1_REGS->CR1 &= ~USART_CR1_UE;
    g_rx_wr = 0u; // drop anything buffered under the old baud -- disabled, so safe against the ISR here
    g_rx_rd = 0u;

    // PCLK2 == HCLK on this board's clock config (APB2 prescaler /1, see
    // bsp/stm32f411/clock.c) -- hardcoded here rather than read back from
    // RCC_CFGR, same tradeoff as spi.c's pclk_hz.
    USART1_REGS->BRR = usart_brr(OS_CPU_HZ, baud_hz);
    // 8 data bits, no parity, 1 stop bit, oversample-by-16 are all the CR1/CR2
    // reset defaults -- only RE/TE/RXNEIE/UE need setting.
    USART1_REGS->CR1 = USART_CR1_RE | USART_CR1_TE | USART_CR1_RXNEIE | USART_CR1_UE;

    NVIC_ISER1 |= USART1_IRQ_BIT;
}

void uart_write(const uint8_t *data, uint32_t len)
{
    uint32_t i;

    for (i = 0; i < len; i++) {
        while (!(USART1_REGS->SR & USART_SR_TXE)) {}
        USART1_REGS->DR = data[i];
    }
}

// "used" keeps this past --gc-sections -- nothing in the firmware calls it,
// it's only ever invoked manually from GDB.
__attribute__((used)) int uart_write_then_read_echo(uint8_t tx)
{
    uint8_t rx;
    uint32_t timeout;

    uart_write(&tx, 1);

    for (timeout = 0; timeout < 1000000u; timeout++) {
        if (uart_read_byte(&rx)) {
            return (int)rx;
        }
    }
    return -1;
}

int uart_read_byte(uint8_t *out)
{
    uint32_t primask;
    int got = 0;

    primask = os_port_irq_save(); // guards g_rx_rd against USART1_IRQHandler
    if (g_rx_rd != g_rx_wr) {
        *out = g_rx_buf[g_rx_rd];
        g_rx_rd = (g_rx_rd + 1u == UART_RX_BUF_SIZE) ? 0u : (g_rx_rd + 1u);
        got = 1;
    }
    os_port_irq_restore(primask);

    return got;
}

void USART1_IRQHandler(void)
{
    uint32_t next;
    uint8_t byte;
    uint32_t ore, fe, ne, rxne;

    // ORE/FE/NE/PE and RXNE all clear together on a single DR read (same as
    // F1). IsActiveFlag-equivalent reads here are non-destructive (just SR),
    // so snapshot all four before deciding anything -- clearing each
    // separately would each do their OWN extra DR read, silently consuming
    // the byte before reaching the real read below.
    ore = USART1_REGS->SR & USART_SR_ORE;
    fe = USART1_REGS->SR & USART_SR_FE;
    ne = USART1_REGS->SR & USART_SR_NE;
    rxne = USART1_REGS->SR & USART_SR_RXNE;

    if (ore) {
        g_uart_overrun_count++;
    }
    if (fe) {
        g_uart_framing_error_count++;
    }
    if (ne) {
        g_uart_noise_error_count++;
    }

    // Read DR whenever ANY of these is set, not only when RXNE alone reads
    // true. Gating the clear on RXNE alone assumed it's always set
    // alongside ORE/FE/NE -- if that assumption is ever wrong, the
    // unclaired flag re-triggers the interrupt immediately and forever
    // (a permanent storm, not just a missed byte), so clear unconditionally
    // instead of relying on that assumption.
    if (ore || fe || ne || rxne) {
        byte = (uint8_t)USART1_REGS->DR;

        if (rxne) {
            g_uart_last_byte = byte;
            g_uart_isr_byte_count++;

            next = (g_rx_wr + 1u == UART_RX_BUF_SIZE) ? 0u : (g_rx_wr + 1u);
            if (next != g_rx_rd) {
                g_rx_buf[g_rx_wr] = byte;
                g_rx_wr = next;
            } // else: buffer full, drop it -- already read out of DR above
        }
    }
}
