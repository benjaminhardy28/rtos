// DSHOT150 motor output for this board's onboard 4-in-1 ESC (4 independent
// EFM8BB51/Bluejay chips, one per motor -- see dshot.c for the full pin/
// timer/DMA breakdown).
//
// Staged bring-up (see conversation/commit history for the full plan):
//   M1: GPIO + timer config, fixed non-DSHOT test duty -- done.
//   M2: real DSHOT frame encoding (CRC, bit expansion) -- done.
//   M3: DMA burst wiring -- done. dshot_task (app.c) currently just
//       resends the DISARM command (value 0) on a loop; nothing in this
//       codebase commands a nonzero throttle yet.
//   M4 (not yet exercised): dshot_set_throttle() with one of DSHOT's
//       special beep-command values (1-5) -- audible, props-off way to
//       verify framing/timing/CRC end-to-end before ever touching real
//       throttle values.
//   M5 (not yet exercised): low, momentary, props-off throttle tests.
#pragma once
#include <stdint.h>

// Motor indices match the board's own MOTOR1-4 numbering (and this
// silkscreen's ESC1-4 labels) -- NOT array/C-style 0-indexing beyond this
// enum existing to make call sites self-documenting.
typedef enum {
    DSHOT_MOTOR_1 = 0, // PB0 / TIM3_CH3
    DSHOT_MOTOR_2 = 1, // PB1 / TIM3_CH4
    DSHOT_MOTOR_3 = 2, // PA3 / TIM2_CH4
    DSHOT_MOTOR_4 = 3, // PA2 / TIM2_CH3
} dshot_motor_t;

// Configures all 4 motor pins/timers and the two DMA1 burst streams
// (TIM2_UP -> Stream1, TIM3_UP -> Stream2). All 4 motors default to 0
// (DSHOT's disarm/no-command value) until dshot_set_throttle() is called.
void dshot_init(void);

// value: 0 = disarm/no command. 1-47 = DSHOT special commands (e.g. 1-5
// are the standard beep commands). 48-2047 = throttle, linearly mapped
// (48 = 0%, 2047 = 100%). Just updates the stored per-motor value --
// doesn't transmit anything by itself, see dshot_send_all().
void dshot_set_throttle(dshot_motor_t motor, uint16_t value);

// Encodes all 4 motors' current values into DSHOT frames and kicks off
// both DMA bursts (fire-and-forget -- doesn't block waiting for the
// transfer to finish). Call this periodically; DSHOT ESCs (including this
// board's Bluejay firmware) expect to keep seeing fresh frames or they'll
// treat the signal as lost.
void dshot_send_all(void);
