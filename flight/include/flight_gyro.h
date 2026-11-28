#ifndef FLIGHT_GYRO_H
#define FLIGHT_GYRO_H
#include "flight_rate.h"
#ifdef __cplusplus
extern "C" {
#endif
/* Optional nominal 8 kHz input filter, two cascaded two-pole sections. */
typedef struct {
    float coefficients[2][5], z[2][3][2];
    uint64_t last_us;
    bool started, fault;
    uint32_t period_us;
    RateGyro latest;
} GyroContext;
bool flight_gyro_reset(GyroContext *ctx,RateProfile profile);
bool flight_gyro_push(GyroContext *ctx,uint64_t capture_us,const float calibrated_body_rad_s[3]);
#ifdef __cplusplus
}
#endif
#endif
