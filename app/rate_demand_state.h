#pragma once

// Rate-to-motor-service handoff mailbox (README scheduler contract step
// 6). The RateStatus travels WITH the demand because the motor service
// can only judge a demand via flight_demand_current(status, demand,
// handoff_us) -- a demand without its producing status is unusable, and
// a latched fault must supersede the previously published demand
// immediately (pinned in flight/tests/test_handoff.c). Same
// mutex-guarded single-copy pattern as imu_state.h, newest wins.
#include "flight_rate.h"
#include <stdint.h>

typedef struct {
    RateDemand demand;
    RateStatus status;      // from the flight_rate_step that produced demand
    uint64_t published_us;  // when the rate task published (latency accounting)
    uint32_t sequence;      // increments per publish; 0 == never published
} rate_demand_state_t;

void rate_demand_state_init(void);

// Called by the rate task after EVERY flight_rate_step -- including
// HELD and FAULT results, which is exactly how the motor side learns to
// keep holding or to stop.
void rate_demand_publish(const RateDemand *demand, RateStatus status,
                         uint64_t published_us);

// Called by the motor service at each handoff. Gate the actual ESC
// write on flight_demand_current(out->status, &out->demand, handoff_us)
// AND the application arming state -- expiry must also be enforced here
// independently, in case the rate task stops being scheduled at all.
void rate_demand_read(rate_demand_state_t *out);
