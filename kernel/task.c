#include "task.h"
#include "scheduler.h"
#include "kalloc.h"
#include "../include/os/tick.h"

extern void os_port_pendsv_trigger(void);

uint32_t volatile g_first_switch;

os_tcb_t *g_current = NULL;
os_tcb_t *g_next = NULL;

// temp

volatile uint32_t g_debug_step;
volatile uint32_t g_debug_value0;
volatile uint32_t g_debug_value1;

extern void os_task_start_trampoline(void); // arch/arm_cm/port.c

#ifdef OS_HW_CLOCK_INIT
extern void clock_init(void); // bsp/stm32f103/clock.c -- real hardware only, see Makefile HW=1
#endif

void os_task_exit_trap(void) { // called when a task function returns (this is a backup, since it shouldn't ever return); not static so arch/arm_cm/port.c's trampoline can set it as lr
  for (;;) {}
}

int os_task_create(os_task_priority_t priority, os_task_fn_t entry, void *arg, uint32_t stack_words, const char *name) {
  os_tcb_t *tcb;
  uint32_t *stack_mem;
  uint32_t primask;
  int ret;

  if (entry == NULL) {
    return -1;
  }

  if ((uint32_t)priority > (uint32_t)OS_TASK_IDLE) {
    return -1;
  }

  g_debug_step = 1;
  tcb = (os_tcb_t *)os_kobj_alloc((uint32_t)sizeof(os_tcb_t));
  if (tcb == NULL) {
    return -1;
  }

  g_debug_step = 2;
  g_debug_value0 = (uint32_t)(uintptr_t)tcb;

  stack_mem = os_kstack_alloc(stack_words);
  if (stack_mem == NULL) {
    os_kobj_free(tcb);
    return -1;
  }

  g_debug_step = 3;
  g_debug_value1 = (uint32_t)(uintptr_t)stack_mem;

  ret = os_task_create_internal(tcb, priority, entry, arg, stack_mem, stack_words);
  if (ret != 0) {
    os_kstack_free(stack_mem);
    os_kobj_free(tcb);
    return ret;
  }
  tcb->name = name;

  primask = os_port_irq_save();
  os_task_list_add(tcb); // permanent enumeration link, for os_cpu_report_task() -- separate from the ready queue below, which tcb drops out of while blocked
  os_ready_queue_add(tcb);
  os_schedule();
  if (g_current != NULL && g_next != g_current) {
    os_port_pendsv_trigger();
  }
  os_port_irq_restore(primask);

  return 0;
}

int os_task_create_internal(os_tcb_t *tcb, os_task_priority_t priority, os_task_fn_t entry, void *arg, uint32_t *stack_mem, uint32_t stack_words) {
  uint32_t *sp = stack_mem + stack_words;

  sp = (uint32_t *)((uintptr_t)sp & ~((uintptr_t)0x7)); // align to 8 bytes
  
  // Initialize the task's stack frame

  // 1. Hardware-saved registers (Stacked automatically on exception entry/exit)
  // These are popped by the CPU when the scheduler triggers an exception return
  *(--sp) = 0x01000000u;               // xPSR: Default value with Thumb (T) bit set
  *(--sp) = (uint32_t)(uintptr_t)os_task_start_trampoline; // PC: every task starts here, not at `entry` directly
  *(--sp) = (uint32_t)(uintptr_t)os_task_exit_trap; // LR: Return address if task function exits
  *(--sp) = 0u;                         // R12:
  *(--sp) = 0u;                         // R3:
  *(--sp) = 0u;                         // R2:
  *(--sp) = (uint32_t)(uintptr_t)entry; // R1:   real entry point, used by os_task_start_trampoline
  *(--sp) = (uint32_t)(uintptr_t)arg;   // R0:   Task function argument (per AAPCS)

  // 2. Manually-saved registers (Software-managed context)
  // These must be pushed/popped by the Assembly context switcher (PendSV)
#ifdef OS_FPU_PRESENT
  // EXC_RETURN placeholder for a task that has never run: bit[4] (FType)
  // set means "default frame, no FPU state", matching the plain 8-word
  // hardware frame built above -- so this task's first PendSV restore
  // skips the S16-S31 reload (see the FPU-aware PendSV_Handler in
  // arch/arm_cm/port.c). Lives at the top of the manually-saved block,
  // same position the handler's "lr" slot ends up in after a real switch.
  *(--sp) = 0xFFFFFFFDu; // EXC_RETURN: thread mode, PSP, default frame
#endif
  *(--sp) = 0u; // R11: General purpose (often used as Frame Pointer)
  *(--sp) = 0u; // R10: 
  *(--sp) = 0u; // R9:  
  *(--sp) = 0u; // R8:  
  *(--sp) = 0u; // R7:  
  *(--sp) = 0u; // R6:  
  *(--sp) = 0u; // R5:  
  *(--sp) = 0u; // R4:  

  tcb->sp = sp;
  tcb->base_priority = priority;
  tcb->priority = priority;
  tcb->state = OS_TASK_READY;
  tcb->wait_queue = NULL;
  tcb->owned_mutexes = NULL;
  tcb->blocked_on = NULL;
  tcb->wake_tick = 0;
  tcb->wait_result = 0;
  tcb->next = NULL;
  tcb->prev = NULL;
  tcb->timeout_next = NULL;
  tcb->timeout_prev = NULL;
  tcb->all_next = NULL;
  tcb->name = NULL;
  tcb->run_cycles = 0u;
  return 0;
}

void os_start(void) { // start the scheduler, picks first task to run
  os_port_set_pendsv_priority_lowest(); // ensure PendSV is lowest priority
  g_first_switch = 1;

#ifdef OS_HW_CLOCK_INIT
  clock_init(); // real hardware: HSI 8MHz -> HSE+PLL 72MHz before ticks start
#endif

  systick_init(OS_CPU_HZ, OS_TICK_HZ); // pass CPU frequency and desired tick frequency

  os_schedule();
  g_current = g_next; // first selected task
  if (g_current == NULL) {
    for (;;) {
    }
  }

  __asm volatile("msr psp, %0" :: "r"(g_current->sp) : "memory"); // load PSP with the first task's stack pointer so that when we switch to thread mode, it will use the task's stack
  systick_enable(); // enable SysTick interrupt
  __asm volatile(
    "movs r0, #2      \n"   // CONTROL = 2 -> use PSP, privileged since we are currently executing os_start which is a kernel function, but we will switch to unprivileged when we perform the first context switch in PendSV handler
    "msr CONTROL, r0  \n" 
    "isb              \n" // flush pipeline to ensure subsequent instructions execute with new CONTROL settings
  );

  os_port_pendsv_trigger(); // trigger first context switch
  
  for (;;) {
  }
}


void os_yield(void) { // cooperative yield: switches away from current task. Picks next task then triggers PendSV
  uint32_t primask;

  // SysTick_Handler touches the same ready-queue list (rotate + schedule) from interrupt
  // context; without this, a tick firing mid-rotate here corrupts the list and can drop
  // a task from scheduling permanently.
  primask = os_port_irq_save();
  os_ready_queue_rotate(g_current); // move current task to end of its priority's ready queue for round-robin scheduling among same priority tasks
  os_schedule(); // pick next task
  os_port_irq_restore(primask);

  os_port_pendsv_trigger(); // trigger PendSV to perform context switch
}
