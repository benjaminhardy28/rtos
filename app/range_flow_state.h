#pragma once

// Last known sample snapshot for the MTF-02P range and optic flow sensor,
// shared between tof_flow_task (producer, see app/tof_flow_task.c) and
// the flight control task (consumer). Guarded by a real blocking mutex.
//
// present means a sample has been decoded at least once. valid means the
// last sample met its quality threshold. sequence increments once per
// decoded frame; capture_us is the microsecond timestamp taken at decode time.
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
// sequence numbering, timestamping, and the quality to valid decision,
// see tof_flow_task.c.
void range_flow_publish_range(double value_m, uint32_t sequence, uint64_t capture_us, bool valid);
void range_flow_publish_flow(const double value_radps[2], uint32_t sequence, uint64_t capture_us, bool valid);

// Called by the flight control task once per cycle. Copies both samples
// under a single lock/unlock pair.
void range_flow_read(range_sample_t *range_out, flow_sample_t *flow_out);
