// Platform glue between our spi.c and Bosch's official BMI270 Sensor API
#include "imu.h"
#include "bmi2.h"
#include "bmi270.h"
#include "../../include/os/bench.h"
#include "../../include/os/semaphore.h"
#include "stm32f4xx.h"
#include "stm32f4xx_ll_bus.h"
#include "stm32f4xx_ll_gpio.h"
#include <stddef.h>
#include <stdint.h>

// Non-static so it's easy to inspect from GDB after a failure (chip_id,
// info, aps_status, ...) without needing more ad-hoc globals.
struct bmi2_dev g_imu_dev;

#define IMU_READ_WRITE_LEN 32u // chunk size for the config upload -- must fit platform_{read,write}'s buffers below

// INT1 -> PA1, EXTI line 1 (EXTI1_IRQn == 7, see arch/arm_cm/startup.c).
// GPIO setup goes through the vendored LL GPIO driver; SYSCFG/EXTI have no
// LL driver vendored (only gpio/bus/rcc/spi/usart/i2c are), so those two are
// driven through the CMSIS device header's register structs directly.
#define IMU_INT1_PIN 1u // PA1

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
    spi_transfer(bus, tx, rx, total);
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
    LL_AHB1_GRP1_EnableClock(LL_AHB1_GRP1_PERIPH_GPIOA);
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);

    LL_GPIO_SetPinMode(GPIOA, LL_GPIO_PIN_1, LL_GPIO_MODE_INPUT);
    // idle-low until the chip is configured and driving the pin, avoids spurious edges
    LL_GPIO_SetPinPull(GPIOA, LL_GPIO_PIN_1, LL_GPIO_PULL_DOWN);

    // EXTICR[0] covers lines 0-3, 4 bits/line, value 0 == port A (also the
    // reset default, written explicitly here for clarity).
    SYSCFG->EXTICR[0] &= ~SYSCFG_EXTICR1_EXTI1;

    EXTI->RTSR |= EXTI_RTSR_TR1; // trigger on rising edge
    EXTI->FTSR &= ~EXTI_FTSR_TR1;
    EXTI->IMR |= EXTI_IMR_MR1;   // unmask

    NVIC_EnableIRQ(EXTI1_IRQn);
}

volatile uint32_t g_imu_int1_cycle;

void EXTI1_IRQHandler(void)
{
    g_imu_int1_cycle = os_bench_clock_now(); // stamp first so the reading excludes as little of the wake path as possible
    EXTI->PR = EXTI_PR_PR1; // w1c: clears the pending bit
    os_sem_give(&g_imu_data_ready);
}

int imu_init(spi_bus_t bus)
{
    spi_config_t cfg = {
        .baud_hz = 2000000u, // lands on /64 = 1.3125MHz actual (84MHz APB2, see spi.c's baud_prescaler) -- the F411 port confirmed this sensor setup working at ~1.5MHz + 1600Hz gyro ODR, well under the BMI270's 10MHz SPI max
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
    // ~625us budget between INT1 pulses at 1600Hz gyro ODR. Disabling it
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
    // each snapshot we read is then at most ~625us stale instead of ~5ms.
    sens_cfg[0].cfg.acc.odr = BMI2_ACC_ODR_200HZ;
    sens_cfg[0].cfg.acc.range = BMI2_ACC_RANGE_8G;
    sens_cfg[0].cfg.acc.bwp = BMI2_ACC_NORMAL_AVG4;
    sens_cfg[0].cfg.acc.filter_perf = BMI2_PERF_OPT_MODE;

    sens_cfg[1].cfg.gyr.odr = BMI2_GYR_ODR_1600HZ;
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
    // will fire at the OR of accel (200Hz) and gyro (800Hz) events, not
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
