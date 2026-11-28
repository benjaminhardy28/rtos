// Platform glue between our spi.c and Bosch's official BMI270 Sensor API
#include "imu.h"
#include "bmi2.h"
#include "bmi270.h"
#include "../../include/os/bench.h"
#include "../../include/os/clock_us.h"
#include "../../include/os/semaphore.h"
#include <stddef.h>
#include <stdint.h>

// Non-static so it's easy to inspect from GDB after a failure (chip_id,
// info, aps_status, ...) without needing more ad-hoc globals.
struct bmi2_dev g_imu_dev;

#define IMU_READ_WRITE_LEN 32u // chunk size for the config upload -- must fit platform_{read,write}'s buffers below

// INT1 -> PA1, EXTI line 1 (EXTI1_IRQn == 7, see arch/arm_cm/startup.c).
// Hand-rolled register access, same reasoning as spi.c/uart.c: no LL/CMSIS
// F4 vendor headers are relied on for register layout in this BSP, so the
// addresses/offsets below were checked against ST's actual cmsis_device_f4
// stm32f411xe.h rather than reconstructed from memory alone.
#define RCC_AHB1ENR           (*(volatile uint32_t *)0x40023830u)
#define RCC_APB2ENR           (*(volatile uint32_t *)0x40023844u)
#define RCC_AHB1ENR_GPIOAEN   (1u << 0)
#define RCC_APB2ENR_SYSCFGEN  (1u << 14)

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

typedef struct {
    volatile uint32_t MEMRMP;
    volatile uint32_t PMC;
    volatile uint32_t EXTICR[4];
} syscfg_regs_t;

#define SYSCFG ((syscfg_regs_t *)0x40013800u)

typedef struct {
    volatile uint32_t IMR;
    volatile uint32_t EMR;
    volatile uint32_t RTSR;
    volatile uint32_t FTSR;
    volatile uint32_t SWIER;
    volatile uint32_t PR;
} exti_regs_t;

#define EXTI ((exti_regs_t *)0x40013C00u)

#define NVIC_ISER0        (*(volatile uint32_t *)0xE000E100u) // covers IRQ0-31
#define IMU_INT1_IRQ_BIT  (1u << 7)                            // EXTI1_IRQn == 7

#define IMU_INT1_PIN         1u // PA1
#define GPIO_MODE_INPUT      0u
#define GPIO_PUPD_PULLDOWN   2u // idle-low until the chip is configured and driving the pin, avoids spurious edges

// Given to by EXTI1_IRQHandler on every BMI270 data-ready pulse. imu_task
// blocks on this via imu_wait_for_sample() instead of polling on the OS tick.
static os_sem_t g_imu_data_ready;

static int8_t platform_read(uint8_t reg_addr, uint8_t *data, uint32_t len, void *intf_ptr)
{
    spi_bus_t bus = (spi_bus_t)(intptr_t)intf_ptr;
    uint8_t tx[1 + IMU_READ_WRITE_LEN + 4];
    uint8_t rx[1 + IMU_READ_WRITE_LEN + 4];
    uint32_t total = 1u + len;
    uint32_t i;

    tx[0] = reg_addr; // library already ORs in the SPI read bit before calling us
    for (i = 1; i < total; i++) {
        tx[i] = 0xFFu;
    }
    // DMA frees imu_task's core for the ~312us gyro sample period's other
    // work (tof_flow_task) instead of spin-polling SPI->SR for the whole
    // transfer -- see spi.h's comment on spi1_transfer_dma(). Only wired
    // up for SPI1 (DMA2 Stream2/3); SPI_BUS_2 callers still get the plain
    // polled path.
    if (bus == SPI_BUS_1) {
        spi1_transfer_dma(tx, rx, total);
    } else {
        spi_transfer(bus, tx, rx, total);
    }
    for (i = 0; i < len; i++) {
        data[i] = rx[1 + i];
    }
    return 0;
}

static int8_t platform_write(uint8_t reg_addr, const uint8_t *data, uint32_t len, void *intf_ptr)
{
    spi_bus_t bus = (spi_bus_t)(intptr_t)intf_ptr;
    uint8_t tx[1 + IMU_READ_WRITE_LEN + 4];
    uint32_t i;

    tx[0] = reg_addr;
    for (i = 0; i < len; i++) {
        tx[1 + i] = data[i];
    }
    spi_transfer(bus, tx, NULL, 1 + len);
    return 0;
}

// The library calls this after nearly every register access (2us normally,
// 450us while advanced-power-save is on) -- our tick is 1ms granularity, far
// too coarse, so this busy-waits on the cycle counter instead (same
// DWT_CYCCNT already used by benchmark/bench_clock.c).
static void platform_delay_us(uint32_t period_us, void *intf_ptr)
{
    uint32_t start = os_bench_clock_now();
    uint32_t cycles = period_us * (OS_CPU_HZ / 1000000u);

    (void)intf_ptr;
    while ((os_bench_clock_now() - start) < cycles) {}
}

// PA1 as EXTI1, rising edge (BMI270 INT1 is configured active-high
// push-pull below) -- must run before bmi2_sensor_enable() so the MCU is
// already armed by the time the chip starts pulsing.
static void imu_int_gpio_init(void)
{
    RCC_AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC_APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    GPIOA->MODER &= ~(0x3u << (IMU_INT1_PIN * 2u)); // input mode
    GPIOA->PUPDR = (GPIOA->PUPDR & ~(0x3u << (IMU_INT1_PIN * 2u)))
                 | (GPIO_PUPD_PULLDOWN << (IMU_INT1_PIN * 2u));

    // EXTICR[0] covers lines 0-3, 4 bits/line, value 0 == port A (also the
    // reset default, written explicitly here for clarity).
    SYSCFG->EXTICR[0] &= ~(0xFu << (IMU_INT1_PIN * 4u));

    EXTI->RTSR |= (1u << IMU_INT1_PIN); // trigger on rising edge
    EXTI->FTSR &= ~(1u << IMU_INT1_PIN);
    EXTI->IMR |= (1u << IMU_INT1_PIN);  // unmask

    NVIC_ISER0 |= IMU_INT1_IRQ_BIT;
}

// Timestamp of the most recent INT1 pulse, stamped in the ISR itself so it
// reflects when the sample was actually ready, not when imu_task got
// scheduled to read it -- task-level timestamps jitter by whole scheduling
// slices, which the rate loop's gyro filter spacing gate can't tolerate.
static volatile uint64_t g_imu_drdy_us;

void EXTI1_IRQHandler(void)
{
    EXTI->PR = (1u << IMU_INT1_PIN); // w1c: clears the pending bit
    g_imu_drdy_us = os_clock_us_now(); // ISR-safe: PRIMASK-guarded internally
    os_sem_give(&g_imu_data_ready);
}

uint64_t imu_last_drdy_us(void)
{
    return g_imu_drdy_us;
}

int imu_init(spi_bus_t bus)
{
    spi_config_t cfg = {
        .baud_hz = 8000000u, // lands on /16 = 6.25MHz actual (100MHz APB2, see spi.c's baud_prescaler) -- still well under the BMI270's 10MHz SPI max. Was 3.125MHz (~120us imu_read); the faster read matters for the rate loop: sample capture-to-publish lag is on flight_rate_step's 500us freshness budget, and at 3.125MHz the worst-case age (297us chip sample period + ~150us read/publish) sat exactly on the limit, faulting the step on the slow chip-vs-slot clock beat (~every 5s, F411 bench)
        .cpol = 1,
        .cpha = 1, // SPI mode 3, per BMI270 datasheet
        .lsb_first = 0,
    };
    struct bmi2_sens_config sens_cfg[2];
    uint8_t sensor_list[2] = {BMI2_ACCEL, BMI2_GYRO};
    int8_t rslt;

    spi_init(bus, &cfg);

    g_imu_dev.intf = BMI2_SPI_INTF;
    g_imu_dev.intf_ptr = (void *)(intptr_t)bus;
    g_imu_dev.read = platform_read;
    g_imu_dev.write = platform_write;
    g_imu_dev.delay_us = platform_delay_us;
    g_imu_dev.read_write_len = IMU_READ_WRITE_LEN;

    rslt = bmi270_init(&g_imu_dev);
    if (rslt != BMI2_OK) {
        return rslt;
    }

    // bmi270_init() leaves advanced power save ON (its post-reset default --
    // see bmi2_sec_init()'s comment). While it's on, every bmi2_get_regs()
    // call -- including our per-sample imu_read() -- tacks on a 450us
    // wake-up delay (bmi2.c's BMI2_ENABLE branch), which alone blows the
    // ~312us budget between INT1 pulses at 3200Hz gyro ODR. Disabling it
    // drops that to 2us and is what actually lets imu_task re-block between
    // samples instead of running flat-out and starving tof_flow_task.
    rslt = bmi2_set_adv_power_save(BMI2_DISABLE, &g_imu_dev);
    if (rslt != BMI2_OK) {
        return rslt;
    }

    sens_cfg[0].type = BMI2_ACCEL;
    sens_cfg[1].type = BMI2_GYRO;
    rslt = bmi2_get_sensor_config(sens_cfg, 2, &g_imu_dev);
    if (rslt != BMI2_OK) {
        return rslt;
    }

    // Accel ODR kept lower than gyro's: it's mostly a slow drift reference for
    // attitude estimation here, and running it faster just captures more
    // motor/propeller vibration noise for no benefit. Gyro drives the fast
    // rate loop, so it gets to run ahead of our poll rate (see app.c) --
    // each snapshot we read is then at most ~312us stale instead of ~5ms.
    sens_cfg[0].cfg.acc.odr = BMI2_ACC_ODR_200HZ;
    sens_cfg[0].cfg.acc.range = BMI2_ACC_RANGE_8G;
    sens_cfg[0].cfg.acc.bwp = BMI2_ACC_NORMAL_AVG4;
    sens_cfg[0].cfg.acc.filter_perf = BMI2_PERF_OPT_MODE;

    // 3.2kHz is the BMI270's highest gyro ODR (BMI2_GYR_ODR_3200HZ is the
    // top encoding in bmi2_defs.h -- there is no 6.4kHz mode on this part).
    // Chosen to get as close as this bench board can to the 8kHz the F405
    // drone's ICM42688P will eventually run (see TODO.md's multirate
    // section). Budget: INT1 every 312.5us vs ~120us imu_read at 3.125MHz
    // SPI (DMA-backed, see platform_read above).
    sens_cfg[1].cfg.gyr.odr = BMI2_GYR_ODR_3200HZ;
    sens_cfg[1].cfg.gyr.range = BMI2_GYR_RANGE_2000;
    sens_cfg[1].cfg.gyr.bwp = BMI2_GYR_NORMAL_MODE;
    sens_cfg[1].cfg.gyr.noise_perf = BMI2_PERF_OPT_MODE;
    sens_cfg[1].cfg.gyr.filter_perf = BMI2_PERF_OPT_MODE;

    rslt = bmi2_set_sensor_config(sens_cfg, 2, &g_imu_dev);
    if (rslt != BMI2_OK) {
        return rslt;
    }

    // INT1 pulses on every new accel/gyro sample (non-latched: the chip
    // clears it itself once the data registers are read, no INT_STATUS
    // read required). This is what the EXTI line on the MCU side will
    // wake imu_task from, instead of imu_task polling on the OS tick.
    // Note BMI2_DRDY_INT is a single combined "data ready" bit -- INT1
    // will fire at the OR of accel (200Hz) and gyro (3200Hz) events, not
    // just gyro, since both sensors are enabled below.
    struct bmi2_int_pin_config int_cfg = {
        .pin_type = BMI2_INT1,
        .int_latch = BMI2_INT_NON_LATCH,
        .pin_cfg[0] = {
            .lvl = BMI2_INT_ACTIVE_HIGH,
            .od = BMI2_INT_PUSH_PULL,
            .output_en = BMI2_INT_OUTPUT_ENABLE,
            .input_en = BMI2_INT_INPUT_DISABLE,
        },
    };
    rslt = bmi2_set_int_pin_config(&int_cfg, &g_imu_dev);
    if (rslt != BMI2_OK) {
        return rslt;
    }

    rslt = bmi2_map_data_int(BMI2_DRDY_INT, BMI2_INT1, &g_imu_dev);
    if (rslt != BMI2_OK) {
        return rslt;
    }

    os_sem_init(&g_imu_data_ready, 0);
    imu_int_gpio_init();

    return bmi2_sensor_enable(sensor_list, 2, &g_imu_dev);
}

// imu_init() must have succeeded first. Blocks until the next BMI270
// INT1 pulse (accel or gyro data-ready, whichever comes first).
void imu_wait_for_sample(void)
{
    os_sem_take(&g_imu_data_ready);
}

void imu_read(imu_sample_t *out)
{
    struct bmi2_sens_data data;

    (void)bmi2_get_sensor_data(&data, &g_imu_dev);

    out->ax = data.acc.x;
    out->ay = data.acc.y;
    out->az = data.acc.z;
    out->gx = data.gyr.x;
    out->gy = data.gyr.y;
    out->gz = data.gyr.z;
}
