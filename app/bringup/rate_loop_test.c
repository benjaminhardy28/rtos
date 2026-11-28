// First on-hardware run of the fast rate/PID half of the multirate flight
// controller: BMI270 gyro @3.2kHz -> flight_gyro_push() (Butterworth,
// retuned fs=3200 -- see flight/src/flight_gyro.c) -> 2kHz
// flight_rate_step() (rate_kernel PID) -> RateDemand, woken by TIM2 (see
// bsp/stm32f411/rate_timer.c). No motors exist on this board, so the
// demand goes to counters/prints only -- safe by construction.
//
// F411-only (uses imu_last_drdy_us() and rate_timer, neither exists in
// other BSPs). Build:
//   make build BOARD=stm32f411 APP_SRC=app/bringup/rate_loop_test.c
//
// SYNTHETIC REFERENCE: on this bench the nav model aborts (no range
// sensor -> FLIGHT_MODE_ABORT, demand_valid=false), so the official
// nav->rate reference handoff can never open. The reference fed here is
// fabricated: hover-ish collective (ref[0] = -0.18 -> demand 50/500 per
// motor through rate_kernel's mixer) and zero yaw/pitch/roll-rate targets.
// This exercises the real gyro -> filter -> PID -> normalize pipeline and
// its timing contract; it does NOT validate nav-generated references.
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "../../include/os/clock_us.h"
#include "../../include/os/bench.h"
#include "../../include/os/mutex.h"
#include "../../include/os/semaphore.h"
#include "../debug_print.h"
#include "../imu_task.h"
#include "../cpu_stats_task.h"
#include "flight_rate.h"
#include "flight_gyro.h"
#include "imu.h"        // bsp: imu_last_drdy_us()
#include "rate_timer.h" // bsp: TIM2 2kHz wake
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#define RATE_PERIOD_US      500u   // RATE_2KHZ
#define NAV_PERIOD_US       5000u  // reference refresh cadence the contract expects
#define REF_COLLECTIVE      -0.18f // NED: negative collective = upward thrust; -> demand 50/500 per motor
// ~10s at 2kHz. The status print runs at HIGH priority between a step and
// the next timer wait; printing every second was enough added stall, in
// collision with imu_task's own prints, to open >1.25ms gyro gaps and
// fault the step contract about every 5s.
#define STATUS_EVERY_SLOTS  20000u
// Older than this -> pass NULL, take the RATE_HELD path instead of a
// freshness fault. The contract faults at > period (500us); sitting just
// under it matters because sample age at step time is structurally high
// here: capture-to-mailbox is ~150us (DMA read + publish) on top of the
// 312.5us sample period, so ages of 300-460us are routine, not errors.
// (First run used 450 and logged ~15% HELD slots from this alone.)
#define GYRO_STALE_US       495u
#define TICK0_MAX_ATTEMPTS  100u

// ---- gyro mailbox: imu_task (hook below) -> rate_task ----
static GyroContext g_gyro_ctx; // owned by imu_task once tasks run
static os_mutex_t g_gyro_mutex;
static RateGyro g_gyro_latest;

// One-shot publish notification for the tick-0 anchor: rate_task (HIGH)
// can't poll for the next sample -- os_yield() only rotates within one
// priority level, so spinning would starve imu_task (MEDIUM) and the
// sample would never arrive. Instead it raises this flag and blocks; the
// hook gives the semaphore once, and the HIGH waiter preempts imu the
// instant the sample is published.
static os_sem_t g_gyro_pub_sem;
static volatile bool g_gyro_pub_req;

static volatile uint32_t g_gyro_pushes, g_gyro_filter_resets, g_gyro_dup_skips;

// Producer-side gap instrumentation: the rate loop faults whenever the
// publish stream pauses >~1ms (two consecutive stale slots), so measure
// the stream itself -- separately in ISR time (drdy-to-drdy: gaps here
// mean missed/merged interrupts) and publish time (hook-to-hook: gaps
// here mean imu_task was stalled by scheduling).
static volatile uint32_t g_drdy_gap_max_us, g_pub_gap_max_us;
static volatile uint32_t g_pub_gaps_over_700us;
static volatile uint64_t g_last_big_gap_at_us;

// Strong override of imu_task.c's weak hook -- runs in imu_task context,
// once per 3.2kHz sample.
void imu_sample_hook(uint64_t capture_us, const double angular_rate_radps[3])
{
    // ISR-stamped capture time, not the task-level publish time: the
    // filter's spacing gate (250..700us) would trip constantly on
    // scheduling jitter otherwise.
    static uint64_t last_t;
    uint64_t t = imu_last_drdy_us();
    float r[3] = {
        (float)angular_rate_radps[0],
        (float)angular_rate_radps[1],
        (float)angular_rate_radps[2],
    };

    (void)capture_us;

    // If imu_task fell behind by a whole sample, two consecutive reads see
    // the same (latest) ISR timestamp -- pushing it twice would trip the
    // filter's t<=last gate and force a reset. Drop the duplicate instead;
    // the next sample's 625us spacing is still inside the gate.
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
        // The filter latches its fault on any spacing/range violation. On
        // the bench a one-off violation (print burst, debugger poke) is
        // survivable: restart the filter and let the stream re-prime.
        // Counted so the status line shows how often it happens.
        g_gyro_filter_resets++;
        flight_gyro_reset(&g_gyro_ctx, RATE_2KHZ);
        if (!flight_gyro_push(&g_gyro_ctx, t, r)) {
            return; // non-finite/out-of-range sample; drop it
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

// The reference the nav task would produce via flight_rate_reference() --
// fabricated here, see the SYNTHETIC REFERENCE note up top.
static void build_synthetic_nav(NavResult *nav)
{
    memset(nav, 0, sizeof(*nav));
    nav->demand_valid = true;
    nav->controller.abort_requested = false;
    nav->reference[0] = REF_COLLECTIVE;
    nav->reference[1] = 0.0f; // yaw torque feedforward
    nav->reference[2] = 0.0f; // desired pitch rate
    nav->reference[3] = 0.0f; // desired roll rate
}

static RateContext g_rate_ctx;

static void print_status(uint32_t upd, uint32_t held, uint32_t faults,
                         const RateDemand *last, uint32_t step_cyc_max,
                         uint32_t lat_max_us)
{
    dbg_puts("=== rate_loop status ===\r\n");
    dbg_print_field_u32("upd:", upd);
    dbg_print_field_u32("held:", held);
    dbg_print_field_u32("fault:", faults);
    dbg_print_field_u32("gyro_push:", g_gyro_pushes);
    dbg_print_field_u32("filt_reset:", g_gyro_filter_resets);
    dbg_print_field_u32("dup_skip:", g_gyro_dup_skips);
    // normalized thrust x1000 (0..1000) per motor
    dbg_print_field_u32("m1:", (uint32_t)(last->normalized_thrust[0] * 1000.0));
    dbg_print_field_u32("m2:", (uint32_t)(last->normalized_thrust[1] * 1000.0));
    dbg_print_field_u32("m3:", (uint32_t)(last->normalized_thrust[2] * 1000.0));
    dbg_print_field_u32("m4:", (uint32_t)(last->normalized_thrust[3] * 1000.0));
    dbg_print_field_u32("step_cyc_max:", step_cyc_max);
    dbg_print_field_u32("lat_max_us:", lat_max_us);
    dbg_puts("\r\n");
}

// High on purpose: this is a soak-measurement app, the interesting output
// is the fault/re-anchor counters, not an early halt.
#define MAX_REANCHORS 1000u

// Globals (not locals) so they can be read out of RAM over the debug link
// while the loop free-runs -- the RTT bridge can't be trusted to stay up.
static volatile uint32_t g_upd, g_held, g_faults, g_reanchors;
static volatile uint32_t g_step_cyc_max, g_lat_max_us;
static volatile uint32_t g_skips, g_dupwakes; // late-wake slot skips / duplicate wakes

// Snapshot of everything flight_rate_step's contract looks at, recorded on
// each fault -- the step's failure paths are indistinguishable from the
// outside (one latched bool), so the violated clause is recomputed offline
// from these. Ring of 4, read out of RAM.
typedef struct {
    uint64_t slot, now, gyro_capture, prev_slot, last_ref;
    uint32_t gyro_stale; // 1 if we passed NULL (age > GYRO_STALE_US)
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

    // Wait until the gyro filter is actually streaming (imu_task up, filter
    // primed) so tick 0 has a fresh sample -- same spin-up concern the nav
    // task's anchor retry handles (BMI270 gyro takes tens of ms to start).
    for (;;) {
        read_gyro(&gyro);
        if (gyro.valid && (os_clock_us_now() - gyro.capture_us) < GYRO_STALE_US) {
            break;
        }
        os_delay_ticks(os_ticks_from_ms(10));
    }

    // Spin-up pollutes the gap stats (accel-only DRDY at 5ms until the
    // gyro streams); reset so the maxima describe the steady-state run.
    g_drdy_gap_max_us = 0u;
    g_pub_gap_max_us = 0u;
    g_pub_gaps_over_700us = 0u;

reanchor:
    attempts = 0u;
    // Tick 0: the step contract needs the tick-0 gyro captured inside
    // [epoch, now] with now - epoch < period/2 -- i.e. a sample captured AT
    // the epoch instant, same trap flight_task's nav anchor hit. So, like
    // nav, the epoch is defined by the sample: catch a mailbox update the
    // moment imu_task publishes it (yield-loop, ~150us behind the INT1
    // timestamp), anchor epoch to its capture time, and step immediately.
    // Retried: if prints/preemption make the step land past epoch+250us,
    // nothing has run yet and re-anchoring on the next sample is clean.
    for (;;) {
        // Block until imu_task publishes the next sample (see
        // g_gyro_pub_sem) -- we wake ~us after the publish, so the sample
        // is as fresh as it can get.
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

    // Phase-align TIM2 to the epoch grid: first interrupt at the next
    // slot boundary, then every 500us. Without this the timer edges sit at
    // a random constant offset inside the slots, and any offset past
    // period/2 makes every single delivery violate the contract.
    now = os_clock_us_now();
    rate_timer_init(RATE_PERIOD_US,
                    RATE_PERIOD_US - (uint32_t)((now - epoch) % RATE_PERIOD_US));

    dbg_print_field_u32("rate_anchor_attempts:", attempts);
    dbg_puts("\r\n");

    for (;;) {
        uint64_t slot_target;
        uint32_t t0;

        rate_timer_wait();

        // Gyro FIRST, then the delivery timestamp: the step contract hard-
        // faults on capture_us > now, and the mailbox is written by
        // imu_task -- if `now` were stamped first and this task then lost
        // the CPU for even a moment (gyro mutex handoff), a sample captured
        // after `now` could land in the mailbox and read as "from the
        // future". Reading the (monotonic) mailbox before stamping `now`
        // makes capture <= now structural. (Found via the fault records:
        // consecutive slots, on-time delivery, fresh gyro -- the only
        // clause left was this one.)
        read_gyro(&gyro);
        now = os_clock_us_now();

        // Map this wake onto the slot grid. Timer and clock share the same
        // 100MHz source, so there's no drift -- but a wake can be delayed
        // (or queued behind a backlog), so recompute instead of assuming
        // +500 per wake.
        slot_target = epoch + ((now - epoch) / RATE_PERIOD_US) * RATE_PERIOD_US;
        if (slot_target <= slot) {
            g_dupwakes++;
            continue; // duplicate/queued wake inside an already-stepped slot
        }
        if (now - slot_target > RATE_PERIOD_US / 2u) {
            g_skips++;
            continue; // woke in the second half (late ISR backlog) -- the contract would fault; skip to the next edge
        }

        // Refresh the (synthetic) reference on every 5ms boundary crossed,
        // each with its exact grid timestamp -- flight_rate_reference
        // demands consecutive t values 5000us apart.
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
            // Record the contract inputs BEFORE stepping -- on a fault this
            // slot's record is what gets read out of RAM (prev_slot is the
            // last slot actually stepped, i.e. `slot` before the update).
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
            // A latched fault here means the timing contract was violated
            // (e.g. two consecutive late deliveries). For this bench test
            // re-anchor and keep measuring rather than halting -- the
            // fault/reanchor counters tell the story. Give up only if it
            // becomes chronic.
            g_faults++;
            g_fault_idx++; // freeze this slot's record in the ring
            dbg_puts("rate_step FAULT, re-anchoring\r\n");
            dbg_print_field_u32("status:", (uint32_t)status);
            dbg_print_field_u32("at_upd:", g_upd);
            dbg_print_field_u32("lat_max_us:", g_lat_max_us);
            dbg_puts("\r\n");
            if (++g_reanchors >= MAX_REANCHORS) {
                dbg_puts("too many re-anchors, halting\r\n");
                print_status(g_upd, g_held, g_faults, &demand, g_step_cyc_max, g_lat_max_us);
                for (;;) { os_delay_ticks(os_ticks_from_ms(1000)); }
            }
            goto reanchor;
        }

        if (++slots_since_status >= STATUS_EVERY_SLOTS) {
            slots_since_status = 0u;
            print_status(g_upd, g_held, g_faults, &demand, g_step_cyc_max, g_lat_max_us);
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

    // rate_task alone at HIGH: its delivery contract is now-slot <= 250us,
    // and same-priority tasks don't preempt each other in this kernel --
    // an imu burst sitting on a slot edge was enough to blow that budget
    // (observed: fault after ~27k good slots with both at HIGH). imu at
    // MEDIUM still meets its own deadline: ~150us of work per 312us sample
    // even with rate's ~130us preemptions on top.
    os_task_create(OS_TASK_MEDIUM, imu_task, NULL, 256, "imu");
    os_task_create(OS_TASK_HIGH, rate_task, NULL, 512, "rate");
    os_task_create(OS_TASK_LOW, cpu_stats_task, NULL, 256, "cpu_stats");
}
