#pragma once

// Nav-to-rate handoff mailbox (README scheduler contract step 4): the
// complete NavResult plus its nav-grid scheduled timestamp and the
// FlightError it was produced with -- errors and aborts MUST travel
// through here too, that's what turns "nav died" into "motors stop"
// (see flight/tests/test_handoff.c). Same mutex-guarded single-copy
// pattern as imu_state.h, newest wins: stale control data is worse
// than dropped control data, so there is no queue.
//
// EPOCH NOTE, and why the consumer re-stamps: the README's ideal is one
// common epoch, where nav's scheduled_us values land directly on the
// rate loop's own 5ms reference grid. That is unachievable on real
// hardware here: both epochs must be anchored to measured sample
// capture times (each tick-0 contract demands a sample captured at the
// epoch instant), and the BMI270's ~5% clock drift plus ISR timestamp
// jitter guarantee no later sample lands exactly on nav_epoch + k*5000.
// So the rate task keeps its own gyro-anchored epoch, phase-offset into
// nav's grid, and calls flight_rate_reference() with ITS grid
// timestamps, using the newest mailbox payload -- consuming each
// sequence number at most once. scheduled_us is carried for latency
// accounting and so the consumer can phase-align its epoch.
#include "flight_nav.h"
#include <stdint.h>

typedef struct {
    NavResult result;
    FlightError error;      // from the flight_nav_step that produced result
    uint64_t scheduled_us;  // that step's nav-grid slot timestamp
    uint64_t published_us;  // when the nav task published (latency accounting)
    uint32_t sequence;      // increments per publish; 0 == never published
} nav_result_state_t;

void nav_result_state_init(void);

// Called by the nav task once per 5ms cycle, after flight_nav_step().
void nav_result_publish(const NavResult *result, FlightError error,
                        uint64_t scheduled_us, uint64_t published_us);

// Called by the rate task at each of its own 5ms grid boundaries. The
// caller tracks the last sequence it consumed: unchanged sequence means
// nav is late/dead -- skip the reference refresh and let the library's
// 5500us expiry latch if it persists.
void nav_result_read(nav_result_state_t *out);
