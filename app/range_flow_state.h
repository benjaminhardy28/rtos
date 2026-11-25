#pragma once

// Last-known-sample snapshot for the MTF-02P range + optic flow sensor,
// shared between tof_flow_task (producer -- decodes MSPv2 frames, see
// app/tof_flow_task.c) and the flight controller task (consumer -- reads
// once per flight_step() cycle). Both sides are ordinary tasks (not an
// ISR/task pair like bsp/stm32f405/uart.c's ring buffer), so this uses a
// real blocking mutex rather than an IRQ-disable critical section.
//
// present: a sample has been decoded for this sensor at least once since
//   range_flow_state_init(). Independent of valid -- the last sample can
//   be present but low quality.
// valid: the last sample met its quality threshold.
// sequence: increments once per decoded frame of this kind (see
//   tof_flow_task.c). The sensor runs slower (~50Hz) than the flight
//   control loop (200Hz) will, so most reads see the same sample as the
//   read before -- flight_controller.c's fresh() uses sequence to tell
//   "still the same sample" apart from "a new one just arrived."
// capture_us: monotonic microsecond timestamp taken at decode time (not
//   read time) -- feeds the controller's staleness checks.
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double value_m;
    uint32_t sequence;
    uint64_t capture_us;
    bool present;
    bool valid;
} range_sample_t;

typedef struct {
    double value_radps[2];
    uint32_t sequence;
    uint64_t capture_us;
    bool present;
    bool valid;
} flow_sample_t;

void range_flow_state_init(void);

// Called by tof_flow_task after a frame decodes successfully. Caller owns
// sequence numbering, timestamping, and the quality->valid decision --
// see tof_flow_task.c.
void range_flow_publish_range(double value_m, uint32_t sequence, uint64_t capture_us, bool valid);
void range_flow_publish_flow(const double value_radps[2], uint32_t sequence, uint64_t capture_us, bool valid);

// Called by the flight control task once per cycle. Copies both samples
// under a single lock/unlock pair.
void range_flow_read(range_sample_t *range_out, flow_sample_t *flow_out);
