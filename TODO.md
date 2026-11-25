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

## FPU support -- currently fully disabled, two separate gaps

`-mfloat-abi=soft` is set explicitly for both `-F405` and `-F411`
(Makefile `CHIP_CFLAGS`), even though both boards have a real Cortex-M4F
single-precision hardware FPU. Every float/double operation on these
boards currently goes through software emulation (libgcc soft-float
calls) -- the hardware FPU is never touched. This matters directly for
the flight controller port: a lot of `flightLive.c`'s internal block
state (`DW_flightLive_T` in `flight/generated/flightLive.h`) is declared
`float`, not `double` -- e.g. `Merge[2]`, `Integrator_DSTATE[2]`,
`Filter_DSTATE[2]`, `DiscreteTransferFcn_states[2]` -- all operations on
those could be hardware-accelerated if the FPU were actually enabled.

Turning it on is **not just a Makefile flag** -- confirmed by checking
`arch/arm_cm/port.c` and `arch/arm_cm/startup.c`, neither has any
FPU-related code at all right now. Two separate, real pieces of work:

1. **Enable the FPU coprocessor at boot.** Cortex-M4F requires setting
   CP10/CP11 full-access bits in `SCB->CPACR` before any FPU instruction
   will execute -- without this, switching the Makefile to
   `-mfloat-abi=hard -mfpu=fpv4-sp-d16` would make the compiler emit FPU
   instructions that immediately fault (UsageFault) at runtime, since the
   coprocessor isn't actually switched on. This belongs in
   `arch/arm_cm/startup.c`, before any task (and especially before the
   flight controller) runs.
2. **Save/restore FPU registers across context switches.** The PendSV
   handler in `port.c` currently only saves/restores the integer
   registers (r4-r11) per task. If the FPU is enabled and more than one
   task uses floating point, nothing currently preserves `S0`-`S31`/
   `FPSCR` across a switch -- one task's in-progress floating-point state
   can be silently clobbered by another task's FPU use between switches.
   This is a correctness bug waiting to happen, not just a missing
   optimization, the moment hard-float is turned on with multiple tasks
   doing float math (which is exactly this project's situation: `imu_task`
   already does float/double conversion math, and `flight_task` will do
   much more). Needs either always-save-FPU-state-on-switch, or a
   per-task "uses FPU" flag with lazy stacking (the standard approach,
   e.g. what FreeRTOS does) -- a real design decision, not a one-line fix.
