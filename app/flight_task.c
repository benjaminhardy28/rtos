// Runs the Simulink/MATLAB Coder generated nav half of the multirate
// flight controller (flight/) once per 5ms cycle. This is nav only --
// NavResult.controller.signed_motor_demand is always zero now ("navigation
// has no motor outputs" per flight_nav.c); real motor demand comes from
// the fast rate/PID loop, not yet built (see TODO.md's multirate section).
// No command source exists yet, so this feeds a hardcoded HOLD command.
#include "flight_task.h"
#include "imu_state.h"
#include "range_flow_state.h"
#include "debug_print.h"
#include "../include/os/tick.h"
#include "../include/os/clock_us.h"
#include "flight_nav.h"
#include <string.h>
#include <stdbool.h>
#include <stdint.h>

#define FLIGHT_STEP_US        5000u
#define FLIGHT_HOLD_HEIGHT_M  0.5
#define FLIGHT_STATUS_PERIOD  200u // ~once/sec at 200Hz

// How long before a slot boundary the snapshot is taken. flight_nav_step
// requires imu.capture_us <= scheduled, and at 3.2kHz gyro ODR a new sample
// lands every ~312us -- snapshotting after the boundary would almost always
// hand it a too-new sample and fault INVALID_IMU. Two ticks of lead keeps
// the snapshot strictly before the boundary even with 1ms wake granularity;
// the sample is then at most ~2.3ms old at delivery, well inside the 10ms
// max_imu_age_us budget.
#define FLIGHT_SNAPSHOT_LEAD_US 2000u

static NavContext g_flight_ctx;

static void print_flight_error(FlightError e)
{
    dbg_print_field_u32("flight_error:", (uint32_t)e);
    dbg_puts("\r\n");
}

// Waits for imu_task to have produced at least one valid sample. Without
// this, the very first flight_nav_step() call would see imu.present ==
// false and permanently fault the context (flight_nav_step has no "try
// again next cycle" tolerance, see flight_nav.c's fault() calls).
static void wait_for_first_imu_sample(void)
{
    imu_sample_state_t imu;

    for (;;) {
        imu_state_read(&imu);
        if (imu.present && imu.valid) {
            return;
        }
        os_delay_ticks(os_ticks_from_ms(10));
    }
}

static void build_snapshot(FlightSnapshot *snapshot)
{
    imu_sample_state_t imu;
    range_sample_t range;
    flow_sample_t flow;

    imu_state_read(&imu);
    range_flow_read(&range, &flow);

    memset(snapshot, 0, sizeof(*snapshot));

    snapshot->specific_force_mps2[0] = imu.specific_force_mps2[0];
    snapshot->specific_force_mps2[1] = imu.specific_force_mps2[1];
    snapshot->specific_force_mps2[2] = imu.specific_force_mps2[2];
    snapshot->angular_rate_radps[0] = imu.angular_rate_radps[0];
    snapshot->angular_rate_radps[1] = imu.angular_rate_radps[1];
    snapshot->angular_rate_radps[2] = imu.angular_rate_radps[2];
    snapshot->imu.present = imu.present;
    snapshot->imu.valid = imu.valid;
    snapshot->imu.sequence = imu.sequence;
    snapshot->imu.capture_us = imu.capture_us;

    snapshot->beam_range_m = range.value_m;
    snapshot->normalized_flow_radps[0] = flow.value_radps[0];
    snapshot->normalized_flow_radps[1] = flow.value_radps[1];
    snapshot->range.present = range.present;
    snapshot->range.valid = range.valid;
    snapshot->range.sequence = range.sequence;
    snapshot->range.capture_us = range.capture_us;
    snapshot->flow.present = flow.present;
    snapshot->flow.valid = flow.valid;
    snapshot->flow.sequence = flow.sequence;
    snapshot->flow.capture_us = flow.capture_us;
}

// issued_us = scheduled_us, not the current time. flight_nav_step()
// rejects cmd->issued_us > scheduled, and the real clock reading
// (delivered) is always at or after scheduled by construction, so
// stamping this with "now" would fault every single cycle.
static void build_hold_command(FlightCommand *command, uint64_t scheduled_us)
{
    memset(command, 0, sizeof(*command));
    command->valid = true;
    command->issued_us = scheduled_us;
    command->mode = FLIGHT_HOLD;
    command->height_m = FLIGHT_HOLD_HEIGHT_M;
    command->velocity_ne_mps[0] = 0.0;
    command->velocity_ne_mps[1] = 0.0;
}

static void print_status(uint32_t cycle_count, const NavResult *result)
{
    dbg_puts("=== flight_task status ===\r\n");
    dbg_print_field_u32("cycle:", cycle_count);
    dbg_print_field_u32("mode:", (uint32_t)result->controller.mode);
    dbg_print_field_u32("demand_valid:", result->demand_valid);
    dbg_print_field_u32("warnings:", result->measurement_warnings);
    dbg_puts("\r\n");
}

void flight_task(void *arg)
{
    FlightConfig config;
    FlightSnapshot snapshot;
    FlightError err;
    uint32_t cycle_count = 0u;
    bool fault_logged = false;

    (void)arg;

    wait_for_first_imu_sample();

    flight_default_config(&config);
    // PLACEHOLDER: accepting the generated defaults as-is, no independent
    // review of the compiled initial conditions has actually happened.
    config.compiled_initial_conditions_verified = true;

    // Tick 0's slot IS the epoch (scheduled == epoch_us + 0*5000), and
    // flight_nav_step requires that slot's IMU sample to satisfy
    // epoch <= capture_us <= scheduled -- i.e. captured at exactly the
    // epoch instant. So the epoch is defined by the sample, not the other
    // way round: snapshot, anchor epoch_us to that capture time, reset,
    // and step tick 0 immediately. (The generated default epoch of 0 ==
    // "boot time zero" is what faulted every first step with
    // MISSED_DEADLINE on real hardware: delivered_us was already seconds
    // past the tick-0 slot by the time the task first ran.)
    //
    // Retried, because tick 0 can legitimately miss its 5ms deadline
    // during sensor spin-up: the BMI270 gyro takes tens of ms to start
    // streaming after enable, and until it does INT1 only pulses at the
    // 200Hz accel rate -- publishes arrive a full 5.0ms apart, so a
    // snapshot can be about to expire the moment it's taken (observed on
    // hardware: tick 0 faulted with epoch == the first-ever sample).
    // Nothing has run yet on a tick-0 failure, so re-anchoring on a
    // fresh sample with a clean reset is semantically safe.
    {
        uint32_t attempts = 0u;

        for (;;) {
            FlightCommand command;
            NavResult result;
            uint64_t delivered_us;

            build_snapshot(&snapshot);
            config.epoch_us = snapshot.imu.capture_us;

            err = flight_nav_reset(&g_flight_ctx, &config);
            if (err != FLIGHT_OK) {
                dbg_puts("flight_nav_reset failed\r\n");
                print_flight_error(err);
                for (;;) {
                    os_delay_ticks(os_ticks_from_ms(1000));
                }
            }

            delivered_us = os_clock_us_now();
            build_hold_command(&command, config.epoch_us);
            err = flight_nav_step(&g_flight_ctx, config.epoch_us, delivered_us,
                                  &snapshot, &command, &result);
            attempts++;
            if (err == FLIGHT_OK) {
                break;
            }
            if (attempts >= 100u) {
                dbg_puts("flight tick 0 never fit its slot, giving up\r\n");
                print_flight_error(err);
                for (;;) {
                    os_delay_ticks(os_ticks_from_ms(1000));
                }
            }
            os_delay_ticks(1); // let a fresh IMU sample land, then re-anchor
        }

        dbg_print_field_u32("flight_anchor_attempts:", attempts);
        dbg_puts("\r\n");
        cycle_count = 1u;
    }

    for (;;) {
        FlightCommand command;
        NavResult result;
        uint64_t scheduled_us;
        uint64_t delivered_us;

        if (g_flight_ctx.faulted) {
            if (!fault_logged) {
                dbg_puts("flight context faulted, halting further steps\r\n");
                fault_logged = true;
            }
            os_delay_ticks(os_ticks_from_ms(1000));
            continue;
        }

        // Slot boundaries are anchored to the us clock, not to a free-
        // running 5-tick delay: next_tick only advances on a successful
        // step, so scheduled_us is exact, and sleeping until the boundary
        // (instead of sleeping a fixed 5ms) means late wakeups don't
        // accumulate into the MISSED_DEADLINE drift noted in TODO.md.
        scheduled_us = g_flight_ctx.config.epoch_us + g_flight_ctx.next_tick * (uint64_t)FLIGHT_STEP_US;

        // Sleep to just before the boundary, then snapshot while the
        // slot's capture window is still open (see FLIGHT_SNAPSHOT_LEAD_US).
        while (os_clock_us_now() + (uint64_t)FLIGHT_SNAPSHOT_LEAD_US < scheduled_us) {
            os_delay_ticks(1);
        }
        build_snapshot(&snapshot);

        // Cross the boundary: delivered_us must land in
        // [scheduled, scheduled+5000). 1ms wake granularity leaves ample
        // margin, no busy-wait needed.
        while ((delivered_us = os_clock_us_now()) < scheduled_us) {
            os_delay_ticks(1);
        }

        build_hold_command(&command, scheduled_us);

        err = flight_nav_step(&g_flight_ctx, scheduled_us, delivered_us, &snapshot, &command, &result);
        cycle_count++;

        if (err != FLIGHT_OK) {
            dbg_puts("flight_nav_step error\r\n");
            print_flight_error(err);
            continue;
        }

        if ((cycle_count % FLIGHT_STATUS_PERIOD) == 0u) {
            print_status(cycle_count, &result);
        }
    }
}
