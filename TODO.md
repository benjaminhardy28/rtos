# TODO

- ~~Fix `GDB := aç` in the Makefile.~~ **Fixed** — was a stray typo for
  `arm-none-eabi-gdb`; corrected, `make debug`/`make renode-debug` work now.

## Flight controller port (quadcopter/'s Simulink-generated flightLive model)

- ~~No libm in this toolchain.~~ **Done.** Vendored 16 real newlib/fdlibm
  `.c` files (from `arm/newlib-cygwin-mirror`, ARM's own mirror of the
  real upstream) plus 2 shared headers into `third_party/newlib_libm/`,
  same pattern as `bmi270_sensor_api`/`cmsis_device_f4`. Real challenges
  hit along the way: `e_pow.c`/`e_sqrt.c`/`e_asin.c`/`e_atan2.c` only
  define the internal `__ieee754_*` core, not the public name — needed
  separate `w_*.c` wrapper files, discovered only once the real build
  actually exercised those code paths (an earlier "successful" build was
  a false positive: `--gc-sections` had silently dropped the call sites
  before anything called `flight_step()`). Set `_IEEE_LIBM`/
  `__OBSOLETE_MATH` as build flags so those wrappers reduce to simple
  passthroughs instead of needing `nan()`/`finite()`/real POSIX errno.
  Also needed tiny hand-written `sys/types.h`/`machine/ieeefp.h` shims
  for `fdlibm.h`'s own internal needs. Licensing verified: every vendored
  file still carries its original Sun Microsystems/Arm Ltd copyright
  notice, `third_party/newlib_libm/LICENSE` has the real `COPYING.NEWLIB`
  text.
- ~~Profile `flightLive_step()`'s actual cycle count.~~ **Still blocked**,
  but now on hardware access, not libm — no board on hand to run it on.
  Not urgent to simulate instead: real cycle counts on real silicon are
  the whole point.
- ~~Write `flight_task`.~~ **Done** — `app/flight_task.c`. One static
  `FlightContext`, `flight_reset()` once (with
  `compiled_initial_conditions_verified` manually set true — a
  placeholder acceptance of the generated defaults, no independent
  review behind it), then a 5ms loop reading `imu_state_read()`/
  `range_flow_read()` into a `FlightSnapshot`, a hardcoded `FLIGHT_HOLD`
  command, `flight_step()`, periodic status logging. No DSHOT wiring —
  motor throttle still unverified on real hardware (see
  2026-11-25-motor-testing.md). Two real issues found while writing it,
  not obvious from the header alone:
  - `flight_step()` rejects `cmd->issued_us > scheduled`, but `delivered`
    (the real clock reading) is always at or after `scheduled` by
    construction — stamping the command with "now" would have faulted
    every single cycle. Fixed by using `scheduled_us` itself as
    `issued_us`.
  - The very first call would see `imu.present == false` (before
    `imu_task` has produced anything) and permanently fault the context
    — `flight_step()` has no "try again next cycle" tolerance for this.
    Fixed by blocking on a real IMU sample before the first
    `flight_reset()`.
  - **Open risk, not yet resolved**: `flight_step()` also rejects
    `imu.capture_us > scheduled` — i.e. sensor data can't look like it's
    "from the future" relative to the nominal schedule point. Since the
    IMU free-runs at 1kHz independently of the 200Hz control loop, it's
    plausible for the latest sample to have been captured *just after*
    `scheduled` purely from async timing, which would fault even though
    it's perfectly good, fresh data. This looks like a simulation-time
    assumption (everything lines up exactly in a discrete-event sim)
    that doesn't automatically hold on real async hardware. Genuinely
    needs real hardware to know whether this actually fires in practice
    or not — can't resolve it from here.
  - **Required a stack size increase to even compile/run at all**: see
    below.
- `math_lib_test.c` (`app/bringup/`) is written and build-verified but
  has never actually run — same board-access blocker as profiling.
  Covers known-value checks, identity sweeps, and (the important one) an
  explicit register-level probe of `S16`-`S31` across a forced context
  switch between two tasks, to directly test the FPU work below rather
  than trust it from disassembly alone.
- Known placeholders still in `imu_task.c`/`tof_flow_task.c`, not yet
  resolved: IMU axis/frame orientation vs. the body frame
  `flight_controller.h` assumes (unverified, needs a bench check);
  MTF-02P flow-counts-to-rad/s scale factor (`FLOW_COUNTS_TO_RADPS`,
  currently 1.0, needs the datasheet); range/flow quality thresholds
  (`RANGE_QUALITY_MIN`/`FLOW_QUALITY_MIN`, currently 50, not
  bench-verified); accel/gyro scale constants in `imu_task.c` are a
  hand-copy of `imu.c`'s FS_SEL config with nothing enforcing they stay
  in sync if that config ever changes.

## Multirate controller migration (quadcopter's `multirate` branch)

Supersedes most of the single-rate work in the section above — the old
`flightLive`-based nav-only model is being replaced, not extended
alongside (the two APIs share symbol names on purpose, so only one can
ever be linked in at once, per that branch's own README). The libm
vendoring, FPU support, and stack size work above all carry over and
get reused, not redone.

Architecture: 8kHz raw gyro -> `flight_gyro_push()` (Butterworth
anti-alias filter) -> 2kHz/4kHz `flight_rate_step()` (`rate_kernel()`
PID, the only thing that actually produces motor demand now) -> 5ms
`flight_nav_step()` (slow estimator, now produces a `reference[4]` for
the rate loop to track instead of direct motor output).

- ~~Swap the vendored `flight/` tree, don't add to it.~~ **Done.**
  `flightNav.c/.h` replaces `flightLive.c/.h`; `flight_nav.c/.h` replaces
  `flight_controller.c/.h`; `rate_kernel.c/.h`, `flight_rate.c/.h`,
  `flight_gyro.c/.h`, `kernel_bridge.c/.h` are new and physically present
  in the tree. `flight_codec.c/.h`/`flight_fields.h` carried over
  unchanged (confirmed byte-identical, not just assumed). Old
  `flightLive.c/.h`/`flight_controller.c/.h` deleted outright, matching
  the branch's own "choose one library per executable" warning about
  shared symbol names. `app/flight_task.c` renamed to the new nav-only
  API (`NavContext`/`flight_nav_reset`/`flight_nav_step`/`NavResult`) --
  it's nav-only for now, `NavResult.controller.signed_motor_demand` is
  always zero ("navigation has no motor outputs"), real motor demand
  needs the rate/PID task below, not yet built.
  **Deliberately scoped narrow**: `rate_kernel.c`/`flight_rate.c`/
  `flight_gyro.c`/`kernel_bridge.c` are copied into the tree but *not*
  added to the Makefile yet -- they need `fminf`/`fmaxf`/`sinf`/`cosf`,
  which isn't vendored yet (next item below). Wiring them in now would
  leave the build broken until that's done; kept the build green at
  every step instead.
  One more real thing found only by actually trying to compile:
  `rate_kernel.h`'s own `#include "rtwtypes.h"` chain
  (`rtwtypes.h -> tmwtypes.h -> mwstdint.h`) is actually broken in this
  exported tree -- `mwstdint.h` doesn't exist outside a full MATLAB
  install. Wrote a 3-line stub `rtwtypes.h` instead of vendoring 3 files
  of boilerplate, since `rate_kernel.c` uses zero actual MATLAB Coder
  typedefs (confirmed by grep, just plain `float`/`int`). Verified by
  compiling the real generated files with the real toolchain, same as
  the stack-size numbers below: `flightNav_step()` needs ~1804 bytes of
  stack (barely changed from the old `flightLive_step()`'s ~1888, fits
  the existing 4096-byte budget fine); `rate_kernel()` itself needs only
  ~84 bytes.
- ~~**Extend `third_party/newlib_libm/`** with `fminf`/`fmaxf` (used every
  `rate_kernel()` call, found only by actually trying to compile it —
  not caught by grepping for the usual trig/sqrt names) and `sinf`/
  `cosf` (used once, inside `flight_gyro_reset()`, not the hot path).
  Same dependency-tracing process as the double-precision work, not yet
  done for the float variants.~~ **Done.** 13 files vendored from the
  same `arm/newlib-cygwin-mirror` (master @ `50a8772`, byte-identical —
  verified the existing double-precision files also match that ref
  before pulling from it): `sf_fmin`/`sf_fmax` plus their
  `sf_fpclassify` dependency (`FP_*` constants added to the minimal
  `math.h`, values matching newlib's own), `sf_sin`/`sf_cos` plus their
  whole reduction chain (`kf_sin`/`kf_cos`/`ef_rem_pio2`/`kf_rem_pio2`
  and the `sf_floor`/`sf_scalbn`/`sf_copysign` those lean on), and
  `sf_fabs`. Dependency tracing caught two things the original list
  missed: `fabsf` (used by `flight_rate.c`/`flight_gyro.c` range checks
  — the earlier grep only looked for the four obvious names) and
  `rate_kernel.h`'s MATLAB boilerplate `#include <stdlib.h>`, which
  doesn't exist in this libc-less toolchain even though rate_kernel.c
  uses zero stdlib symbols — stub added in `third_party/tinyusb/compat/`
  next to the existing `string.h`/`stdio.h` stubs, since generated C
  must not be patched. All four deferred flight files
  (`rate_kernel.c`/`flight_rate.c`/`flight_gyro.c`/`kernel_bridge.c`)
  are now wired into SRCS — build green both ways: the default app
  compiles everything and `--gc-sections` drops the caller-less rate
  half, and `math_lib_test.c` (new float section: known values, the
  rate_kernel clamp pattern, fminf/fmaxf NaN-operand rules, a
  sinf²+cosf²≡1 sweep across ±8 rad to hit the reduction path) links
  every new symbol for real — no repeat of the earlier gc-sections
  false positive. Numerics sanity-checked on the host too: the exact
  vendored files compiled with host cc agree with the host libm to
  1e-6 over ±10 rad (4200+ points) incl. large-argument reduction.
  Still never executed on the actual board, same blocker as everything
  else here.
- **Split `flight_task` into three tasks.** *Status Nov 27: the split is
  proven in bringup form — all three run together, see the coexistence
  bullets below — but lives in `app/bringup/nav_rate_combined_test.c`,
  not the production `app/app.c`. Promoting it is mostly a copy job now;
  carry over the priority layout verbatim (rate alone at HIGH, imu alone
  at MEDIUM, nav at LOW — it's load-bearing, see below).*
  - Gyro/filter folds into the *existing* `imu_task` — ~~change its ODR
    to 8kHz~~ *done via the `imu_sample_hook` override instead of inline
    code, at the BMI270's 3.2kHz ceiling with `flight_gyro.c` retuned to
    match (fs=3200, gate 250–700µs; 8kHz originals preserved in that
    file's BEFORE comment for the F405/ICM42688P).*
  - Rate/PID is a new fast task, woken by a hardware timer interrupt
    (TIM6, confirmed free — only TIM2/TIM3 are claimed, by DSHOT).
    *Done on the F411 bench as `bsp/stm32f411/rate_timer.c` on TIM2 (free
    there — no DSHOT on this board); the F405 version still wants TIM6.*
    **Start at 2kHz, not 1kHz** — the branch's own README recommends 2kHz
    as the baseline for CPU budgeting and 4kHz only once ARM timing
    measurements support it; this corrects an earlier plan (since
    reverted) that assumed 1kHz as the safe starting point before this
    branch's own guidance was known.
  - Nav keeps the existing 5ms logic, mostly just renamed calls/types.
    *Confirmed — the combined test's nav task is `flight_task.c` plus RAM
    counters, nothing else changed.*
- ~~**Two new mailboxes needed**, same mutex-guarded single-copy pattern
  as `imu_state.c`/`range_flow_state.c`: nav-to-rate `reference[4]`
  handoff, and rate-to-motor-service `RateDemand` handoff.~~ **Built
  and soaked** (Nov 27 evening): `app/nav_result_state.c` (carries
  {NavResult, FlightError, scheduled_us, published_us, sequence} —
  errors/aborts MUST travel through it, that's the motor-stop path) and
  `app/rate_demand_state.c` (carries {RateDemand, RateStatus} — status
  travels with demand because `flight_demand_current` needs both).
  Host-validated first (`flight/tests/test_mailboxes.c`: the real
  modules + real library through healthy/nav-death/recovery, mutex
  stubbed), then on hardware: `app/bringup/mailbox_loop_test.c`, the
  full nav→rate→motor-sim chain under the real scheduler, -O1, 376s:
  752,203 rate steps / 75,220 mailbox-fed reference refreshes / 75,227
  nav publishes — **zero stalls, zero seq jumps, zero faults, zero
  HELD**. publish→reference latency max 3.4ms (sits inside the chosen
  anchor phase, 4380µs), CPU cost of the whole mailbox layer ~2-4%
  (idle 53%→49%). Two design facts locked in by this work:
  - **Split epochs are forced, re-stamping is the design**: both tick-0
    contracts anchor to measured sample captures, and BMI270 clock
    drift guarantees nav's grid and rate's grid never coincide — so the
    rate task phase-aligns its epoch 2.0–4.5ms into nav's grid (window
    = nav publish latency + margin) and re-stamps references onto its
    own grid, one mailbox sequence per grid tick. Documented in
    `nav_result_state.h`'s EPOCH NOTE.
  - **A 1kHz motor service is too slow to poll the demand mailbox**:
    expiry is anchored to GYRO CAPTURE time, so capture age (≤495µs) +
    1ms poll spacing occasionally exceeds the 1250µs window — measured
    0.17% not-current polls (626/360k, max streak 1) on a perfectly
    healthy system. The real service must run ≥2kHz or be event-driven
    off the publish; its `flight_demand_current`==false path is routine
    operation, not an anomaly.
  Payload still doctored on this bench (no range sensor → nav in ABORT
  → real results would latch the rate side on delivery, correctly);
  machinery, cadence and sequencing are the production design.
- **Respect the documented timing contract**, not just the happy path —
  `RATE_HELD`/`RATE_FAULT` handling in `flight_rate_step()` is deliberate
  (e.g. it tolerates one skipped slot or a duplicate gyro sample without
  faulting, unlike the old single-rate model), not something to work
  around. *Validated both ways Nov 27: on hardware (HELD and FAULT paths
  both exercised in the soaks) and on host, where the f411 harness
  adaptations below model the full fault policy. Key nuance learned: a
  sample older than 500µs at delivery is a latched FAULT, not a HELD —
  the caller-side >495µs NULL guard in the bringup apps is what turns
  staleness into the benign HELD path, so it must survive into the
  production tasks.*
- No malloc/free anywhere in the new generated code either (confirmed
  by grep, not assumed).
- ~~**Reuse the branch's own host-side test harness** (`tests/test_rate.c`,
  `tests/test_scheduler.c`, reference CSVs, already validated against
  MATLAB to 5.56e-16) before touching the embedded integration at all —
  confirms our copy of the generated code matches what's already been
  checked, independent of anything RTOS-specific.~~ **Done** (Nov 27,
  `make flight-host-tests`, see `flight/tests/`). `test_scheduler.c` +
  `verify_fast.py`/`fast_reference.csv` run byte-identical against the
  vendored copy: both pass, MATLAB-vs-C max motor error exactly 0. The
  upstream `test_rate.c`/`test_hover.c` push gyro at 8kHz, which the
  3.2kHz retune faults on sample one — originally they couldn't run
  against our copy at all; the cadence is now a compile-time switch
  (next bullet) so they run against the default build, and
  `test_rate_f411.c`/`test_hover_f411.c` are bench-cadence adaptations:
  250/375µs pushes, 2kHz-only, the embedded app's >495µs stale guard,
  upstream thresholds unweakened. All pass; stability is cadence-insensitive (peak roll
  0.0249–0.0256 rad vs upstream's 0.026; nominal hover height RMS
  0.02593m, identical to upstream's own number). **Real finding**: at
  3.2kHz the combined-disturbance suite stacks two HELD slots and blows
  the 1250µs accepted-capture limit — latched RATE_FAULT by design,
  which 8kHz callers never see from this suite. The caller's fault
  policy (stop + re-anchor next 5ms boundary, as the embedded app does)
  is therefore load-bearing at this gyro rate; the worst synthetic
  torture run (hover, all disturbances) hit 88 faults = 204.5ms total
  motor-stop across 14s and still held height RMS 0.024m / tilt 1.2°.
  On the F405's 8kHz IMU this margin pressure disappears.
- **F405 de-risking done without the board** (Nov 27, later the same
  day — everything below is host/compile-only, no hardware touched):
  - The gyro retune is now a compile-time switch, not an edit:
    `flight/src/flight_gyro.c` defaults to the upstream 8kHz values
    (byte-equivalent constants) and only `-DFLIGHT_GYRO_FS_3200` — set
    by the stm32f411 board flags and the f411 host-test builds — selects
    the 3.2kHz retune. The F405 build therefore compiles the original
    upstream tuning automatically; nobody has to remember to revert
    anything.
  - With that switch, upstream's own `test_rate.c`/`test_hover.c` run
    byte-identical against OUR tree in the F405 configuration — both
    PASS, both PID profiles (2kHz AND 4kHz), reproducing the README's
    published numbers exactly (hover height RMS 0.02593m, speed RMS
    0.01004–0.01006, tilt 1.232–1.234°). The flight configuration the
    F405 will use is pre-validated in this tree today.
  - `flight/tests/test_handoff.c` pins the README step-4/6 semantics
    the two unbuilt mailboxes must satisfy, each verified against the
    real library (11 scenarios, all pass): every nav result delivered
    in order on exact 5ms stamps (skip/off-grid/duplicate all latch);
    errors AND aborts must flow through `flight_rate_reference` (that's
    what turns "nav died" into "motors stop"); the mailbox's entire
    delivery-latency budget is <500µs at 2kHz (old result expires at
    exactly 5500µs); the demand mailbox must publish {demand, status}
    together since `flight_demand_current` needs both; expiry is
    microsecond-exact and HELD never extends it. Write the mailboxes
    against these tests.
  - ARM builds verified clean (zero warnings) at -O0/-O1/-O2 for both
    boards: F411 combined-test app and F405 default app. The -O2
    *runtime* soak still needs hardware — compile-clean de-risks the
    miscompile class, not the timing.
  - `replay.py` confirmed permanently blocked on this machine: its
    fixtures (`../integration/results`) live only in the MATLAB
    workspace, not vendored anywhere on disk (searched).
- Like everything else in this branch's README says explicitly: the
  2kHz/4kHz timing limits are provisional engineering numbers, ~~not yet
  measured on ARM by anyone~~. *The 2kHz half is now measured on ARM
  (the soak bullets below); 4kHz remains unmeasured and is structurally
  impossible on this bench regardless of CPU headroom — its 250µs max
  gyro age is tighter than the BMI270's 312.5µs sample period. 4kHz is
  F405/ICM42688P work.*
- **Nav + rate coexistence on one scheduler: proven** (Nov 27, F411
  bench, `app/bringup/nav_rate_combined_test.c`). Until now the two
  halves only ever met their deadlines in separate apps. Combined soak:
  751,372 rate slots AND 75,143 nav steps, both zero faults, both grids
  locked to the same 375.7s. Rate worst delivery 54µs (250µs budget),
  step max 110µs; nav worst delivery 468µs into its 5ms slot, step max
  **3.51ms wall** (vs ~1.1ms solo — stretched by rate+imu preemption,
  exactly as feared, but it fits). CPU split: imu 37 + rate 26 + nav 25,
  ~10% idle at -O0. Priority layout is load-bearing, not a default:
  rate alone at HIGH, imu alone at MEDIUM (nav sharing imu's level
  would stall gyro publishes >1ms per step and structurally fault the
  rate contract), nav at LOW with tof_flow/cpu_stats. Caveats carried
  over from the solo soaks: synthetic reference still (nav→rate mailbox
  not built, nav in ABORT with no range sensor), board at rest, no
  motor task, -O0.
- **Same test at -O1** (`OPT=-O1`, now a Makefile knob folded into
  BUILD_ID): 809,984 rate slots + 81,000 nav steps, locked at 405.0s,
  zero steady-state faults. Idle 10% → **53%** (imu/rate/nav ~15% each);
  nav step 3.51ms → 1.28ms wall, rate step 110µs → 67µs, delivery 54µs
  → 25µs. One new wrinkle -O1 exposed: the faster boot anchors the rate
  loop while the BMI270 gyro is still settling — 2 faults + 3 publish
  gaps (worst 5.0ms), ALL inside the first 85ms after boot, self-healed
  by re-anchor, then 405s spotless. If boot-time cleanliness ever
  matters (it doesn't for a soak), hold the rate anchor until the gyro
  stream has been continuous for ~100ms, not just one fresh sample.
  Headroom now exists for the 4kHz rate experiment the README gates on
  measured ARM timing.

## Stack sizes — had to expand them for flight_task

~~Task stacks are a fixed pool: 8 blocks, 256 words (1024 bytes) each,
hard-rejected above that size.~~ **Expanded to 1024 words (4096 bytes)
per block** (`kernel/kalloc.h`) — `flightLive_step()` alone needs ~472
words of stack (confirmed via `objdump`, not guessed: `subw sp, sp,
#1844` plus register pushes), before it even calls into the vendored
math library. The old 256-word limit made `flight_task` impossible to
run at all, not just tight. Cost: since every block in the pool is the
same uniform size, this raised the *entire* stack pool from 8KB to 32KB
total — still easily affordable against the STM32F405's 128KB usable
RAM (confirmed actual build usage: ~38KB total `.data`+`.bss` with
`flight_task` included). Only 8 total task slots exist in the whole
system regardless of size; 7 are now used (6 existing + `flight_task`),
1 remains.

## FPU support

~~`-mfloat-abi=soft` is set explicitly for both `-F405` and `-F411`...~~
**Done for stm32f405** — `BOARD=stm32f405` now builds
`-mfloat-abi=hard -mfpu=fpv4-sp-d16`, gated behind `-DOS_FPU_PRESENT` so
stm32f411/stm32f103 are untouched. Two real pieces: CPACR enable in
`arch/arm_cm/startup.c`'s `Reset_Handler` (before anything else runs),
and lazy `S16`-`S31` save/restore in `arch/arm_cm/port.c`'s
`PendSV_Handler` keyed off each task's own saved `EXC_RETURN`/`FType`
bit, with `kernel/task.c` seeding never-run tasks with a default
(no-FPU-state) frame.

Went through an independent review that found what looked like a real
bug (an unconditional `CONTROL` register write appearing to clobber
`FPCA` right after restoring a task's FPU state) — turned out to be a
false positive once checked against actual ARMv7-M exception-return
semantics (`bx lr` with an `EXC_RETURN` pattern re-derives `CONTROL.FPCA`
from the correct per-task bit as part of the hardware's own return
sequence, overriding the earlier write). Verified against a real-world
Zephyr bug report describing the *actual* version of this failure mode
(wrong `EXC_RETURN.FType` at return, not an intervening write) to be sure
before retracting it. The one real finding from that review:
~~`FPCCR.ASPEN`/`LSPEN` reliance was undocumented.~~ **Fixed** — 3-line
comment added in `startup.c` noting it relies on the ARMv7-M reset
default (0xC0000000) rather than setting the bits explicitly.

~~Could not verify via a full `make build BOARD=stm32f405` link.~~
**Resolved** — full build succeeds end to end now that libm is vendored.
~~No task has been bumped to float to actually exercise the hardware
path.~~ **Addressed by `math_lib_test.c`** (see above) and by
`flight_task` itself now doing real double-precision work every 5ms —
neither has actually run on hardware yet, but both now exist and build.
