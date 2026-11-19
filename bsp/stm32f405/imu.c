// ICM42688P/ICM42605 gyro+accel driver -- register-level, hand-written. No
// vendor sensor API exists for this chip the way Bosch's does for the
// BMI270, so unlike the other boards' imu.c (thin glue over bmi2.c/
// bmi270.c), this one owns the full register sequence itself.
//
// This is the gyro on the BETAFPV "F4 2-3S 20A AIO FC V1" (Betaflight
// target BETAFPVF405): SPI1 (PA4 CS/PA5 SCK/PA6 MISO/PA7 MOSI, matching
// spi.c's SPI_BUS_1, confirmed against unified-targets' BEFH-BETAFPVF405
// resource list), INT1 on PC4/EXTI4 (NOT PA1/EXTI1 like the BMI270 boards --
// see EXTI4_IRQHandler below and arch/arm_cm/startup.c's weak alias for it).
//
// Register addresses/bit values below were checked against Bosch^H^H
// against Betaflight's own accgyro_spi_icm426xx.c/.h and PX4's
// InvenSense_ICM42688P_registers.hpp (both real, shipped drivers for this
// exact chip), not reconstructed from memory alone -- this chip has no
// RTT/SWD available on this board to debug a wrong register value against.
#include "imu.h"
#include "../../include/os/bench.h"
#include "../../include/os/semaphore.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include <stddef.h>
#include <stdint.h>

// All registers used here live in bank 0 (the power-on-reset default bank),
// so no REG_BANK_SEL writes are needed -- confirmed against both reference
// drivers above.
#define ICM_RA_DEVICE_CONFIG   0x11u
#define ICM_RA_INT_CONFIG      0x14u
#define ICM_RA_TEMP_DATA1      0x1Du
#define ICM_RA_ACCEL_DATA_X1   0x1Fu
#define ICM_RA_GYRO_DATA_X1    0x25u
#define ICM_RA_PWR_MGMT0       0x4Eu
#define ICM_RA_GYRO_CONFIG0    0x4Fu
#define ICM_RA_ACCEL_CONFIG0   0x50u
#define ICM_RA_INT_SOURCE0     0x65u
#define ICM_RA_WHO_AM_I        0x75u

#define ICM_DEVICE_CONFIG_SOFT_RESET (1u << 0)

// Low-noise mode for both sensors (bits[3:2]=gyro, bits[1:0]=accel, 11b each).
#define ICM_PWR_MGMT0_GYRO_LN  (3u << 2)
#define ICM_PWR_MGMT0_ACCEL_LN (3u << 0)

// FS_SEL fields: gyro bits[7:5], accel bits[6:5] (betaflight/PX4 agree on
// both). ODR field: bits[3:0] on both config registers; value 6 = 1kHz is
// the only ODR encoding independently confirmed against both references
// (betaflight's odrLUT maps ODR_CONFIG_1K -> 6) -- used for both sensors
// here rather than guessing at other rate encodings.
#define ICM_GYRO_FS_SEL_2000_DPS  (0u << 5)
#define ICM_ACCEL_FS_SEL_8G       (1u << 5)
#define ICM_ODR_1KHZ              6u

// INT_CONFIG: bit2=INT1_MODE (0=pulsed), bit1=INT1_DRIVE_CIRCUIT (1=push-pull),
// bit0=INT1_POLARITY (1=active-high). Pulsed + non-latched (no INT_CONFIG0
// write needed -- its reset default already selects "clear on status bit
// read", the same self-clearing behavior the BMI270 boards get from
// BMI2_INT_NON_LATCH).
#define ICM_INT1_MODE_PULSED          (0u << 2)
#define ICM_INT1_DRIVE_CIRCUIT_PP     (1u << 1)
#define ICM_INT1_POLARITY_ACTIVE_HIGH (1u << 0)

#define ICM_INT_SOURCE0_UI_DRDY_INT1_EN (1u << 3)

#define ICM42688P_WHO_AM_I 0x47u // this board's two gyro options both confirmed
#define ICM42605_WHO_AM_I  0x42u // against their respective datasheets

#define ICM_READ_BIT 0x80u

#define IMU_INT1_PIN 4u // PC4

// Given to by EXTI4_IRQHandler on every ICM42688P/ICM42605 data-ready pulse.
// imu_task blocks on this via imu_wait_for_sample() instead of polling on
// the OS tick.
static os_sem_t g_imu_data_ready;
static spi_bus_t g_imu_bus;

static void icm_write_reg(uint8_t reg, uint8_t val)
{
    uint8_t tx[2] = { (uint8_t)(reg & 0x7Fu), val };

    spi_transfer(g_imu_bus, tx, NULL, 2);
}

static void icm_read_regs(uint8_t reg, uint8_t *data, uint32_t len)
{
    uint8_t tx[1 + 12]; // 12 == largest burst read used below (accel+gyro)
    uint8_t rx[1 + 12];
    uint32_t i;

    tx[0] = (uint8_t)(reg | ICM_READ_BIT);
    for (i = 1; i <= len; i++) {
        tx[i] = 0xFFu;
    }
    // DMA frees imu_task's core for other tasks instead of spin-polling
    // SPI->SR for the whole transfer -- see spi.h's comment on
    // spi1_transfer_dma(). Only wired up for SPI1 (DMA2 Stream2/3), same
    // as bsp/stm32f411/imu.c's platform_read().
    if (g_imu_bus == SPI_BUS_1) {
        spi1_transfer_dma(tx, rx, 1u + len);
    } else {
        spi_transfer(g_imu_bus, tx, rx, 1u + len);
    }
    for (i = 0; i < len; i++) {
        data[i] = rx[1 + i];
    }
}

static uint8_t icm_read_reg(uint8_t reg)
{
    uint8_t val;

    icm_read_regs(reg, &val, 1);
    return val;
}

// No OS tick delay here -- imu_init() may run before anything guarantees
// the scheduler/tick is far enough along, same reasoning as the BMI270
// boards' platform_delay_us: busy-wait on the DWT cycle counter instead.
static void icm_delay_us(uint32_t period_us)
{
    uint32_t start = os_bench_clock_now();
    uint32_t cycles = period_us * (OS_CPU_HZ / 1000000u);

    while ((os_bench_clock_now() - start) < cycles) {}
}

// PC4 as EXTI4, rising edge (ICM42688P INT1 configured active-high
// push-pull below) -- must run before the sensors are enabled so the MCU
// is already armed by the time the chip starts pulsing.
static void imu_int_gpio_init(void)
{
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOC);
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);

    LL_GPIO_SetPinMode(GPIOC, LL_GPIO_PIN_4, LL_GPIO_MODE_INPUT);
    // idle-low until the chip is configured and driving the pin, avoids spurious edges
    LL_GPIO_SetPinPull(GPIOC, LL_GPIO_PIN_4, LL_GPIO_PULL_DOWN);

    // EXTICR[1] (SYSCFG_EXTICR2) covers lines 4-7, 4 bits/line; value 2 ==
    // port C (0=A, 1=B, 2=C, ...).
    SYSCFG->EXTICR[1] = (SYSCFG->EXTICR[1] & ~SYSCFG_EXTICR2_EXTI4) | (2u << SYSCFG_EXTICR2_EXTI4_Pos);

    EXTI->RTSR |= EXTI_RTSR_TR4; // trigger on rising edge
    EXTI->FTSR &= ~EXTI_FTSR_TR4;
    EXTI->IMR |= EXTI_IMR_MR4;   // unmask

    NVIC_EnableIRQ(EXTI4_IRQn);
}

void EXTI4_IRQHandler(void)
{
    EXTI->PR = EXTI_PR_PR4; // w1c: clears the pending bit
    os_sem_give(&g_imu_data_ready);
}

int imu_init(spi_bus_t bus)
{
    spi_config_t cfg = {
        // Now that the DMA path (see icm_read_regs()) and real hardware have
        // both been confirmed working at the original conservative 1MHz,
        // bumping the clock the same way the BMI270 boards were tuned
        // (incrementally, not straight to the datasheet's 24MHz max).
        // APB2 = 84MHz here (168MHz HCLK / 2, see clock.c), and
        // baud_prescaler() picks the fastest divisor not exceeding this
        // target: /4 = 21MHz is just under the 24MHz max with little
        // margin, so this targets /8 = 10.5MHz actual -- a safe ~10x
        // improvement over 1MHz with real headroom left on a board whose
        // SPI wiring hasn't been characterized at higher speeds yet.
        .baud_hz = 20000000u,
        .cpol = 0,
        .cpha = 0, // SPI mode 0 -- ICM42688P/ICM42605 support mode 0 and mode 3, picked mode 0
        .lsb_first = 0,
    };
    uint8_t who_am_i;

    g_imu_bus = bus;
    spi_init(bus, &cfg);

    icm_write_reg(ICM_RA_DEVICE_CONFIG, ICM_DEVICE_CONFIG_SOFT_RESET);
    icm_delay_us(2000u); // datasheet: allow ~1ms after soft reset before the chip responds; doubled for margin

    who_am_i = icm_read_reg(ICM_RA_WHO_AM_I);
    if (who_am_i != ICM42688P_WHO_AM_I && who_am_i != ICM42605_WHO_AM_I) {
        return -1;
    }

    // Accel range kept at 8g / 1kHz ODR (same accel range the BMI270 boards
    // use); gyro at full 2000dps / 1kHz ODR. 1kHz is the only ODR encoding
    // independently confirmed against both reference drivers (see the
    // ICM_ODR_1KHZ comment above) -- not tuned for rate-loop latency the
    // way the BMI270 boards' 1600Hz gyro ODR was, that's a follow-up once
    // higher ODR encodings are verified against this chip's actual datasheet.
    icm_write_reg(ICM_RA_GYRO_CONFIG0, (uint8_t)(ICM_GYRO_FS_SEL_2000_DPS | ICM_ODR_1KHZ));
    icm_write_reg(ICM_RA_ACCEL_CONFIG0, (uint8_t)(ICM_ACCEL_FS_SEL_8G | ICM_ODR_1KHZ));

    icm_write_reg(ICM_RA_PWR_MGMT0, (uint8_t)(ICM_PWR_MGMT0_GYRO_LN | ICM_PWR_MGMT0_ACCEL_LN));
    // Datasheet: after leaving OFF for low-noise mode, the gyro needs up to
    // ~45ms before its output is valid (accel settles faster) -- wait the
    // longer of the two before trusting imu_read().
    icm_delay_us(45000u);

    icm_write_reg(ICM_RA_INT_CONFIG, (uint8_t)(ICM_INT1_MODE_PULSED | ICM_INT1_DRIVE_CIRCUIT_PP | ICM_INT1_POLARITY_ACTIVE_HIGH));
    icm_write_reg(ICM_RA_INT_SOURCE0, ICM_INT_SOURCE0_UI_DRDY_INT1_EN);

    os_sem_init(&g_imu_data_ready, 0);
    imu_int_gpio_init();

    return 0;
}

void imu_wait_for_sample(void)
{
    os_sem_take(&g_imu_data_ready);
}

void imu_read(imu_sample_t *out)
{
    uint8_t data[12]; // ACCEL_DATA_X1..GYRO_DATA_Z0, 6 big-endian int16 values back to back

    icm_read_regs(ICM_RA_ACCEL_DATA_X1, data, sizeof(data));

    out->ax = (int16_t)(((uint16_t)data[0] << 8) | data[1]);
    out->ay = (int16_t)(((uint16_t)data[2] << 8) | data[3]);
    out->az = (int16_t)(((uint16_t)data[4] << 8) | data[5]);
    out->gx = (int16_t)(((uint16_t)data[6] << 8) | data[7]);
    out->gy = (int16_t)(((uint16_t)data[8] << 8) | data[9]);
    out->gz = (int16_t)(((uint16_t)data[10] << 8) | data[11]);
}
