#pragma once

#include <stdint.h>

typedef void (*os_task_fn_t)(void *);

typedef enum {
  OS_TASK_HIGH = 0,
  OS_TASK_MEDIUM = 1,
  OS_TASK_LOW = 2,
  OS_TASK_IDLE = 3,
} os_task_priority_t;

typedef struct {
  os_task_priority_t priority;
  os_task_fn_t entry;
  void *arg;
  uint32_t stack_words;
} os_task_create_args_t;

void os_yield(void);
int os_task_create(os_task_priority_t priority, os_task_fn_t entry, void *arg, uint32_t stack_words, const char *name); // name is for reporting only (os_cpu_report_task()), not copied -- pass a string literal

struct os_tcb_t; // opaque out here -- kernel/task.h has the real layout, this header only exposes narrow accessors

// Walk every task ever created: os_task_list_head() then os_task_list_next()
// until NULL. Unlike the scheduler's internal ready/wait queues, this
// includes tasks currently blocked -- for periodic CPU-usage reporting.
struct os_tcb_t *os_task_list_head(void);
struct os_tcb_t *os_task_list_next(struct os_tcb_t *tcb);
const char *os_task_name(struct os_tcb_t *tcb);

// Cycles this task spent as the running task since the last call to this
// function on it, which resets the count to 0 -- for a "% CPU over the
// last window" style report rather than a cumulative-since-boot one.
uint32_t os_task_reset_run_cycles(struct os_tcb_t *tcb);
