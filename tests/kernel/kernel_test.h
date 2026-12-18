#pragma once

#include <stdint.h>
#include <stdbool.h>

// ---- harness (tests/kernel_test.c) ----
void kt_section(uint32_t idx, const char *name);
void kt_check(bool ok, const char *what);
// Bounded busy-wait that never yields; returns false on timeout.
bool kt_spin_until(volatile uint32_t *flag);

// Persistent HIGH/LOW worker tasks: run one job per start, wait for it
// with the matching kt_wait_*.
typedef void (*kt_job_t)(void);
void kt_start_high(kt_job_t job);
void kt_wait_high(void);
void kt_start_low(kt_job_t job);
void kt_wait_low(void);

// ---- test suites, one file each in tests/kernel/ ----
void kt_mutex_tests(void);
