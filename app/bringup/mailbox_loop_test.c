// nav_rate_combined_test.c plus the REAL handoff machinery: the two new
// mailboxes (app/nav_result_state.c, app/rate_demand_state.c) carrying
// cross-task traffic under the real scheduler, per the protocol pinned
// in flight/tests/test_handoff.c and test_mailboxes.c.
//
//   nav(LOW, 200Hz) --nav_result mailbox--> rate(HIGH, 2kHz)
//                                           --rate_demand mailbox--> motor_sim(LOW, 1kHz)
//
// What's real here: the mailboxes, sequence-consumption rules, the rate
// task's phase-aligned epoch (anchored on a gyro sample 2.0-4.5ms into
// nav's grid so every rate 5ms boundary finds the previous nav slot's
// result already published), per-grid reference refresh from mailbox
// payloads, {demand,status} publication after EVERY step, and the motor
// side gating purely on flight_demand_current(). What's still fake: the
// nav payload. This bench has no range sensor, so real NavResults have
// demand_valid=false (ABORT) and would latch the rate context on
// delivery -- the nav task publishes its real result with demand_valid
// forced true, abort cleared, and the synthetic hover reference patched
// in. Timing, cadence and plumbing are unmodified by the doctoring.
//
// F411-only, same as rate_loop_test.c. Build:
//   make build BOARD=stm32f411 APP_SRC=app/bringup/mailbox_loop_test.c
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
#include "../nav_result_state.h"
#include "../rate_demand_state.h"
#include "flight_rate.h"
#include "flight_gyro.h"
#include "flight_nav.h"
#include "imu.h"
#include "rate_timer.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// ---- gyro plumbing: identical to rate_loop_test.c (see it for why) ----

#define RATE_PERIOD_US      500u
#define NAV_PERIOD_US       5000u
#define REF_COLLECTIVE      -0.18f
#define STATUS_EVERY_SLOTS  20000u
#define GYRO_STALE_US       495u
#define TICK0_MAX_ATTEMPTS  100u
// rate-epoch phase inside nav's 5ms grid: late enough that nav's
// publish (~delivery + 1.3ms step at -O1) beats every rate grid
// boundary, early enough to leave >500us of nav-lateness margin
#define PHASE_MIN_US        2000u
#define PHASE_MAX_US        4500u

static GyroContext g_gyro_ctx;
static os_mutex_t g_gyro_mutex;
static RateGyro g_gyro_latest;
static os_sem_t g_gyro_pub_sem;
static volatile bool g_gyro_pub_req;
static volatile uint32_t g_gyro_pushes, g_gyro_filter_resets, g_gyro_dup_skips;
static volatile uint32_t g_drdy_gap_max_us, g_pub_gap_max_us, g_pub_gaps_over_700us;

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

// ---- nav task: flight_task.c logic + mailbox publish ----

#define FLIGHT_STEP_US          5000u
#define FLIGHT_HOLD_HEIGHT_M    0.5
#define FLIGHT_SNAPSHOT_LEAD_US 2000u

static NavContext g_nav_ctx;
static volatile uint32_t g_nav_steps, g_nav_errors, g_nav_faulted;
static volatile uint32_t g_nav_pub_lat_max_us; // slot boundary -> publish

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

// BENCH DOCTORING (see file header): real result, validity forced, the
// synthetic hover reference patched in. Delete this (publish the result
// untouched) the moment a range sensor exists and nav can leave ABORT.
static void publish_doctored(const NavResult *real, FlightError err,
                             uint64_t scheduled_us, uint64_t slot_start_us)
{
    NavResult doctored = *real;
    uint64_t now;
    uint32_t lat;

    doctored.demand_valid = true;
    doctored.controller.abort_requested = false;
    doctored.reference[0] = REF_COLLECTIVE;
    doctored.reference[1] = 0.0f;
    doctored.reference[2] = 0.0f;
    doctored.reference[3] = 0.0f;

    now = os_clock_us_now();
    nav_result_publish(&doctored, err, scheduled_us, now);
    lat = (uint32_t)(now - slot_start_us);
    if (lat > g_nav_pub_lat_max_us) {
        g_nav_pub_lat_max_us = lat;
    }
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
    config.compiled_initial_conditions_verified = true; // PLACEHOLDER, as everywhere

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
                for (;;) { os_delay_ticks(os_ticks_from_ms(1000)); }
            }
            os_delay_ticks(1);
        }
        g_nav_steps = 1u;
        publish_doctored(&result, FLIGHT_OK, config.epoch_us, config.epoch_us);
    }

    for (;;) {
        FlightCommand command;
        uint64_t scheduled_us;
        uint64_t delivered_us;

        if (g_nav_ctx.faulted) {
            g_nav_faulted = 1u;
            if (!fault_logged) {
                dbg_puts("nav context faulted, halting further steps\r\n");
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
        err = flight_nav_step(&g_nav_ctx, scheduled_us, delivered_us, &snapshot, &command, &result);

        if (err != FLIGHT_OK) {
            g_nav_errors++;
            // published too: errors must reach the rate side (it will
            // latch, by design). Never happens on this bench.
            publish_doctored(&result, err, scheduled_us, scheduled_us);
            continue;
        }

        g_nav_steps++;
        publish_doctored(&result, FLIGHT_OK, scheduled_us, scheduled_us);
    }
}

// ---- rate task: mailbox-fed references, demand published every step ----

static RateContext g_rate_ctx;

#define MAX_REANCHORS 1000u

static volatile uint32_t g_upd, g_held, g_faults, g_reanchors;
static volatile uint32_t g_step_cyc_max, g_lat_max_us, g_skips, g_dupwakes;
// mailbox-consumption instrumentation
static volatile uint32_t g_ref_consumed;      // grid refreshes fed from the mailbox
static volatile uint32_t g_ref_stalls;        // grid ticks that found no new sequence
static volatile uint32_t g_ref_seq_jumps;     // sequence advanced by >1 (results lost to newest-wins)
static volatile uint32_t g_ref_lat_max_us;    // publish -> reference-call latency
static volatile uint32_t g_anchor_phase_us;   // chosen epoch offset into nav's grid

static void print_rate_status(void)
{
    dbg_puts("=== mailbox rate status ===\r\n");
    dbg_print_field_u32("upd:", g_upd);
    dbg_print_field_u32("held:", g_held);
    dbg_print_field_u32("fault:", g_faults);
    dbg_print_field_u32("ref_consumed:", g_ref_consumed);
    dbg_print_field_u32("ref_stalls:", g_ref_stalls);
    dbg_print_field_u32("ref_lat_max:", g_ref_lat_max_us);
    dbg_print_field_u32("nav_steps:", g_nav_steps);
    dbg_puts("\r\n");
}

static void rate_task(void *arg)
{
    RateDemand demand;
    RateGyro gyro;
    nav_result_state_t mail;
    uint64_t epoch, slot, last_ref, now;
    uint32_t last_seq;
    uint32_t attempts = 0u;
    uint32_t slots_since_status = 0u;
    RateStatus status;

    (void)arg;

    // gyro streaming, as before
    for (;;) {
        read_gyro(&gyro);
        if (gyro.valid && (os_clock_us_now() - gyro.capture_us) < GYRO_STALE_US) {
            break;
        }
        os_delay_ticks(os_ticks_from_ms(10));
    }
    // and nav publishing
    for (;;) {
        nav_result_read(&mail);
        if (mail.sequence != 0u) {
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
        uint32_t phase;

        g_gyro_pub_req = true;
        os_sem_take(&g_gyro_pub_sem);
        read_gyro(&gyro);
        nav_result_read(&mail);

        // phase-align the epoch inside nav's grid (see PHASE_* above):
        // candidates arrive every 312.5us, so a window this wide always
        // admits one within ~5ms.
        phase = (uint32_t)((gyro.capture_us - mail.scheduled_us) % (uint64_t)NAV_PERIOD_US);
        if (phase < PHASE_MIN_US || phase >= PHASE_MAX_US) {
            continue;
        }

        epoch = gyro.capture_us;
        if (!flight_rate_reset(&g_rate_ctx, RATE_2KHZ, epoch)) {
            dbg_puts("flight_rate_reset failed\r\n");
            for (;;) { os_delay_ticks(os_ticks_from_ms(1000)); }
        }
        if (!flight_rate_reference(&g_rate_ctx, epoch, mail.error, &mail.result)) {
            // a doctored bench payload can't legitimately be rejected
            dbg_puts("tick-0 reference rejected\r\n");
            for (;;) { os_delay_ticks(os_ticks_from_ms(1000)); }
        }
        last_seq = mail.sequence;
        g_anchor_phase_us = phase;

        now = os_clock_us_now();
        status = flight_rate_step(&g_rate_ctx, epoch, now, &gyro, &demand);
        attempts++;
        if (status == RATE_UPDATED) {
            rate_demand_publish(&demand, status, now);
            break;
        }
        if (attempts >= TICK0_MAX_ATTEMPTS) {
            dbg_puts("rate tick 0 never succeeded, giving up\r\n");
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
    dbg_print_field_u32("anchor_phase_us:", g_anchor_phase_us);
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

        // Reference refresh, now fed from the mailbox: one new sequence
        // buys one grid refresh. A stalled sequence skips the refresh --
        // if nav stays silent the step contract faults at +5500 and the
        // re-anchor path runs, exactly as in test_mailboxes.c. Retried
        // every slot, so a sub-500us-late publish self-heals.
        while (last_ref + NAV_PERIOD_US <= slot_target) {
            nav_result_read(&mail);
            if (mail.sequence == last_seq) {
                g_ref_stalls++;
                break;
            }
            if (mail.sequence - last_seq > 1u) {
                g_ref_seq_jumps++;
            }
            last_seq = mail.sequence;
            last_ref += NAV_PERIOD_US;
            if (!flight_rate_reference(&g_rate_ctx, last_ref, mail.error, &mail.result)) {
                dbg_puts("reference refresh rejected\r\n"); // latches; step below faults
            }
            g_ref_consumed++;
            {
                uint32_t lat = (uint32_t)(now - mail.published_us);
                if (lat > g_ref_lat_max_us) {
                    g_ref_lat_max_us = lat;
                }
            }
        }

        {
            uint32_t lat = (uint32_t)(now - slot_target);
            if (lat > g_lat_max_us) {
                g_lat_max_us = lat;
            }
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

        // every result crosses the demand mailbox, FAULTs included --
        // that IS the motor side's stop signal
        rate_demand_publish(&demand, status, os_clock_us_now());

        if (status == RATE_UPDATED) {
            g_upd++;
        } else if (status == RATE_HELD) {
            g_held++;
        } else {
            g_faults++;
            dbg_puts("rate_step FAULT, re-anchoring\r\n");
            dbg_print_field_u32("at_upd:", g_upd);
            dbg_print_field_u32("ref_stalls:", g_ref_stalls);
            dbg_puts("\r\n");
            if (++g_reanchors >= MAX_REANCHORS) {
                dbg_puts("too many re-anchors, halting\r\n");
                print_rate_status();
                for (;;) { os_delay_ticks(os_ticks_from_ms(1000)); }
            }
            goto reanchor;
        }

        if (++slots_since_status >= STATUS_EVERY_SLOTS) {
            slots_since_status = 0u;
            print_rate_status();
        }
    }
}

// ---- motor-service stand-in: gates purely on the demand mailbox ----

static volatile uint32_t g_dc_ok, g_dc_not_current;
static volatile uint32_t g_dc_streak, g_dc_streak_max; // consecutive not-current polls
static volatile uint32_t g_dc_age_max_us;              // publish -> handoff age

static void motor_sim_task(void *arg)
{
    rate_demand_state_t m;
    uint64_t now;

    (void)arg;

    for (;;) {
        os_delay_ticks(1); // ~1ms handoff cadence stand-in

        rate_demand_read(&m);
        if (m.sequence == 0u) {
            continue; // nothing ever published yet
        }
        now = os_clock_us_now();
        {
            uint32_t age = (uint32_t)(now - m.published_us);
            if (age > g_dc_age_max_us) {
                g_dc_age_max_us = age;
            }
        }
        if (flight_demand_current(m.status, &m.demand, now)) {
            g_dc_ok++;
            g_dc_streak = 0u;
        } else {
            // no ESC on this board; a real service would write stop
            // frames here (and check arming besides)
            g_dc_not_current++;
            if (++g_dc_streak > g_dc_streak_max) {
                g_dc_streak_max = g_dc_streak;
            }
        }
    }
}

void os_app_main(void)
{
    os_mutex_init(&g_gyro_mutex);
    os_sem_init(&g_gyro_pub_sem, 0);
    memset(&g_gyro_latest, 0, sizeof(g_gyro_latest));
    nav_result_state_init();
    rate_demand_state_init();
    if (!flight_gyro_reset(&g_gyro_ctx, RATE_2KHZ)) {
        return; // rate task will sit in warmup forever: diagnosis enough
    }

    os_task_create(OS_TASK_HIGH, rate_task, NULL, 512, "rate");
    os_task_create(OS_TASK_MEDIUM, imu_task, NULL, 256, "imu");
    if (os_task_create(OS_TASK_LOW, nav_task, NULL, 1024, "nav") != 0) {
        dbg_puts("nav task creation failed\r\n");
    }
    os_task_create(OS_TASK_LOW, motor_sim_task, NULL, 256, "motor_sim");
    os_task_create(OS_TASK_LOW, tof_flow_task, NULL, 256, "tof_flow");
    os_task_create(OS_TASK_LOW, cpu_stats_task, NULL, 256, "cpu_stats");
}
