#ifndef FLIGHT_RATE_H
#define FLIGHT_RATE_H
#include "flight_nav.h"
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { RATE_2KHZ=2000, RATE_4KHZ=4000 } RateProfile;
typedef enum { RATE_UPDATED, RATE_HELD, RATE_INVALID, RATE_FAULT } RateStatus;
typedef struct {
    bool valid;
    uint64_t capture_us;
    float body_rad_s[3]; /* filtered body p,q,r, calibrated and anti-aliased upstream */
} RateGyro;
typedef struct {
    double normalized_thrust[4];
    uint64_t capture_us, expires_us; /* strictly before expires_us at motor handoff */
    unsigned skipped_slots;
} RateDemand;
typedef struct {
    uint64_t epoch_us, last_slot, last_capture, last_delivery, last_nav;
    uint32_t period_us;
    float integral[2], filter[2], ref[4];
    RateDemand last;
    bool fault, started, nav_valid, called;
} RateContext;
bool flight_demand_current(RateStatus status,const RateDemand *out,uint64_t handoff_us);
bool flight_rate_reset(RateContext *ctx, RateProfile profile, uint64_t epoch_us);
bool flight_rate_reference(RateContext *ctx,uint64_t nav_tick_us,FlightError nav_error,const NavResult *nav);
RateStatus flight_rate_step(RateContext *ctx,uint64_t scheduled_us,uint64_t delivered_us,const RateGyro *gyro,RateDemand *out);
#ifdef __cplusplus
}
#endif
#endif

