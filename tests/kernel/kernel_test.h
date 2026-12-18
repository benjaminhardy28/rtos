#pragma once

#include <stdint.h>
#include <stdbool.h>

// Harness helpers, implemented in tests/kernel_test.c
void kt_section(uint32_t idx, const char *name);
void kt_check(bool ok, const char *what);

// Microseconds since boot off DWT_CYCCNT. Wraps every ~171s at 25MHz so
// use it only for delta timing inside a test.
uint32_t kt_us_now(void);

// Spin without yielding until *flag is nonzero or timeout. Some tests need a
// non yielding wait to prove progress only happens via preemption.
bool kt_spin_until(volatile uint32_t *flag, uint32_t timeout_us);

// Persistent HIGH/LOW workers, each runs one job per start call
typedef void (*kt_job_t)(void);
void kt_start_high(kt_job_t job);
void kt_wait_high(void);
void kt_start_low(kt_job_t job);
void kt_wait_low(void);

// Software pended test interrupt (EXTI2 slot, pure NVIC, no EXTI peripheral).
// The harness ISR bumps g_kt_isr_count then calls the hook if set.
typedef void (*kt_isr_hook_t)(void);
extern volatile uint32_t g_kt_isr_count;
void kt_set_isr_hook(kt_isr_hook_t hook);
void kt_trigger_test_irq(void);

// Tasks alive after os_app_main: idle, runner, HIGH/LOW workers, two round
// robin workers. task_tests uses this for its slot capacity math.
#define KT_BOOT_TASKS 6u

// Per subsystem suites, one file each in tests/kernel/
void kt_tick_tests(void);      // section 0
void kt_semaphore_tests(void); // sections 1 and 2
void kt_mutex_tests(void);     // sections 3 to 5
void kt_sched_tests(void);     // section 6
void kt_queue_tests(void);     // section 7
void kt_lfqueue_tests(void);   // section 8
void kt_mempool_tests(void);   // section 9
void kt_task_tests(void);      // section 10, exhausts task slots so keep last
void kt_deadline_tests(void);  // section 11, periodic wait and deadline misses

// The round robin workers must exist from boot since there is no task
// delete. The harness calls this from os_app_main.
void kt_sched_workers_create(void);
