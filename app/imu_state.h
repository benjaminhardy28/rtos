#pragma once

// Last known IMU sample, shared between imu_task (producer, see
// app/imu_task.c) and the flight control task (consumer). Same mutex
// guarded single copy pattern as range_flow_state.h.
//
// The IMU runs faster (1kHz) than the 200Hz control loop will, so a
// read should normally see a sample well under 1ms old. sequence is
// still filled in since FlightSampleInfo always carries one.
#include <stdbool.h>
#include <stdint.h>

typedef struct {
    double specific_force_mps2[3];
    double angular_rate_radps[3];
    uint32_t sequence;
    uint64_t capture_us;
    bool present;
    bool valid;
} imu_sample_state_t;

void imu_state_init(void);

// Called by imu_task after each imu_read(). Caller owns sequence
// numbering, timestamping, unit conversion, and the valid decision,
// see imu_task.c.
void imu_state_publish(const double specific_force_mps2[3], const double angular_rate_radps[3],
                        uint32_t sequence, uint64_t capture_us, bool valid);

// Called by the flight control task once per cycle.
void imu_state_read(imu_sample_state_t *out);
