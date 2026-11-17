// USART1 driver. RX is interrupt-driven: at 115200 baud, bytes arrive every
// ~87us, far faster than this RTOS's 1ms tick can poll for, so
// USART1_IRQHandler pushes each received byte into a ring buffer that a task
// drains at its own pace (see uart_read_byte()). This is the only
// SPSC-between-ISR-and-task buffer in the project; it follows the same
// wr_off/rd_off pattern as kernel/rtt.c and kernel/lfqueue.c.
//
// Backed by ST's LL USART driver (third_party/stm32f4xx_ll), same structure
// as the F103 port's uart.c -- GPIO goes through the LL GPIO driver since,
// unlike F1, one is vendored for F4. LL_USART_Init() derives BRR from the
// live RCC state via LL_RCC_GetSystemClocksFreq(), so this works under both
// HW=0 (HSI) and HW=1 (PLL) builds without hardcoding PCLK2.
#include "uart.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_usart.h"
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_rcc.h"
#include "../../arch/arm_cm/port.h"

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

void uart_init(uint32_t baud_hz)
{
    LL_USART_InitTypeDef init;

    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_USART1);

    // On F4, RX is AF mode too (not F1-style input floating) -- the USART
    // peripheral reads the pin via the AF route. USART1 lives on AF7
    // (RM0090 Table 9).
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_9, LL_GPIO_MODE_ALTERNATE);  // PA9 = TX
    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_10, LL_GPIO_MODE_ALTERNATE); // PA10 = RX
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_9, LL_GPIO_AF_7);
    LL_GPIO_SetAFPin_8_15(GPIOA, LL_GPIO_PIN_10, LL_GPIO_AF_7);

    init.BaudRate = baud_hz;
    init.DataWidth = LL_USART_DATAWIDTH_8B;
    init.StopBits = LL_USART_STOPBITS_1;
    init.Parity = LL_USART_PARITY_NONE;
    init.TransferDirection = LL_USART_DIRECTION_TX_RX;
    init.HardwareFlowControl = LL_USART_HWCONTROL_NONE;
    init.OverSampling = LL_USART_OVERSAMPLING_16;

    // LL_USART_Init() silently no-ops if the peripheral is already enabled
    // (only applies config while disabled) -- harmless on the very first
    // call, but without this, a later re-init (e.g. uart_baud_scan() trying
    // a new baud) would be ignored entirely and the old config would stick.
    LL_USART_Disable(USART1);
    g_rx_wr = 0u; // drop anything buffered under the old baud -- disabled, so safe against the ISR here
    g_rx_rd = 0u;
    LL_USART_Init(USART1, &init);
    LL_USART_Enable(USART1);

    LL_USART_EnableIT_RXNE(USART1);
    NVIC_EnableIRQ(USART1_IRQn);
}

void uart_write(const uint8_t *data, uint32_t len)
{
    uint32_t i;

    for (i = 0; i < len; i++) {
        while (!LL_USART_IsActiveFlag_TXE(USART1)) {}
        LL_USART_TransmitData8(USART1, data[i]);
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
    // F1). IsActiveFlag_* is non-destructive (just reads SR), so snapshot all
    // four before deciding anything -- calling the separate ClearFlag_*
    // helpers here instead would each do their OWN extra DR read, silently
    // consuming the byte before reaching ReceiveData8() below.
    ore = LL_USART_IsActiveFlag_ORE(USART1);
    fe = LL_USART_IsActiveFlag_FE(USART1);
    ne = LL_USART_IsActiveFlag_NE(USART1);
    rxne = LL_USART_IsActiveFlag_RXNE(USART1);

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
        byte = LL_USART_ReceiveData8(USART1);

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
