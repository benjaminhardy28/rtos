// SPI1/SPI2 master driver, backed by ST's LL SPI driver (third_party/stm32f1xx_ll).
// GPIO setup is hand-rolled (CRL/CRH) since no LL GPIO driver is vendored --
// the F1 GPIO register set is small enough that it isn't worth pulling in.
//
// CS is a plain push-pull GPIO output, not the SPI peripheral's hardware NSS:
// LL_SPI_NSS_SOFT frees the NSS pin, so spi_transfer() can toggle CS by hand
// around each call and callers don't need to manage it themselves.
#include "spi.h"
#include "stm32f1xx.h"
#include "stm32f1xx_ll_spi.h"
#include "stm32f1xx_ll_bus.h"
#include "stm32f1xx_ll_rcc.h"
#include <stddef.h>

// CRL covers pins 0-7, 4 config bits (CNF:MODE) per pin.
// MODE=11 (output, 50MHz), CNF=00 (general-purpose push-pull) -- used for CS.
// MODE=11, CNF=10 (alternate-function push-pull) -- used for SCK/MOSI.
// MODE=00, CNF=01 (input floating) -- used for MISO.
#define GPIOA_CRL_CS_MASK    (0xFu << 16) // PA4
#define GPIOA_CRL_CS_OUT     (0x3u << 16)
#define GPIOA_CRL_SCK_MASK   (0xFu << 20) // PA5
#define GPIOA_CRL_SCK_AF     (0xBu << 20)
#define GPIOA_CRL_MISO_MASK  (0xFu << 24) // PA6
#define GPIOA_CRL_MISO_IN    (0x4u << 24)
#define GPIOA_CRL_MOSI_MASK  (0xFu << 28) // PA7
#define GPIOA_CRL_MOSI_AF    (0xBu << 28)

// CRH covers pins 8-15, same bit encoding as CRL.
#define GPIOB_CRH_CS_MASK    (0xFu << 16) // PB12
#define GPIOB_CRH_CS_OUT     (0x3u << 16)
#define GPIOB_CRH_SCK_MASK   (0xFu << 20) // PB13
#define GPIOB_CRH_SCK_AF     (0xBu << 20)
#define GPIOB_CRH_MISO_MASK  (0xFu << 24) // PB14
#define GPIOB_CRH_MISO_IN    (0x4u << 24)
#define GPIOB_CRH_MOSI_MASK  (0xFu << 28) // PB15
#define GPIOB_CRH_MOSI_AF    (0xBu << 28)

#define CS_PIN_BUS1 (1u << 4)
#define CS_PIN_BUS2 (1u << 12)

static SPI_TypeDef *spi_regs(spi_bus_t bus)
{
    return (bus == SPI_BUS_1) ? SPI1 : SPI2;
}

static void cs_set(spi_bus_t bus, int high)
{
    if (bus == SPI_BUS_1) {
        GPIOA->BSRR = high ? CS_PIN_BUS1 : (CS_PIN_BUS1 << 16);
    } else {
        GPIOB->BSRR = high ? CS_PIN_BUS2 : (CS_PIN_BUS2 << 16);
    }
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
    uint32_t pclk_hz;

    LL_RCC_GetSystemClocksFreq(&clocks);

    if (bus == SPI_BUS_1) {
        LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_GPIOA | LL_APB2_GRP1_PERIPH_SPI1);
        GPIOA->CRL = (GPIOA->CRL & ~(GPIOA_CRL_CS_MASK | GPIOA_CRL_SCK_MASK | GPIOA_CRL_MISO_MASK | GPIOA_CRL_MOSI_MASK))
                     | GPIOA_CRL_CS_OUT | GPIOA_CRL_SCK_AF | GPIOA_CRL_MISO_IN | GPIOA_CRL_MOSI_AF;
        pclk_hz = clocks.PCLK2_Frequency;
    } else {
        LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_GPIOB);
        LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_SPI2);
        GPIOB->CRH = (GPIOB->CRH & ~(GPIOB_CRH_CS_MASK | GPIOB_CRH_SCK_MASK | GPIOB_CRH_MISO_MASK | GPIOB_CRH_MOSI_MASK))
                     | GPIOB_CRH_CS_OUT | GPIOB_CRH_SCK_AF | GPIOB_CRH_MISO_IN | GPIOB_CRH_MOSI_AF;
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
