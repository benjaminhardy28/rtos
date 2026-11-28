// HardFault post-mortem: before this existed, HardFault_Handler was
// Default_Handler's infinite loop -- a crash (the main worry when moving
// to -O2, where latent UB changes codegen) just looked like "board went
// silent", undiagnosable. This handler snapshots everything the ARMv7-M
// core knows about the fault into a .noinit RAM block (never zeroed at
// boot, see the linker scripts), so the record survives a reset and can
// be read over the debug link afterwards:
//
//   arm-none-eabi-nm build/rtos.elf | grep g_crash_dump
//   (openocd telnet)> mdw <addr> 24
//
// or in gdb: print g_crash_dump. Valid iff magic == 0x44414544 ("DEAD");
// clear by writing 0 over the magic word after reading. Works on every
// board (Cortex-M3 and M4 share the fault status registers), and
// escalated MemManage/BusFault/UsageFaults all land here because those
// handlers are never enabled in SHCSR.
#include <stdint.h>
#include "../../kernel/task.h" // g_current + tcb name, for "which task did it"
#include "../../include/os/tick.h"

#define CRASH_MAGIC 0x44414544u // "DEAD"

// SCB fault status/address registers (ARMv7-M, same on M3/M4).
#define SCB_CFSR  (*(volatile uint32_t *)0xE000ED28u) // MMFSR|BFSR|UFSR combined
#define SCB_HFSR  (*(volatile uint32_t *)0xE000ED2Cu)
#define SCB_MMFAR (*(volatile uint32_t *)0xE000ED34u)
#define SCB_BFAR  (*(volatile uint32_t *)0xE000ED38u)

typedef struct {
    uint32_t magic;
    uint32_t count;        // crashes since the block last held garbage/was cleared
    // Hardware-stacked exception frame of the faulting context:
    uint32_t r0, r1, r2, r3, r12, lr, pc, xpsr;
    uint32_t exc_return;   // EXC_RETURN: bit2 tells MSP vs PSP (task vs handler)
    uint32_t cfsr, hfsr, mmfar, bfar;
    uint32_t tick;         // os_tick_get() at fault time
    char     task[12];     // name of g_current, "" if scheduler not started
} os_crash_record_t;

__attribute__((section(".noinit"))) volatile os_crash_record_t g_crash_dump;

// Called from the naked HardFault shim below with the faulting stack
// pointer (already MSP/PSP-selected) and EXC_RETURN.
void os_crash_dump(uint32_t *frame, uint32_t exc_return)
{
    // A fresh fault overwrites the previous record (the newest crash is
    // the one being debugged); only the counter accumulates.
    uint32_t prior = (g_crash_dump.magic == CRASH_MAGIC) ? g_crash_dump.count : 0u;

    g_crash_dump.r0 = frame[0];
    g_crash_dump.r1 = frame[1];
    g_crash_dump.r2 = frame[2];
    g_crash_dump.r3 = frame[3];
    g_crash_dump.r12 = frame[4];
    g_crash_dump.lr = frame[5];
    g_crash_dump.pc = frame[6];
    g_crash_dump.xpsr = frame[7];
    g_crash_dump.exc_return = exc_return;
    g_crash_dump.cfsr = SCB_CFSR;
    g_crash_dump.hfsr = SCB_HFSR;
    g_crash_dump.mmfar = SCB_MMFAR;
    g_crash_dump.bfar = SCB_BFAR;
    g_crash_dump.tick = os_tick_get();

    for (uint32_t i = 0u; i < sizeof(g_crash_dump.task); i++) {
        g_crash_dump.task[i] = '\0';
    }
    if (g_current != NULL && g_current->name != NULL) {
        const char *n = g_current->name;
        for (uint32_t i = 0u; i + 1u < sizeof(g_crash_dump.task) && n[i] != '\0'; i++) {
            g_crash_dump.task[i] = n[i];
        }
    }

    g_crash_dump.count = prior + 1u;
    g_crash_dump.magic = CRASH_MAGIC;

    // Same end state as the old Default_Handler (halt, debuggable), but
    // now with the record in RAM. A watchdog reset would slot in here if
    // one ever exists.
    for (;;) {
    }
}

// Overrides startup.c's weak HardFault_Handler alias. Naked: the C above
// must see the ORIGINAL stacked frame, so nothing may touch the stack
// before the MSP/PSP selection happens.
__attribute__((naked)) void HardFault_Handler(void)
{
    __asm volatile(
        "tst lr, #4          \n" // EXC_RETURN bit2: which stack was in use
        "ite eq              \n"
        "mrseq r0, msp       \n"
        "mrsne r0, psp       \n"
        "mov r1, lr          \n"
        "b os_crash_dump     \n");
}
