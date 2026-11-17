// SPI1/SPI2 master driver, hand-rolled register access -- no LL driver is
// vendored for F4 yet (third_party/stm32f4xx_ll doesn't exist in this tree),
// so this talks to GPIO/SPI registers directly, same style as clock.c.
// Register addresses/offsets below were checked against ST's actual
// cmsis_device_f4 stm32f411xe.h, not reconstructed from memory alone.
//
// Pin assignments are carried over unchanged from the Blue Pill wiring:
// SPI1 on PA4(CS)/PA5(SCK)/PA6(MISO)/PA7(MOSI), SPI2 on
// PB12(CS)/PB13(SCK)/PB14(MISO)/PB15(MOSI) -- both chips default these same
// peripherals to the same physical pins. What differs from F1 is purely the
// *mechanism* for selecting the function on a pin: MODER+AFR instead of
// CRL/CRH, and AHB1 for GPIO clocks instead of APB2. The SPI peripheral's
// own CR1/CR2/SR/DR register layout is unchanged across the whole STM32
// family, so that part looks just like the F103 driver did.
//
// CS is a plain push-pull GPIO output, not the SPI peripheral's hardware
// NSS: software NSS management (CR1.SSM=1, SSI=1) frees the NSS pin, so
// spi_transfer() can toggle CS by hand around each call and callers don't
// need to manage it themselves.
#include "spi.h"
#include "../../include/os/semaphore.h"
#include "../../include/os/bench.h"
#include <stddef.h>

#define RCC_AHB1ENR (*(volatile uint32_t *)0x40023830u)
#define RCC_APB1ENR (*(volatile uint32_t *)0x40023840u)
#define RCC_APB2ENR (*(volatile uint32_t *)0x40023844u)

#define RCC_AHB1ENR_GPIOAEN (1u << 0)
#define RCC_AHB1ENR_GPIOBEN (1u << 1)
#define RCC_AHB1ENR_DMA2EN  (1u << 22)
#define RCC_APB1ENR_SPI2EN  (1u << 14)
#define RCC_APB2ENR_SPI1EN  (1u << 12)

// GPIOx register block -- same layout for every bank, only the base differs.
typedef struct {
    volatile uint32_t MODER;
    volatile uint32_t OTYPER;
    volatile uint32_t OSPEEDR;
    volatile uint32_t PUPDR;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t LCKR;
    volatile uint32_t AFR[2]; // AFR[0] = AFRL (pins 0-7), AFR[1] = AFRH (pins 8-15)
} gpio_regs_t;

#define GPIOA ((gpio_regs_t *)0x40020000u)
#define GPIOB ((gpio_regs_t *)0x40020400u)

// SPIx register block -- same layout for SPI1/SPI2, only the base differs.
// (I2SCFGR/I2SPR follow TXCRCR in the real device header; omitted here since
// nothing below touches them.)
typedef struct {
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SR;
    volatile uint32_t DR;
} spi_regs_t;

#define SPI1_REGS ((spi_regs_t *)0x40013000u)
#define SPI2_REGS ((spi_regs_t *)0x40003800u)

#define SPI_CR1_CPHA     (1u << 0)
#define SPI_CR1_CPOL     (1u << 1)
#define SPI_CR1_MSTR     (1u << 2)
#define SPI_CR1_BR_SHIFT 3u
#define SPI_CR1_SPE      (1u << 6)
#define SPI_CR1_LSBFIRST (1u << 7)
#define SPI_CR1_SSI      (1u << 8)
#define SPI_CR1_SSM      (1u << 9)

#define SPI_SR_RXNE (1u << 0)
#define SPI_SR_TXE  (1u << 1)
#define SPI_SR_BSY  (1u << 7)

#define SPI_CR2_RXDMAEN (1u << 0)
#define SPI_CR2_TXDMAEN (1u << 1)

// DMA2 Stream2 (SPI1_RX) / Stream3 (SPI1_TX), both channel 3 -- RM0383's
// DMA2 request mapping table, confirmed against ST's own AN4031 example
// (same pairing). Hand-rolled register access like the rest of this file;
// no generic DMA abstraction since spi1_transfer_dma() below is the only
// user and it only ever drives these two streams.
typedef struct {
    volatile uint32_t CR;
    volatile uint32_t NDTR;
    volatile uint32_t PAR;
    volatile uint32_t M0AR;
    volatile uint32_t M1AR;
    volatile uint32_t FCR;
} dma_stream_regs_t;

#define DMA2_BASE    0x40026400u
#define DMA2_LIFCR   (*(volatile uint32_t *)(DMA2_BASE + 0x08u)) // low interrupt flag clear register (covers streams 0-3)
#define DMA2_STREAM2 ((dma_stream_regs_t *)(DMA2_BASE + 0x10u + 2u * 0x18u))
#define DMA2_STREAM3 ((dma_stream_regs_t *)(DMA2_BASE + 0x10u + 3u * 0x18u))

#define DMA_SxCR_EN       (1u << 0)
#define DMA_SxCR_DIR_M2P  (1u << 6)  // 01: memory-to-peripheral (TX stream only; RX stream wants 00, peripheral-to-memory)
#define DMA_SxCR_TCIE     (1u << 4)
#define DMA_SxCR_MINC     (1u << 10)
#define DMA_SxCR_CHSEL_3  (3u << 25) // channel select field is bits 25:27

// Clears all 5 status flags (FEIF/DMEIF/TEIF/HTIF/TCIF) for one stream in
// LIFCR -- each stream owns a 6-bit group (1 reserved bit) starting at
// bit 16*(stream-2) within streams 2-3's half of the register.
#define DMA_LIFCR_STREAM2_MASK (0x3Fu << 16)
#define DMA_LIFCR_STREAM3_MASK (0x3Fu << 22)
#define DMA_LIFCR_CTCIF2       (1u << 21)

#define NVIC_ISER1              (*(volatile uint32_t *)0xE000E104u) // covers IRQ32-63
#define DMA2_STREAM2_IRQ_BIT    (1u << (58u - 32u))                 // DMA2_Stream2_IRQn == 58

// Given to by DMA2_Stream2_IRQHandler when the RX stream's transfer
// completes -- spi1_transfer_dma() blocks on this instead of busy-polling
// SPI->SR the way spi_transfer() does.
static os_sem_t g_spi1_dma_done;

// Wall-clock cycles spent inside os_sem_take(&g_spi1_dma_done) on the last
// call -- i.e. how long the calling task was off-core while the DMA ran,
// the window freed up for other tasks to use. Non-static/exposed via
// spi.h so imu_task.c can print it, same as imu.c's g_imu_int1_cycle.
volatile uint32_t g_spi1_dma_wait_cycles;

#define GPIO_MODE_OUTPUT (1u)
#define GPIO_MODE_AF     (2u)
#define GPIO_AF5_SPI     (5u) // RM0383 Table 9: SPI1/SPI2 both live on AF5
#define GPIO_SPEED_VERY_HIGH (3u) // reset default is 0 (Low speed) -- bumped to rule out
                                  // marginal edge rates on a breadboard as a cause of
                                  // intermittent corruption during long bursts (bmi270
                                  // BMI2_E_CONFIG_LOAD)

#define CS_PIN_BUS1 (1u << 4)  // PA4
#define CS_PIN_BUS2 (1u << 12) // PB12

static spi_regs_t *spi_regs(spi_bus_t bus)
{
    return (bus == SPI_BUS_1) ? SPI1_REGS : SPI2_REGS;
}

static void cs_set(spi_bus_t bus, int high)
{
    if (bus == SPI_BUS_1) {
        GPIOA->BSRR = high ? CS_PIN_BUS1 : (CS_PIN_BUS1 << 16);
    } else {
        GPIOB->BSRR = high ? CS_PIN_BUS2 : (CS_PIN_BUS2 << 16);
    }
}

static void gpio_set_mode(gpio_regs_t *gpio, uint32_t pin, uint32_t mode)
{
    gpio->MODER = (gpio->MODER & ~(0x3u << (pin * 2u))) | (mode << (pin * 2u));
}

static void gpio_set_af(gpio_regs_t *gpio, uint32_t pin, uint32_t af)
{
    uint32_t idx = pin / 8u;  // 0 = AFRL (pins 0-7), 1 = AFRH (pins 8-15)
    uint32_t shift = (pin % 8u) * 4u;

    gpio->AFR[idx] = (gpio->AFR[idx] & ~(0xFu << shift)) | (af << shift);
}

static void gpio_set_speed(gpio_regs_t *gpio, uint32_t pin, uint32_t speed)
{
    gpio->OSPEEDR = (gpio->OSPEEDR & ~(0x3u << (pin * 2u))) | (speed << (pin * 2u));
}

// Picks the smallest prescaler (= fastest clock) that doesn't exceed baud_hz.
// SPI_CR1.BR encodes identically across the whole STM32 family: field value
// == table index (000 = /2 ... 111 = /256).
static uint32_t baud_prescaler(uint32_t pclk_hz, uint32_t baud_hz)
{
    static const uint32_t dividers[] = {2, 4, 8, 16, 32, 64, 128, 256};
    uint32_t i;

    for (i = 0; i < 7u; i++) {
        if (pclk_hz / dividers[i] <= baud_hz) {
            return i;
        }
    }
    return 7u;
}

void spi_init(spi_bus_t bus, const spi_config_t *cfg)
{
    gpio_regs_t *gpio;
    uint32_t cs_pin, sck_pin, miso_pin, mosi_pin;
    uint32_t pclk_hz;

    // PCLK2 (APB2, feeds SPI1) == HCLK on this board's clock config (APB2
    // prescaler /1, see bsp/stm32f411/clock.c); PCLK1 (APB1, feeds SPI2) ==
    // HCLK/2 (APB1 prescaler /2). Hardcoded here rather than read back from
    // RCC_CFGR -- there's only the one clock_init() on this board, and if
    // its prescaler choice ever changes this must change with it.
    if (bus == SPI_BUS_1) {
        RCC_AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
        RCC_APB2ENR |= RCC_APB2ENR_SPI1EN;
        gpio = GPIOA;
        cs_pin = 4; sck_pin = 5; miso_pin = 6; mosi_pin = 7;
        pclk_hz = OS_CPU_HZ;

        // DMA2 Stream2/3 back spi1_transfer_dma() -- set up here rather
        // than lazily in that function since it's a one-shot per-bus init,
        // same as the GPIO/SPI clock enables right above.
        RCC_AHB1ENR |= RCC_AHB1ENR_DMA2EN;
        os_sem_init(&g_spi1_dma_done, 0);
        NVIC_ISER1 |= DMA2_STREAM2_IRQ_BIT;
    } else {
        RCC_AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
        RCC_APB1ENR |= RCC_APB1ENR_SPI2EN;
        gpio = GPIOB;
        cs_pin = 12; sck_pin = 13; miso_pin = 14; mosi_pin = 15;
        pclk_hz = OS_CPU_HZ / 2u;
    }

    gpio_set_mode(gpio, cs_pin, GPIO_MODE_OUTPUT);
    gpio_set_mode(gpio, sck_pin, GPIO_MODE_AF);
    gpio_set_mode(gpio, miso_pin, GPIO_MODE_AF);
    gpio_set_mode(gpio, mosi_pin, GPIO_MODE_AF);
    gpio_set_af(gpio, sck_pin, GPIO_AF5_SPI);
    gpio_set_af(gpio, miso_pin, GPIO_AF5_SPI); // MISO still needs AF mode, not plain input -- the
    gpio_set_af(gpio, mosi_pin, GPIO_AF5_SPI);  // peripheral (not the GPIO block) reads it via the AF route
    gpio_set_speed(gpio, cs_pin, GPIO_SPEED_VERY_HIGH);
    gpio_set_speed(gpio, sck_pin, GPIO_SPEED_VERY_HIGH);
    gpio_set_speed(gpio, miso_pin, GPIO_SPEED_VERY_HIGH);
    gpio_set_speed(gpio, mosi_pin, GPIO_SPEED_VERY_HIGH);

    cs_set(bus, 1); // idle high

    spi_regs(bus)->CR1 = (cfg->cpol ? SPI_CR1_CPOL : 0u)
                       | (cfg->cpha ? SPI_CR1_CPHA : 0u)
                       | SPI_CR1_MSTR
                       | (baud_prescaler(pclk_hz, cfg->baud_hz) << SPI_CR1_BR_SHIFT)
                       | (cfg->lsb_first ? SPI_CR1_LSBFIRST : 0u)
                       | SPI_CR1_SSM | SPI_CR1_SSI; // software NSS -- CS handled by hand above
    spi_regs(bus)->CR1 |= SPI_CR1_SPE;
}

void spi_transfer(spi_bus_t bus, const uint8_t *tx, uint8_t *rx, uint32_t len)
{
    spi_regs_t *spi = spi_regs(bus);
    uint32_t i;
    uint8_t byte;

    cs_set(bus, 0);
    for (i = 0; i < len; i++) {
        while (!(spi->SR & SPI_SR_TXE)) {}
        spi->DR = tx ? tx[i] : 0xFFu; // DFF=0 (8-bit frame, the reset default): hardware only shifts out the low byte

        while (!(spi->SR & SPI_SR_RXNE)) {}
        byte = (uint8_t)spi->DR;
        if (rx) {
            rx[i] = byte;
        }
    }
    while (spi->SR & SPI_SR_BSY) {}
    cs_set(bus, 1);
}

// Fires when DMA2 Stream2 (SPI1_RX) finishes writing the last received
// byte to memory -- at that point the whole transfer is done (the RX
// side can't complete a byte before its final bit has actually been
// shifted in over MISO, unlike the TX side which can signal "complete"
// one byte-time early). spi1_transfer_dma() still checks SPI->SR.BSY
// before releasing CS, same as spi_transfer(), as cheap insurance.
void DMA2_Stream2_IRQHandler(void)
{
    DMA2_LIFCR = DMA_LIFCR_CTCIF2;
    os_sem_give(&g_spi1_dma_done);
}

void spi1_transfer_dma(const uint8_t *tx, uint8_t *rx, uint32_t len)
{
    spi_regs_t *spi = SPI1_REGS;
    dma_stream_regs_t *rx_stream = DMA2_STREAM2;
    dma_stream_regs_t *tx_stream = DMA2_STREAM3;

    cs_set(SPI_BUS_1, 0);

    // Streams must be disabled before their config registers can be
    // rewritten; EN is hardware-cleared on completion, but disable+wait
    // explicitly anyway rather than assume the previous call already left
    // it clear.
    rx_stream->CR &= ~DMA_SxCR_EN;
    while (rx_stream->CR & DMA_SxCR_EN) {}
    tx_stream->CR &= ~DMA_SxCR_EN;
    while (tx_stream->CR & DMA_SxCR_EN) {}
    DMA2_LIFCR = DMA_LIFCR_STREAM2_MASK | DMA_LIFCR_STREAM3_MASK;

    rx_stream->PAR  = (uint32_t)(uintptr_t)&spi->DR;
    rx_stream->M0AR = (uint32_t)(uintptr_t)rx;
    rx_stream->NDTR = len;
    rx_stream->CR   = DMA_SxCR_CHSEL_3 | DMA_SxCR_MINC | DMA_SxCR_TCIE; // DIR left at 00: peripheral-to-memory

    tx_stream->PAR  = (uint32_t)(uintptr_t)&spi->DR;
    tx_stream->M0AR = (uint32_t)(uintptr_t)tx;
    tx_stream->NDTR = len;
    tx_stream->CR   = DMA_SxCR_CHSEL_3 | DMA_SxCR_MINC | DMA_SxCR_DIR_M2P;

    rx_stream->CR |= DMA_SxCR_EN;
    tx_stream->CR |= DMA_SxCR_EN;

    spi->CR2 |= SPI_CR2_RXDMAEN;
    spi->CR2 |= SPI_CR2_TXDMAEN; // last: SPI->SR.TXE is already set (idle bus), so this kicks the first byte out immediately

    uint32_t wait_start = os_bench_clock_now();
    os_sem_take(&g_spi1_dma_done);
    g_spi1_dma_wait_cycles = os_bench_clock_now() - wait_start;

    spi->CR2 &= ~(SPI_CR2_RXDMAEN | SPI_CR2_TXDMAEN);

    while (spi->SR & SPI_SR_BSY) {}
    cs_set(SPI_BUS_1, 1);
}

void spi_write(spi_bus_t bus, const uint8_t *tx, uint32_t len)
{
    spi_transfer(bus, tx, NULL, len);
}

void spi_read(spi_bus_t bus, uint8_t *rx, uint32_t len)
{
    spi_transfer(bus, NULL, rx, len);
}

// "used" keeps this past --gc-sections -- nothing in the firmware calls it,
// it's only ever invoked manually from GDB.
__attribute__((used)) uint8_t spi_loopback_byte(spi_bus_t bus, uint8_t tx)
{
    uint8_t rx = 0;
    spi_transfer(bus, &tx, &rx, 1);
    return rx;
}
