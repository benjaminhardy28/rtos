// Mutex tests: API semantics, contention handoff, priority inheritance.
// Runner is MEDIUM; jobs run on the harness HIGH/LOW workers.

#include "kernel_test.h"
#include "../../include/os/mutex.h"
#include "../../include/os/semaphore.h"
#include "../../include/os/tick.h"
#include <stdint.h>
#include <stddef.h>

static os_mutex_t g_mtx;
static os_sem_t g_low_locked;
static volatile uint32_t g_flag, g_worker_ret, g_low_release;

// JOBS

static void job_unlock_not_owner(void)
{
    g_worker_ret = (uint32_t)os_mutex_unlock(&g_mtx);
}

static void job_lock_flag_unlock(void)
{
    os_mutex_lock(&g_mtx);
    g_flag = 1u;
    os_mutex_unlock(&g_mtx);
}

static void job_low_pi(void)
{
    os_mutex_lock(&g_mtx);
    os_sem_give(&g_low_locked);
    while (g_low_release == 0u) {
        // hold the mutex until the runner releases us
    }
    os_mutex_unlock(&g_mtx);
}

// TESTS

static void test_mutex_basics(void)
{
    kt_section(0, "mutex basics");

    kt_check(os_mutex_init(&g_mtx) == 0, "mutex_init");
    kt_check(os_mutex_init(NULL) == -1, "init NULL rejected");
    kt_check(os_mutex_lock(&g_mtx) == 0, "lock");
    kt_check(os_mutex_lock(&g_mtx) == -1, "recursive lock rejected");

    // Unlock by a non-owner must be rejected (worker tries while we hold it).
    g_worker_ret = 0u;
    kt_start_high(job_unlock_not_owner);
    kt_wait_high();
    kt_check(g_worker_ret == (uint32_t)-1, "non-owner unlock rejected");

    kt_check(os_mutex_unlock(&g_mtx) == 0, "unlock");
    kt_check(os_mutex_unlock(&g_mtx) == -1, "unlock when free rejected");
}

static void test_mutex_handoff(void)
{
    kt_section(1, "mutex contention handoff");

    os_mutex_lock(&g_mtx);
    g_flag = 0u;
    kt_start_high(job_lock_flag_unlock);
    os_delay_ticks(1); // worker (HIGH) is now blocked on the mutex
    kt_check(g_flag == 0u, "HIGH blocked on held mutex");
    os_mutex_unlock(&g_mtx);
    // Ownership transfers inside unlock and the HIGH waiter preempts us
    // (HIGH > the runner's MEDIUM) before os_mutex_unlock returns.
    kt_check(g_flag == 1u, "unlock handed off and preempted");
    kt_wait_high();
}

static void test_priority_inheritance(void)
{
    kt_section(2, "priority inheritance");

    // LOW holds the mutex, HIGH blocks on it, which must boost LOW above
    // this MEDIUM runner. We then spin WITHOUT yielding: the flag can
    // only get set if boosted-LOW preempts us to finish its critical
    // section. Without inheritance this times out.
    g_low_release = 0u;
    g_flag = 0u;

    kt_start_low(job_low_pi);
    os_sem_take(&g_low_locked); // blocks us, letting LOW run and lock

    g_low_release = 1u; // set BEFORE high blocks, so boosted-LOW finishes unaided
    kt_start_high(job_lock_flag_unlock); // HIGH preempts, blocks on mutex, boosts LOW

    bool ok = kt_spin_until(&g_flag); // MEDIUM spin, no yield
    kt_check(ok, "boosted LOW ran under spinning MEDIUM");
    if (!ok) {
        // No inheritance: let LOW drain at its own priority so the suite
        // can continue.
        os_delay_ticks(5);
    }
    kt_wait_high();
    kt_wait_low();
}

void kt_mutex_tests(void)
{
    os_sem_init(&g_low_locked, 0);

    test_mutex_basics();
    test_mutex_handoff();
    test_priority_inheritance();
}
