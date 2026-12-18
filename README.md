# RTOS

This is a project that I have been working on during my free time to gain a deeper understanding of Real Time Operating Systems (RTOS). The RTOS is designed for an ARM Cortex-M3 processor and I'm targetting a STM32, using renode for emulation and a physical STM32f103 board. A lot of the design decisions and features of this RTOS were built for learning purposes. I'm also working on benchmarking how design choices can impact latency, like by comparing the blocking vs lockfree queue.

## Getting Started

```sh
make build            # builds build/rtos.elf for the real Blue Pill (stm32f103c8t6)
make renode            # build + boot under Renode
make renode-debug      # build, boot under Renode, and attach GDB
```

Use `HW=1` to bring up real HSE/PLL clocks (72MHz) instead of the default 8MHz HSI reset clock when flashing real hardware. To build/debug the high-density variant under Renode instead, override `BOARD=stm32f103`.

# Kernel 

## Scheduler

The kernel uses fixed priority preemptive scheduling. For same priority tasks, it implements time slicing with each systick. The kernel allows for 4 different priority levels, each with their own linked list for storing ready tasks.

## Timeout Queue

A global timeout queue is used to store tasks that are timed out, currently only used for storing tasks that voluntarily sleep or block with a timout. These tasks are sorted by their wake tick, and the head of the timeout queue is checked on each systick. 

## Periodic Tasks

Period deadlines are checked using a drift free periodic wait that sleeps until the next absolute release of a fixed cycle. If a task overruns its period, the missed deadlines are counted in its TCB and the next release is advanced by whole periods to catch back up without drifting.

## Memory Pool

This RTOS uses a static memory pool for deterministic runtime memory allocation. The memory pool is currently used for 2 implementations, one to store kernel data structures (ex: Task TCBs which can be initalized at run time) and one for storing task stacks.

## Primitives

Semaphores are implemented by tracking an arbitrary integer count, along with a task queue of waiters. Mutex's are implemented using an owner, a task queue of waiters, as well as a mutex pointer for the case of tracking multiple mutex's owned by a TCB.  

## MPMC Queue (Blocking)

A standard MPMC ring buffer queue was implemented. Internally, it makes use of a single mutex for ownership of the queue, a semaphore to represent the quantity of items to be consumed, and a semaphore for the quantity of free spaces that can be written to.

## SPSC Queue (lockfree)

A lockfree SPSC queue was implemented to learn about low latency lockfree datastructures. The queue is implemented using a head and tail pointer which atomically increment only after corresponding data has been written to or read from. In a single producer/consumer scenario, this ensures expected concurrent behavoir. The write function calls make use of release memory ordering while the read function calls use acquire memory ordering to ensure the CPU does not re-order instructions that could alter the expected queue values.

## Memory Layout

The memory layout is a single flat address space with no MPU and no privilege split, so every task runs privileged:

```
FLASH + RAM ADDRESS MAP (Blue Pill stm32f103c8t6, the default build)
══════════════════════════════════════════════════════════════════════

0x08000000 ┌──────────────────────────────┐
           │  FLASH               64 KB   │
           │  ┌────────────────────────┐  │
           │  │ .isr_vector (256B align)│ │  vector table (read by the core on exception)
           │  ├────────────────────────┤  │
           │  │ .text                  │  │  all code, plus .rodata constants
           │  │                        │  │  and ARM unwind tables
           │  ├────────────────────────┤  │
           │  │ .data load image       │  │  initial values for .data, copied
           │  └────────────────────────┘  │  into RAM by Reset_Handler at boot
           │        (unused)              │
0x08010000 └──────────────────────────────┘

0x20000000 ┌──────────────────────────────┐
           │  RAM                 20 KB   │
           │  ┌────────────────────────┐  │
           │  │ .data                  │  │  initialized globals
           │  ├────────────────────────┤  │
           │  │ .bss                   │  │  zero init globals (tick count,
           │  │                        │  │  scheduler state) plus both
           │  │                        │  │  static pools:
           │  │                        │  │
           │  │  kernel object pool    │  │  32 blocks × 64 B = 2 KB
           │  │                        │  │  (currently used for TCBs only,
           │  │                        │  │   mutexes/semaphores/queues are
           │  │                        │  │   caller supplied structs, not
           │  │                        │  │   pool allocated)
           │  │                        │  │
           │  │  task stack pool       │  │  8 blocks × 1 KB = 8 KB
           │  │  ┌──────────────────┐  │  │
           │  │  │ block 0  (1 KB)  │ ▼│  │  ◄ each block = OS_TASK_STACK_WORDS(256)
           │  │  │ block 1  (1 KB)  │ ▼│  │    words × 4 bytes = 1024 B
           │  │  │   ...            │  │  │
           │  │  │ block 7  (1 KB)  │ ▼│  │  PSP for whichever task owns a block
           │  │  └──────────────────┘  │  │  grows DOWN within that 1 KB slot
           │  ├────────────────────────┤  │
           │  │  MSP STACK (grows DOWN)│  │  ◄ single shared stack, used by
           │  │         ▼              │  │    SysTick/PendSV/faults/Reset
           │  │         ▼              │  │    (Handler mode ALWAYS uses MSP,
           │  │         ▼              │  │    no per task MSP)
           │  │      free space        │  │
           │  └────────────────────────┘  │
0x20005000 └──────────────────────────────┘  ◄ _estack (top of RAM), loaded into
                                               MSP by hardware at reset
                                               (isr_vector[0]), starts here and
                                               descends into the free space above,
                                               with NO reserved region or guard
```

**Key numbers**

| Pool | Block size | Count | Total |
|---|---|---|---|
| Task stack pool | 1 KB (`OS_TASK_STACK_WORDS=256` words) | 8 (`OS_TASK_STACK_COUNT`) | 8 KB |
| Kernel object pool | 64 B (`OS_KERNEL_OBJECT_BLOCK_SIZE`) | 32 (`OS_KERNEL_OBJECT_COUNT`) | 2 KB |
| MSP stack | n/a | 1 (shared) | unbounded, no guard |

**Growth directions**: MSP grows downward from `_estack` at the top of RAM. It is a single stack shared by every exception handler, since Handler mode always uses the MSP. Each task runs on the PSP, which also grows downward but within whichever 1KB block in the stack pool belongs to that task, so each task's stack is independent and bounded to its own block.

## Startup Script

On reset, the initial data values are copied into RAM and the zero-initialized memory is cleared. The kernel then sets up its memory pools and creates the idle task, before handing control to the application so it can register its own tasks. Once the application is done registering tasks, the kernel brings up the system clock and starts the periodic tick timer. It then triggers the first context switch into a task, handing off control to the scheduler.

## Benchmarking

I've currently implemented a framework for benchmarking cycle counts using the DWT (Data Watch Trace) register, which is also supported with renode. I am working on implementing an interface for using RTT (Real Time Transfer) to test with the physical STM32 board.

## Testing

An on target kernel test suite covers the scheduler, tasks, semaphores, mutexes, queues (blocking and lockfree), the memory pool, the tick, and periodic deadlines. `make kernel-test` builds the suite and runs it headless under Renode, and the same run is wired into CI.
