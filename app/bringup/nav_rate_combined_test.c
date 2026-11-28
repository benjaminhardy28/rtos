// First SIMULTANEOUS run of both halves of the multirate flight
// controller on one scheduler -- until now nav (flight_nav_step, 200Hz)
// and rate/PID (flight_rate_step, 2kHz) only ever met their deadlines in
// separate apps (see rate_loop_test.c and app/app.c). This is the
// integration risk called out in TODO.md: nav's ~1.1ms step burst vs the
// rate loop's 250us delivery window.
//
// Priority layout, and why it isn't negotiable:
//  - rate  HIGH, alone:   delivery contract is now-slot <= 250us and
//                         same-priority tasks don't preempt each other
//                         here -- proven in rate_loop_test (fault after
//                         ~27k slots with imu sharing HIGH).
//  - imu   MEDIUM, alone: nav's ~1.1ms step at the same level would sit
//                         on 3-4 gyro publishes (312us apart) without
//                         preemption; a >1ms publish gap is two stale
//                         rate slots in a row == contract fault. At
//                         MEDIUM, imu preempts nav mid-step instead.
//  - nav   LOW:           preempted by both fast loops, so its step
//                         stretches in wall time -- whether it still fits
//                         the 5ms grid is exactly what this test measures.
//                         Shares LOW with tof_flow/cpu_stats (both are
//                         ~idle), matching the task set of the nav soak.
//
// The nav->rate reference handoff is NOT wired here (that mailbox doesn't
// exist yet, and nav runs FLIGHT_MODE_ABORT on this bench anyway -- no
// range sensor, so demand_valid never goes true). The rate loop tracks
// the same synthetic reference as rate_loop_test.c. This test validates
// scheduling coexistence only, not the nav-generated-reference data path.
//
// F411-only, same as rate_loop_test. Build:
//   make build BOARD=stm32f411 APP_SRC=app/bringup/nav_rate_combined_test.c
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "../../include/os/clock_us.h"
#include "../../include/os/bench.h"
#include "../../include/os/mutex.h"
#include "../../include/os/semaphore.h"
#include "../debug_print.h"
#include "../imu_task.h"
#include "../imu_state.h"
#include "../range_flow_state.h"
#include "../tof_flow_task.h"
#include "../cpu_stats_task.h"
#include "flight_rate.h"
#include "flight_gyro.h"
#include "flight_nav.h"
#include "imu.h"        // bsp: imu_last_drdy_us()
#include "rate_timer.h" // bsp: TIM2 2kHz wake
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// ---------------------------------------------------------------------
// Rate half -- copied from rate_loop_test.c, unchanged in behavior. See
// that file for the full rationale on each constant and ordering rule.
// ---------------------------------------------------------------------

#define RATE_PERIOD_US      500u
#define NAV_PERIOD_US       5000u
#define REF_COLLECTIVE      -0.18f
#define STATUS_EVERY_SLOTS  20000u
#define GYRO_STALE_US       495u
#define TICK0_MAX_ATTEMPTS  100u

static GyroContext g_gyro_ctx;
static os_mutex_t g_gyro_mutex;
static RateGyro g_gyro_latest;

static os_sem_t g_gyro_pub_sem;
static volatile bool g_gyro_pub_req;

static volatile uint32_t g_gyro_pushes, g_gyro_filter_resets, g_gyro_dup_skips;

static volatile uint32_t g_drdy_gap_max_us, g_pub_gap_max_us;
static volatile uint32_t g_pub_gaps_over_700us;
static volatile uint64_t g_last_big_gap_at_us;

void imu_sample_hook(uint64_t capture_us, const double angular_rate_radps[3])
{
    static uint64_t last_t;
    uint64_t t = imu_last_drdy_us();
    float r[3] = {
        (float)angular_rate_radps[0],
        (float)angular_rate_radps[1],
        (float)angular_rate_radps[2],
    };

    (void)capture_us;

    if (t == last_t) {
        g_gyro_dup_skips++;
        return;
    }
    if (last_t != 0u) {
        uint32_t d = (uint32_t)(t - last_t);
        if (d > g_drdy_gap_max_us) {
            g_drdy_gap_max_us = d;
        }
    }
    last_t = t;

    {
        static uint64_t last_pub;
        uint64_t nowp = os_clock_us_now();

        if (last_pub != 0u) {
            uint32_t d = (uint32_t)(nowp - last_pub);
            if (d > g_pub_gap_max_us) {
                g_pub_gap_max_us = d;
            }
            if (d > 700u) {
                g_pub_gaps_over_700us++;
                g_last_big_gap_at_us = nowp;
            }
        }
        last_pub = nowp;
    }

    if (!flight_gyro_push(&g_gyro_ctx, t, r)) {
        g_gyro_filter_resets++;
        flight_gyro_reset(&g_gyro_ctx, RATE_2KHZ);
        if (!flight_gyro_push(&g_gyro_ctx, t, r)) {
            return;
        }
    }
    g_gyro_pushes++;

    os_mutex_lock(&g_gyro_mutex);
    g_gyro_latest = g_gyro_ctx.latest;
    os_mutex_unlock(&g_gyro_mutex);

    if (g_gyro_pub_req) {
        g_gyro_pub_req = false;
        os_sem_give(&g_gyro_pub_sem);
    }
}

static void read_gyro(RateGyro *out)
{
    os_mutex_lock(&g_gyro_mutex);
    *out = g_gyro_latest;
    os_mutex_unlock(&g_gyro_mutex);
}

static void build_synthetic_nav(NavResult *nav)
{
    memset(nav, 0, sizeof(*nav));
    nav->demand_valid = true;
    nav->controller.abort_requested = false;
    nav->reference[0] = REF_COLLECTIVE;
    nav->reference[1] = 0.0f;
    nav->reference[2] = 0.0f;
    nav->reference[3] = 0.0f;
}

static RateContext g_rate_ctx;

static void print_rate_status(uint32_t upd, uint32_t held, uint32_t faults,
                              const RateDemand *last, uint32_t step_cyc_max,
                              uint32_t lat_max_us)
{
    dbg_puts("=== rate status ===\r\n");
    dbg_print_field_u32("upd:", upd);
    dbg_print_field_u32("held:", held);
    dbg_print_field_u32("fault:", faults);
    dbg_print_field_u32("gyro_push:", g_gyro_pushes);
    dbg_print_field_u32("filt_reset:", g_gyro_filter_resets);
    dbg_print_field_u32("dup_skip:", g_gyro_dup_skips);
    dbg_print_field_u32("m1:", (uint32_t)(last->normalized_thrust[0] * 1000.0));
    dbg_print_field_u32("m2:", (uint32_t)(last->normalized_thrust[1] * 1000.0));
    dbg_print_field_u32("m3:", (uint32_t)(last->normalized_thrust[2] * 1000.0));
    dbg_print_field_u32("m4:", (uint32_t)(last->normalized_thrust[3] * 1000.0));
    dbg_print_field_u32("step_cyc_max:", step_cyc_max);
    dbg_print_field_u32("lat_max_us:", lat_max_us);
    dbg_puts("\r\n");
}

#define MAX_REANCHORS 1000u

static volatile uint32_t g_upd, g_held, g_faults, g_reanchors;
static volatile uint32_t g_step_cyc_max, g_lat_max_us;
static volatile uint32_t g_skips, g_dupwakes;

typedef struct {
    uint64_t slot, now, gyro_capture, prev_slot, last_ref;
    uint32_t gyro_stale;
} fault_rec_t;
static volatile fault_rec_t g_fault_rec[4];
static volatile uint32_t g_fault_idx;

static void rate_task(void *arg)
{
    NavResult nav;
    RateDemand demand;
    RateGyro gyro;
    uint64_t epoch, slot, last_ref, now;
    uint32_t attempts = 0u;
    uint32_t slots_since_status = 0u;
    RateStatus status;

    (void)arg;

    build_synthetic_nav(&nav);

    for (;;) {
        read_gyro(&gyro);
        if (gyro.valid && (os_clock_us_now() - gyro.capture_us) < GYRO_STALE_US) {
            break;
        }
        os_delay_ticks(os_ticks_from_ms(10));
    }

    g_drdy_gap_max_us = 0u;
    g_pub_gap_max_us = 0u;
    g_pub_gaps_over_700us = 0u;

reanchor:
    attempts = 0u;
    for (;;) {
        g_gyro_pub_req = true;
        os_sem_take(&g_gyro_pub_sem);
        read_gyro(&gyro);

        epoch = gyro.capture_us;
        if (!flight_rate_reset(&g_rate_ctx, RATE_2KHZ, epoch)) {
            dbg_puts("flight_rate_reset failed\r\n");
            for (;;) { os_delay_ticks(os_ticks_from_ms(1000)); }
        }
        if (!flight_rate_reference(&g_rate_ctx, epoch, FLIGHT_OK, &nav)) {
            dbg_puts("flight_rate_reference rejected synthetic nav\r\n");
            for (;;) { os_delay_ticks(os_ticks_from_ms(1000)); }
        }

        now = os_clock_us_now();
        status = flight_rate_step(&g_rate_ctx, epoch, now, &gyro, &demand);
        attempts++;
        if (status == RATE_UPDATED) {
            break;
        }
        if (attempts >= TICK0_MAX_ATTEMPTS) {
            dbg_puts("rate tick 0 never succeeded, giving up\r\n");
            dbg_print_field_u32("last_status:", (uint32_t)status);
            dbg_puts("\r\n");
            for (;;) { os_delay_ticks(os_ticks_from_ms(1000)); }
        }
    }
    g_upd++;
    slot = epoch;
    last_ref = epoch;

    now = os_clock_us_now();
    rate_timer_init(RATE_PERIOD_US,
                    RATE_PERIOD_US - (uint32_t)((now - epoch) % RATE_PERIOD_US));

    dbg_print_field_u32("rate_anchor_attempts:", attempts);
    dbg_puts("\r\n");

    for (;;) {
        uint64_t slot_target;
        uint32_t t0;

        rate_timer_wait();

        read_gyro(&gyro);
        now = os_clock_us_now();

        slot_target = epoch + ((now - epoch) / RATE_PERIOD_US) * RATE_PERIOD_US;
        if (slot_target <= slot) {
            g_dupwakes++;
            continue;
        }
        if (now - slot_target > RATE_PERIOD_US / 2u) {
            g_skips++;
            continue;
        }

        while (last_ref + NAV_PERIOD_US <= slot_target) {
            last_ref += NAV_PERIOD_US;
            if (!flight_rate_reference(&g_rate_ctx, last_ref, FLIGHT_OK, &nav)) {
                dbg_puts("rate reference refresh faulted\r\n");
            }
        }

        {
            uint32_t lat = (uint32_t)(now - slot_target);
            if (lat > g_lat_max_us) {
                g_lat_max_us = lat;
            }
        }

        {
            volatile fault_rec_t *rec = &g_fault_rec[g_fault_idx & 3u];
            rec->slot = slot_target;
            rec->now = now;
            rec->gyro_capture = gyro.capture_us;
            rec->prev_slot = slot;
            rec->last_ref = last_ref;
            rec->gyro_stale = (now - gyro.capture_us > GYRO_STALE_US) ? 1u : 0u;
        }
        slot = slot_target;

        t0 = os_bench_clock_now();
        status = flight_rate_step(&g_rate_ctx, slot, now,
                                  (now - gyro.capture_us > GYRO_STALE_US) ? NULL : &gyro,
                                  &demand);
        {
            uint32_t dt = os_bench_clock_now() - t0;
            if (dt > g_step_cyc_max) {
                g_step_cyc_max = dt;
            }
        }

        if (status == RATE_UPDATED) {
            g_upd++;
        } else if (status == RATE_HELD) {
            g_held++;
        } else {
            g_faults++;
            g_fault_idx++;
            dbg_puts("rate_step FAULT, re-anchoring\r\n");
            dbg_print_field_u32("status:", (uint32_t)status);
            dbg_print_field_u32("at_upd:", g_upd);
            dbg_print_field_u32("lat_max_us:", g_lat_max_us);
            dbg_puts("\r\n");
            if (++g_reanchors >= MAX_REANCHORS) {
                dbg_puts("too many re-anchors, halting\r\n");
                print_rate_status(g_upd, g_held, g_faults, &demand, g_step_cyc_max, g_lat_max_us);
                for (;;) { os_delay_ticks(os_ticks_from_ms(1000)); }
            }
            goto reanchor;
        }

        if (++slots_since_status >= STATUS_EVERY_SLOTS) {
            slots_since_status = 0u;
            print_rate_status(g_upd, g_held, g_faults, &demand, g_step_cyc_max, g_lat_max_us);
        }
    }
}

// ---------------------------------------------------------------------
// Nav half -- adapted from app/flight_task.c (same anchoring and slot
// logic, see that file for the contract rationale), instrumented with
// RAM counters like the rate half: the RTT bridge can't be trusted to
// stay up for a long soak, so pass/fail must be readable via mdw.
// ---------------------------------------------------------------------

#define FLIGHT_STEP_US          5000u
#define FLIGHT_HOLD_HEIGHT_M    0.5
#define FLIGHT_SNAPSHOT_LEAD_US 2000u
#define NAV_STATUS_EVERY_STEPS  2000u // ~10s at 200Hz, matching the rate cadence

static NavContext g_nav_ctx;

static volatile uint32_t g_nav_steps, g_nav_errors, g_nav_last_err;
static volatile uint32_t g_nav_faulted;
// Wall-clock cycles per step, preemption included -- the solo-app ~1.1ms
// step cost is CPU time; what the 5ms slot actually has to absorb here is
// this stretched number.
static volatile uint32_t g_nav_step_cyc_max;
static volatile uint32_t g_nav_lat_max_us; // delivered - scheduled, max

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

static void print_nav_status(const NavResult *result)
{
    dbg_puts("=== nav status ===\r\n");
    dbg_print_field_u32("steps:", g_nav_steps);
    dbg_print_field_u32("errors:", g_nav_errors);
    dbg_print_field_u32("mode:", (uint32_t)result->controller.mode);
    dbg_print_field_u32("demand_valid:", result->demand_valid);
    dbg_print_field_u32("step_cyc_max:", g_nav_step_cyc_max);
    dbg_print_field_u32("lat_max_us:", g_nav_lat_max_us);
    dbg_puts("\r\n");
}

static void nav_task(void *arg)
{
    FlightConfig config;
    FlightSnapshot snapshot;
    FlightError err;
    bool fault_logged = false;
    NavResult result;

    (void)arg;

    wait_for_first_imu_sample();

    flight_default_config(&config);
    // PLACEHOLDER, same as flight_task.c: generated defaults accepted
    // unreviewed.
    config.compiled_initial_conditions_verified = true;

    {
        uint32_t attempts = 0u;

        for (;;) {
            FlightCommand command;
            uint64_t delivered_us;

            build_snapshot(&snapshot);
            config.epoch_us = snapshot.imu.capture_us;

            err = flight_nav_reset(&g_nav_ctx, &config);
            if (err != FLIGHT_OK) {
                dbg_puts("flight_nav_reset failed\r\n");
                dbg_print_field_u32("flight_error:", (uint32_t)err);
                dbg_puts("\r\n");
                for (;;) { os_delay_ticks(os_ticks_from_ms(1000)); }
            }

            delivered_us = os_clock_us_now();
            build_hold_command(&command, config.epoch_us);
            err = flight_nav_step(&g_nav_ctx, config.epoch_us, delivered_us,
                                  &snapshot, &command, &result);
            attempts++;
            if (err == FLIGHT_OK) {
                break;
            }
            if (attempts >= 100u) {
                dbg_puts("nav tick 0 never fit its slot, giving up\r\n");
                dbg_print_field_u32("flight_error:", (uint32_t)err);
                dbg_puts("\r\n");
                for (;;) { os_delay_ticks(os_ticks_from_ms(1000)); }
            }
            os_delay_ticks(1);
        }

        dbg_print_field_u32("nav_anchor_attempts:", attempts);
        dbg_puts("\r\n");
        g_nav_steps = 1u;
    }

    for (;;) {
        FlightCommand command;
        uint64_t scheduled_us;
        uint64_t delivered_us;
        uint32_t t0;

        if (g_nav_ctx.faulted) {
            g_nav_faulted = 1u;
            if (!fault_logged) {
                dbg_puts("nav context faulted, halting further steps\r\n");
                print_nav_status(&result);
                fault_logged = true;
            }
            os_delay_ticks(os_ticks_from_ms(1000));
            continue;
        }

        scheduled_us = g_nav_ctx.config.epoch_us + g_nav_ctx.next_tick * (uint64_t)FLIGHT_STEP_US;

        while (os_clock_us_now() + (uint64_t)FLIGHT_SNAPSHOT_LEAD_US < scheduled_us) {
            os_delay_ticks(1);
        }
        build_snapshot(&snapshot);

        while ((delivered_us = os_clock_us_now()) < scheduled_us) {
            os_delay_ticks(1);
        }

        build_hold_command(&command, scheduled_us);

        {
            uint32_t lat = (uint32_t)(delivered_us - scheduled_us);
            if (lat > g_nav_lat_max_us) {
                g_nav_lat_max_us = lat;
            }
        }

        t0 = os_bench_clock_now();
        err = flight_nav_step(&g_nav_ctx, scheduled_us, delivered_us, &snapshot, &command, &result);
        {
            uint32_t dt = os_bench_clock_now() - t0;
            if (dt > g_nav_step_cyc_max) {
                g_nav_step_cyc_max = dt;
            }
        }

        if (err != FLIGHT_OK) {
            g_nav_errors++;
            g_nav_last_err = (uint32_t)err;
            dbg_puts("flight_nav_step error\r\n");
            dbg_print_field_u32("flight_error:", (uint32_t)err);
            dbg_puts("\r\n");
            continue;
        }

        g_nav_steps++;
        if ((g_nav_steps % NAV_STATUS_EVERY_STEPS) == 0u) {
            print_nav_status(&result);
        }
    }
}

void os_app_main(void)
{
    os_mutex_init(&g_gyro_mutex);
    os_sem_init(&g_gyro_pub_sem, 0);
    memset(&g_gyro_latest, 0, sizeof(g_gyro_latest));
    if (!flight_gyro_reset(&g_gyro_ctx, RATE_2KHZ)) {
        // can't print yet (runs before the scheduler); the rate task will
        // sit in its warmup loop forever, which is diagnosis enough
        return;
    }

    os_task_create(OS_TASK_HIGH, rate_task, NULL, 512, "rate");
    os_task_create(OS_TASK_MEDIUM, imu_task, NULL, 256, "imu");
    if (os_task_create(OS_TASK_LOW, nav_task, NULL, 1024, "nav") != 0) {
        dbg_puts("nav task creation failed\r\n");
    }
    os_task_create(OS_TASK_LOW, tof_flow_task, NULL, 256, "tof_flow");
    os_task_create(OS_TASK_LOW, cpu_stats_task, NULL, 256, "cpu_stats");
}
