#include "imu_state.h"
#include "../include/os/mutex.h"
#include <string.h>

static os_mutex_t g_imu_mutex;
static imu_sample_state_t g_imu;

void imu_state_init(void)
{
    os_mutex_init(&g_imu_mutex);
    memset(&g_imu, 0, sizeof(g_imu));
}

void imu_state_publish(const double specific_force_mps2[3], const double angular_rate_radps[3],
                        uint32_t sequence, uint64_t capture_us, bool valid)
{
    imu_sample_state_t s = {
        .specific_force_mps2 = { specific_force_mps2[0], specific_force_mps2[1], specific_force_mps2[2] },
        .angular_rate_radps = { angular_rate_radps[0], angular_rate_radps[1], angular_rate_radps[2] },
        .sequence = sequence,
        .capture_us = capture_us,
        .present = true,
        .valid = valid,
    };

    os_mutex_lock(&g_imu_mutex);
    g_imu = s;
    os_mutex_unlock(&g_imu_mutex);
}

void imu_state_read(imu_sample_state_t *out)
{
    os_mutex_lock(&g_imu_mutex);
    *out = g_imu;
    os_mutex_unlock(&g_imu_mutex);
}
