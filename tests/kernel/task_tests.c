// Task tests: create argument validation and exact stack slot accounting via
// alloc until exhaustion. Exhausts the fixed task slots so it must run LAST.

// The quadcopter original also walked the task list, but this kernel has no
// task list, name, or run cycle APIs yet so those checks are not ported.

#include "kernel_test.h"
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "../../kernel/kalloc.h" // OS_TASK_STACK_WORDS/COUNT for capacity math
#include <stdint.h>
#include <stddef.h>

static void sleeper(void *arg)
{
    (void)arg;
    for (;;) {
        os_delay_ticks(os_ticks_from_ms(1000));
    }
}

void kt_task_tests(void)
{
    kt_section(10, "task accounting + capacity");

    // LOW not HIGH. A wrongly accepted NULL entry at HIGH would launch and
    // fault before kt_check records the failure. At LOW it stays parked.
    kt_check(os_task_create(OS_TASK_LOW, NULL, NULL, 128) == -1, "NULL entry rejected");
    kt_check(os_task_create((os_task_priority_t)99, sleeper, NULL, 128) == -1,
             "invalid priority rejected");
    kt_check(os_task_create(OS_TASK_LOW, sleeper, NULL, OS_TASK_STACK_WORDS + 1u) == -1,
             "oversized stack rejected");
    kt_check(os_task_create(OS_TASK_LOW, sleeper, NULL, 0u) == -1, "zero stack rejected");

    // One fixed stack block per task including idle. Creating sleepers until
    // failure must succeed for exactly the remaining blocks, proving no leak.
    uint32_t expected = OS_TASK_STACK_COUNT - KT_BOOT_TASKS;
    uint32_t created = 0u;
    while (os_task_create(OS_TASK_LOW, sleeper, NULL, 128) == 0) {
        created++;
        if (created > OS_TASK_STACK_COUNT) {
            break; // runaway guard
        }
    }
    kt_check(created == expected, "slot accounting exact (alloc until exhaustion)");
    kt_check(os_task_create(OS_TASK_LOW, sleeper, NULL, 128) == -1,
             "create after exhaustion rejected");
}
