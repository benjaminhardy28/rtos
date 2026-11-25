Motor/ESC bring-up testing -- status as of 2026-11-25

Board: BETAFPV F4 2-3S 20A AIO FC V1 (STM32F405RGT6 + onboard 4-in-1
BLHeli_S/Bluejay ESC). Motors: BETAFPV 1103 11000KV (2S-rated). Battery
at time of testing: Tattu 450mAh 2S 75C, found to be severely
over-discharged (~2.5V measured on a pack that should read ~7.4-8.4V).

WORKS
-----
- DSHOT150 signal generation, verified correct at every level checked:
  - DMA burst actually completes (NDTR hits 0, EN auto-clears) after
    fixing a bug where leftover LIFCR flags blocked re-arming on repeated
    sends (bsp/stm32f405/dshot.c, dma_burst_send()).
  - GPIO pin genuinely toggles at the correct ~150kHz carrier frequency,
    confirmed via direct IDR polling (stage_m7_pin_probe_test.c) -- not
    just "looks right in code," actually measured on the real pin.
  - Frame structure has a proper idle-low gap between frames after adding
    2 padding bit-periods (CCR=0) past the 16 real bits -- without this,
    the signal was one continuous unbroken pulse train with no frame
    boundary, which a real DSHOT receiver can't sync to.
  - Duty-cycle ratio corrected to 35%/70% (196/392 ticks of 560), matching
    Betaflight's actual production constants (MOTOR_BIT_0=7, MOTOR_BIT_1=14,
    MOTOR_BITLENGTH=20) exactly -- the original 37.5%/75% was a bad memory
    of "the DSHOT timing table," not checked against a real source.
  - Pin/AF mapping (PB0/PB1/TIM3_CH3-4, PA2/PA3/TIM2_CH3-4) cross-checked
    directly against the real BEFH-BETAFPVF405.config unified target file
    -- confirmed correct, not just "looks right."
  - CRC formula and bit ordering (MSB-first) match Betaflight's dshot.c
    exactly.
- Plain 50Hz PWM: ESC acknowledges the signal with a beep/tone response
  (distinct from the boot chime) at 1300-1500us on individual motors.
  This is the ONE thing so far that gets any kind of reaction beyond the
  power-on chime.
- ESC's own power-on chime: fires reliably whenever the battery is freshly
  connected (confirmed across dozens of test cycles).

DOES NOT WORK (confirmed, not just "untested")
-----------------------------------------------
- DSHOT BEEP1 special command: produces ZERO response beyond the initial
  power-on chime, tested in isolation (no PWM beforehand) TWICE, carefully,
  after every known signal-level bug was fixed. This is a real, repeated
  negative result, not a fluke -- whatever beeps were heard in combined
  PWM+DSHOT test runs are attributable to the PWM phase, not DSHOT.
- DSHOT real throttle commands: never produced any motor motion at any
  value tested (150, 500, 1700 out of 2047), before OR after the DMA/
  padding/duty-cycle fixes.
- Plain PWM real throttle (1300-1500us, ~15-50%): ESC beeps (acknowledges
  signal) but motors never actually spin or show any felt vibration/torque,
  even with an ESC throttle-endpoint recalibration attempt (hold MAX at
  boot, then MIN) -- inconclusive because of battery-timing issues (see
  below), not a clean negative result like the DSHOT cases.

LIKELY ROOT CAUSE (not yet confirmed, pending new battery)
------------------------------------------------------------
- Battery measured ~2.5V on a 2S pack that should read ~7.4-8.4V --
  severely over-discharged, possibly permanently damaged. This plausibly
  explains "ESC acknowledges signal (beep) but motor never spins": enough
  power to boot the ESC logic and play a brief tone, not enough to
  actually drive a motor against any real load. Does NOT fully explain why
  DSHOT specifically never got even an acknowledgment beep while PWM did
  -- that gap is still open.
- New batteries have been ordered (2S, ~450mAh class, standard LiPo
  chemistry, JST-SYP-2P connector, with balance lead for charging).
  Motor/ESC testing is blocked until these arrive -- the onboard ESC is
  powered exclusively from the battery input (confirmed: USB 5V has no
  electrical path to the motor power stage, by hardware design).

OPEN QUESTIONS FOR NEXT SESSION
--------------------------------
- With a healthy battery: does a real throttle command (DSHOT or PWM)
  actually spin a motor now? This is the real test of whether the battery
  was the whole story.
- If PWM throttle works but DSHOT still doesn't, even with healthy power,
  that reopens the DSHOT investigation with power ruled out -- would need
  to look at protocol-level ESC behavior (e.g. does Bluejay actually need
  an explicit protocol-select step rather than relying on signal
  auto-detection, contrary to what was found in earlier research).
