# TODO

- ~~Fix `GDB := aç` in the Makefile.~~ **Fixed** — was a stray typo for
  `arm-none-eabi-gdb`; corrected, `make debug`/`make renode-debug` work now.

## Flight controller port (quadcopter/'s Simulink-generated flightLive model)

- **No libm in this toolchain.** `flight/generated/flightLive.c` and
  `flight/src/flight_controller.c` (copied in from quadcopter/, not yet
  committed) call real `sin`/`cos`/`atan2`/`asin`/`atan`/`sqrt`/`pow`/
  `floor`/`fabs`/`isfinite` -- confirmed by grep, 11+ call sites, not just
  the one `isfinite` check. This `arm-none-eabi-gcc` install has no C
  library at all (confirmed: no libm anywhere in its install dir, same
  reason `third_party/tinyusb/compat/string.h` had to hand-shim memcpy/
  memset/strlen). Decided approach: vendor real newlib/fdlibm source for
  just these functions into `third_party/`, same pattern as
  `bmi270_sensor_api`/`cmsis_device_f4`/`stm32f4xx_ll` -- not hand-written
  approximations, too risky to get subtly wrong in a flight controller.
  **Status: not started** -- `git clone` doesn't work in this sandbox (no
  anon-https credential path), was mid-way through pulling the real
  current file layout via the GitHub API (raw `curl`/https works fine)
  when this got paused.
- **Profile `flightLive_step()`'s actual cycle count** against the 5ms
  step budget, once it compiles -- the go/no-go check on whether
  double-precision math at 200Hz is viable on this core. Blocked on the
  libm item above (can't call it at all yet), and the result will depend
  heavily on the FPU item below (soft float vs hard float will give very
  different numbers for the same code).
- **Write `flight_task`**: one static `FlightContext`, `flight_reset()`
  once, loop reading `imu_state_read()`/`range_flow_read()` into a
  `FlightSnapshot`, hardcoded `FlightCommand` (no real command source
  yet), call `flight_step()`, log output. No DSHOT wiring -- motor
  throttle still hasn't produced motion on real hardware (see
  2026-11-25-motor-testing.md), separate open problem.
- Known placeholders still in `imu_task.c`/`tof_flow_task.c`, not yet
  resolved: IMU axis/frame orientation vs. the body frame
  `flight_controller.h` assumes (unverified, needs a bench check);
  MTF-02P flow-counts-to-rad/s scale factor (`FLOW_COUNTS_TO_RADPS`,
  currently 1.0, needs the datasheet); range/flow quality thresholds
  (`RANGE_QUALITY_MIN`/`FLOW_QUALITY_MIN`, currently 50, not
  bench-verified); accel/gyro scale constants in `imu_task.c` are a
  hand-copy of `imu.c`'s FS_SEL config with nothing enforcing they stay
  in sync if that config ever changes.

## FPU support

~~`-mfloat-abi=soft` is set explicitly for both `-F405` and `-F411`...~~
**Done for stm32f405** -- `BOARD=stm32f405` now builds
`-mfloat-abi=hard -mfpu=fpv4-sp-d16` (Makefile `CHIP_CFLAGS`), gated
behind `-DOS_FPU_PRESENT` so stm32f411 (still soft-float, Milestone 1)
and stm32f103 are untouched. Both real pieces of work are in:

1. **FPU coprocessor enable.** `arch/arm_cm/startup.c`'s `Reset_Handler`
   now calls `os_fpu_enable()` (sets CP10/CP11 full access in
   `SCB->CPACR`, then `dsb`/`isb`) as the very first thing it does,
   before `.data`/`.bss` init or `os_boot_main()`. `#ifdef
   OS_FPU_PRESENT` only.
2. **Context-switch save/restore.** `arch/arm_cm/port.c`'s
   `PendSV_Handler` has an `#ifdef OS_FPU_PRESENT` variant using the
   standard lazy-stacking approach (what FreeRTOS's GCC CM4F port does):
   `S0`-`S15`/`FPSCR` are handled by hardware lazy stacking off the
   exception frame automatically; the handler only manually saves/
   restores the upper bank `S16`-`S31`, conditional on EXC_RETURN
   bit[4] (FType) -- skipped entirely for tasks that haven't touched the
   FPU since their last switch-in, so non-FP tasks pay no extra cost.
   No per-task "uses FPU" flag needed: EXC_RETURN itself now travels
   with each task's saved context on its own stack (via `stmdb/ldmia
   {r4-r11, lr}`) instead of a single push/pop around the handler,
   since it can legitimately differ per task. `kernel/task.c`'s
   `os_task_create_internal` seeds a never-run task's initial context
   with EXC_RETURN `0xFFFFFFFD` (default frame, no FPU state) so its
   first restore doesn't try to pop FPU registers that were never
   pushed.

Verified by standalone `arm-none-eabi-gcc -c` + `objdump -d` on
`startup.c`/`port.c`/`task.c` with the real stm32f405 flags (CPACR
write, conditional `vstmdb`/`vldmia`, and the `{r4-r11, lr}` reglists
all disassemble as expected) and confirming stm32f103/stm32f411 compile
byte-for-byte unchanged. Could not verify via a full `make build
BOARD=stm32f405` link -- that's independently blocked by the missing
libm item above (`flight/generated/flightLive.c` fails at `#include
<math.h>` regardless of this change).

Not yet done: no task has been bumped to `float` to actually exercise
the hardware path end-to-end (profiling `flightLive_step()`, mentioned
above, is still blocked on libm), and task stack sizes (128-256 words,
`kernel/kalloc.h`) haven't been re-examined for the extra `S16`-`S31`
save/restore headroom on stm32f405 specifically.
