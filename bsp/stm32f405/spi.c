// SPI1/SPI2 master driver, backed by ST's LL SPI driver (third_party/stm32f4xx_ll)
// -- same structure as the F103 port's spi.c, but GPIO setup goes through the
// LL GPIO driver too: unlike F1, an LL GPIO driver is vendored for F4, so
// there's no need for the hand-rolled MODER/AFR pokes the F411 port used.
//
// Pin assignments are carried over unchanged from the other boards: SPI1 on
// PA4(CS)/PA5(SCK)/PA6(MISO)/PA7(MOSI), SPI2 on PB12(CS)/PB13(SCK)/PB14(MISO)/
// PB15(MOSI) -- both live on AF5 (RM0090 Table 9).
//
// CS is a plain push-pull GPIO output, not the SPI peripheral's hardware NSS:
// LL_SPI_NSS_SOFT frees the NSS pin, so spi_transfer() can toggle CS by hand
// around each call and callers don't need to manage it themselves.
#include "spi.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_spi.h"
#include "stm32f4xx_ll_gpio.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_rcc.h"
#include <stddef.h>

static SPI_TypeDef *spi_regs(spi_bus_t bus)
{
    return (bus == SPI_BUS_1) ? SPI1 : SPI2;
}

static void cs_set(spi_bus_t bus, int high)
{
    GPIO_TypeDef *gpio = (bus == SPI_BUS_1) ? GPIOA : GPIOB;
    uint32_t pin = (bus == SPI_BUS_1) ? LL_GPIO_PIN_4 : LL_GPIO_PIN_12;

    if (high) {
        LL_GPIO_SetOutputPin(gpio, pin);
    } else {
        LL_GPIO_ResetOutputPin(gpio, pin);
    }
}

// Configures one SPI pin: mode (output for CS, alternate for SCK/MISO/MOSI)
// plus very-high output speed -- reset default is Low, bumped for the same
// reason as the F411 port: rules out marginal edge rates on a breadboard as
// a cause of intermittent corruption during long bursts. MISO still needs AF
// mode, not plain input -- the peripheral (not the GPIO block) reads it via
// the AF route.
static void spi_pin_init(GPIO_TypeDef *gpio, uint32_t pin, uint32_t mode)
{
    LL_GPIO_SetPinMode(gpio, pin, mode);
    if (mode == LL_GPIO_MODE_ALTERNATE) {
        if (pin <= LL_GPIO_PIN_7) {
            LL_GPIO_SetAFPin_0_7(gpio, pin, LL_GPIO_AF_5);
        } else {
            LL_GPIO_SetAFPin_8_15(gpio, pin, LL_GPIO_AF_5);
        }
    }
    LL_GPIO_SetPinSpeed(gpio, pin, LL_GPIO_SPEED_FREQ_VERY_HIGH);
}

// Picks the smallest prescaler (= fastest clock) that doesn't exceed baud_hz.
static uint32_t baud_prescaler(uint32_t pclk_hz, uint32_t baud_hz)
{
    static const uint32_t dividers[]  = {2, 4, 8, 16, 32, 64, 128, 256};
    static const uint32_t ll_values[] = {
        LL_SPI_BAUDRATEPRESCALER_DIV2,   LL_SPI_BAUDRATEPRESCALER_DIV4,
        LL_SPI_BAUDRATEPRESCALER_DIV8,   LL_SPI_BAUDRATEPRESCALER_DIV16,
        LL_SPI_BAUDRATEPRESCALER_DIV32,  LL_SPI_BAUDRATEPRESCALER_DIV64,
        LL_SPI_BAUDRATEPRESCALER_DIV128, LL_SPI_BAUDRATEPRESCALER_DIV256,
    };
    uint32_t i;

    for (i = 0; i < 7u; i++) {
        if (pclk_hz / dividers[i] <= baud_hz) {
            return ll_values[i];
        }
    }
    return ll_values[7];
}

void spi_init(spi_bus_t bus, const spi_config_t *cfg)
{
    LL_RCC_ClocksTypeDef clocks;
    LL_SPI_InitTypeDef init;
    GPIO_TypeDef *gpio;
    uint32_t pclk_hz;

    LL_RCC_GetSystemClocksFreq(&clocks);

    if (bus == SPI_BUS_1) {
        LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
        LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SPI1);
        gpio = GPIOA;
        spi_pin_init(gpio, LL_GPIO_PIN_4, LL_GPIO_MODE_OUTPUT);    // CS
        spi_pin_init(gpio, LL_GPIO_PIN_5, LL_GPIO_MODE_ALTERNATE); // SCK
        spi_pin_init(gpio, LL_GPIO_PIN_6, LL_GPIO_MODE_ALTERNATE); // MISO
        spi_pin_init(gpio, LL_GPIO_PIN_7, LL_GPIO_MODE_ALTERNATE); // MOSI
        pclk_hz = clocks.PCLK2_Frequency;
    } else {
        LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOB);
        LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_SPI2);
        gpio = GPIOB;
        spi_pin_init(gpio, LL_GPIO_PIN_12, LL_GPIO_MODE_OUTPUT);    // CS
        spi_pin_init(gpio, LL_GPIO_PIN_13, LL_GPIO_MODE_ALTERNATE); // SCK
        spi_pin_init(gpio, LL_GPIO_PIN_14, LL_GPIO_MODE_ALTERNATE); // MISO
        spi_pin_init(gpio, LL_GPIO_PIN_15, LL_GPIO_MODE_ALTERNATE); // MOSI
        pclk_hz = clocks.PCLK1_Frequency;
    }

    cs_set(bus, 1); // idle high

    init.TransferDirection = LL_SPI_FULL_DUPLEX;
    init.Mode              = LL_SPI_MODE_MASTER;
    init.DataWidth          = LL_SPI_DATAWIDTH_8BIT;
    init.ClockPolarity      = cfg->cpol ? LL_SPI_POLARITY_HIGH : LL_SPI_POLARITY_LOW;
    init.ClockPhase         = cfg->cpha ? LL_SPI_PHASE_2EDGE : LL_SPI_PHASE_1EDGE;
    init.NSS                = LL_SPI_NSS_SOFT;
    init.BaudRate           = baud_prescaler(pclk_hz, cfg->baud_hz);
    init.BitOrder           = cfg->lsb_first ? LL_SPI_LSB_FIRST : LL_SPI_MSB_FIRST;
    init.CRCCalculation     = LL_SPI_CRCCALCULATION_DISABLE;
    init.CRCPoly            = 7u;

    LL_SPI_Init(spi_regs(bus), &init);
    LL_SPI_Enable(spi_regs(bus));
}

void spi_transfer(spi_bus_t bus, const uint8_t *tx, uint8_t *rx, uint32_t len)
{
    SPI_TypeDef *spi = spi_regs(bus);
    uint32_t i;
    uint8_t byte;

    cs_set(bus, 0);
    for (i = 0; i < len; i++) {
        while (!LL_SPI_IsActiveFlag_TXE(spi)) {}
        LL_SPI_TransmitData8(spi, tx ? tx[i] : 0xFFu);

        while (!LL_SPI_IsActiveFlag_RXNE(spi)) {}
        byte = LL_SPI_ReceiveData8(spi);
        if (rx) {
            rx[i] = byte;
        }
    }
    while (LL_SPI_IsActiveFlag_BSY(spi)) {}
    cs_set(bus, 1);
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

// See spi.h -- always 0 on this board.
volatile uint32_t g_spi1_dma_wait_cycles;
