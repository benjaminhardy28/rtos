// arch/arm_cm3/port.c
#include "port.h"
#include "../../kernel/task.h"

extern os_tcb_t *os_current_tcb(void);
extern void os_commit_switch(void);
extern volatile uint32_t g_first_switch;

#define SCB_ICSR   (*(volatile uint32_t *)0xE000ED04u) // Interrupt Control and State Register
#define SCB_SHPR3  (*(volatile uint32_t *)0xE000ED20u) // System Handler Priority Register 3 (for PendSV and SysTick)

#define ICSR_PENDSVSET (1u << 28) // Bit to set PendSV pending

void os_port_set_pendsv_priority_lowest(void) { // set PendSV to lowest priority by writing 0xFF to its priority field in SCB_SHPR3
  uint32_t v = SCB_SHPR3;
  v &= ~(0xFFu << 16); // Clear current PendSV priority bits
  v |=  (0xFFu << 16); // Set PendSV priority to lowest (0xFF)
  SCB_SHPR3 = v;
}

void os_port_pendsv_trigger(void) {
  SCB_ICSR |= ICSR_PENDSVSET; // Set PendSV pending bit to trigger PendSV exception for context switch
}

// Entry trampoline for every task: r0 = arg, r1 = real entry point (set by
// os_task_create_internal). Tail-jumps to entry() with lr = os_task_exit_trap, as if
// entry() had been called directly.
__attribute__((naked)) void os_task_start_trampoline(void) {
  __asm volatile(
    "ldr r2, =os_task_exit_trap \n"
    "mov lr, r2                 \n"
    "bx r1                      \n"
  );
}

#ifdef OS_FPU_PRESENT
// FPU-aware variant (stm32f405 only, see Makefile CHIP_CFLAGS). EXC_RETURN
// varies per task here -- bit[4] (FType) tells the hardware whether a task
// has used the FPU since it was last switched in (0 = extended frame, FPU
// state is live; 1 = default frame, no FPU state) -- so unlike the plain
// variant below, EXC_RETURN can no longer be a single push/pop around the
// handler: it has to travel with each task's own saved context on its own
// stack, same as r4-r11. S0-S15/FPSCR are handled by hardware lazy-stacking
// off the exception frame already; only the upper bank S16-S31 needs manual
// save/restore here, and only for tasks that actually touched the FPU.
__attribute__((naked)) void PendSV_Handler(void) {
  __asm volatile(
    "mrs r0, psp            \n" // r0 = current PSP

    "ldr r2, =g_first_switch\n" // r2 = &g_first_switch
    "ldr r3, [r2]           \n" // r3 = g_first_switch
    "cbnz r3, 1f            \n" // if first_switch != 0, skip save because we haven't started the scheduler yet and don't have a current task to save context for

    "tst lr, #0x10          \n" // EXC_RETURN bit[4]: 0 => this task's frame is extended (FPU state live)
    "it eq                  \n"
    "vstmdbeq r0!, {s16-s31}\n" // only taken if the task actually used the FPU since its last switch-in
    "stmdb r0!, {r4-r11, lr}\n" // push r4-r11 + this task's EXC_RETURN, r0 = saved_sp
    "mov r1, r0             \n" // r1 = saved_sp (preserve)
    "bl os_current_tcb      \n" // r0 = current_tcb
    "str r1, [r0]           \n" // current_tcb->sp = saved_sp
    "b 2f                   \n"

    "1:                     \n"
    "movs r3, #0            \n"
    "str r3, [r2]           \n" // clear first_switch flag

    "2:                     \n"
    "bl os_commit_switch    \n" // choose next task (updates current_tcb)
    "bl os_current_tcb      \n" // r0 = next_tcb
    "ldr r0, [r0]           \n" // r0 = next_tcb->sp
    "ldmia r0!, {r4-r11, lr}\n" // pop r4-r11 + next task's EXC_RETURN, r0 = PSP to hw frame
    "tst lr, #0x10          \n" // same FType check for the task being restored
    "it eq                  \n"
    "vldmiaeq r0!, {s16-s31}\n"
    "msr psp, r0            \n" // PSP = next PSP

    "movs r1, #2            \n" // thread mode, PSP, privileged -- no privilege split, every task runs privileged
    "msr CONTROL, r1        \n"
    "isb                    \n"

    "bx lr                  \n" // exception return (restores hw frame); lr/EXC_RETURN came from ldmia above
  );
}
#else
__attribute__((naked)) void PendSV_Handler(void) {
  __asm volatile(
    "push {lr}              \n" // save EXC_RETURN
    "mrs r0, psp            \n" // r0 = vcurrent PSP

    "ldr r2, =g_first_switch\n" // r2 = &g_first_switch
    "ldr r3, [r2]           \n" // r3 = g_first_switch
    "cbnz r3, 1f            \n" // if first_switch != 0, skip save because we haven't started the scheduler yet and don't have a current task to save context for

    "stmdb r0!, {r4-r11}    \n" // push r4-r11, r0 = saved_sp
    "mov r1, r0             \n" // r1 = saved_sp (preserve)
    "bl os_current_tcb      \n" // r0 = current_tcb
    "str r1, [r0]           \n" // current_tcb->sp = saved_sp
    "b 2f                   \n"

    "1:                     \n"
    "movs r3, #0            \n"
    "str r3, [r2]           \n" // clear first_switch flag

    "2:                     \n"
    "bl os_commit_switch    \n" // choose next task (updates current_tcb)
    "bl os_current_tcb      \n" // r0 = next_tcb
    "ldr r0, [r0]           \n" // r0 = next_tcb->sp
    "ldmia r0!, {r4-r11}    \n" // pop r4-r11, r0 = PSP to hw frame
    "msr psp, r0            \n" // PSP = next PSP

    "movs r1, #2            \n" // thread mode, PSP, privileged -- no privilege split, every task runs privileged
    "msr CONTROL, r1        \n"
    "isb                    \n"

    "pop {lr}               \n" // restore EXC_RETURN
    "bx lr                  \n" // exception return (restores hw frame)
  );
}
#endif

uint32_t os_port_irq_save(void) {
  uint32_t primask;
  __asm volatile(
    "mrs %0, PRIMASK \n" // read current PRIMASK value
    "cpsid i         \n" // disable interrupts
    : "=r"(primask)
    :
    : "memory");
  return primask;
}

void os_port_irq_restore(uint32_t primask) {
  __asm volatile(
    "msr PRIMASK, %0 \n" // restore PRIMASK to re-enable interrupts if they were previously enabled (if primask == 0)
    :
    : "r"(primask)
    : "memory");
}
