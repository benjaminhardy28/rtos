// Platform glue between our spi.c and Bosch's official BMI270 Sensor API
// (third_party/bmi270_sensor_api) -- the chip reset/DSP-config-upload/
// register-map logic all lives in the vendored bmi2.c/bmi270.c now; this
// file only implements the three callbacks the library calls into
// (read/write/delay_us) and picks our ODR/range/enable settings.
#include "imu.h"
#include "bmi2.h"
#include "bmi270.h"
#include "../../include/os/bench.h"
#include <stddef.h>
#include <stdint.h>

// Non-static so it's easy to inspect from GDB after a failure (chip_id,
// info, aps_status, ...) without needing more ad-hoc globals.
struct bmi2_dev g_imu_dev;

#define IMU_READ_WRITE_LEN 32u // chunk size for the config upload -- must fit platform_{read,write}'s buffers below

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

int imu_init(spi_bus_t bus)
{
    spi_config_t cfg = {
        .baud_hz = 100000u, // temporarily dropped from 500000u to test for a timing-margin issue during config upload (BMI2_E_CONFIG_LOAD) -- BMI270 SPI max is 10MHz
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
    // each snapshot we read is then at most ~1.25ms stale instead of ~5ms.
    sens_cfg[0].cfg.acc.odr = BMI2_ACC_ODR_200HZ;
    sens_cfg[0].cfg.acc.range = BMI2_ACC_RANGE_8G;
    sens_cfg[0].cfg.acc.bwp = BMI2_ACC_NORMAL_AVG4;
    sens_cfg[0].cfg.acc.filter_perf = BMI2_PERF_OPT_MODE;

    sens_cfg[1].cfg.gyr.odr = BMI2_GYR_ODR_800HZ;
    sens_cfg[1].cfg.gyr.range = BMI2_GYR_RANGE_2000;
    sens_cfg[1].cfg.gyr.bwp = BMI2_GYR_NORMAL_MODE;
    sens_cfg[1].cfg.gyr.noise_perf = BMI2_PERF_OPT_MODE;
    sens_cfg[1].cfg.gyr.filter_perf = BMI2_PERF_OPT_MODE;

    rslt = bmi2_set_sensor_config(sens_cfg, 2, &g_imu_dev);
    if (rslt != BMI2_OK) {
        return rslt;
    }

    return bmi2_sensor_enable(sensor_list, 2, &g_imu_dev);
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
