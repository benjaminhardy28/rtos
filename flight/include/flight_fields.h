#ifndef FLIGHT_FIELDS_H
#define FLIGHT_FIELDS_H
#include <stdbool.h>
/* INIT/RAMP identify frozen legacy fixtures; the live model returns 2..4. */
typedef enum { FLIGHT_MODE_INIT=0, FLIGHT_MODE_RAMP=1, FLIGHT_MODE_HOVER=2,
    FLIGHT_MODE_FLOW_STALE=3, FLIGHT_MODE_ABORT=4 } FlightMode;
typedef struct {
    double position_ned_m[3];
    double yaw_pitch_roll_rad[3];
    double body_vx_vy_down_vz_mps[3];
    double body_rates_radps[3];
    double sensor_age_s[2], effective_accel_bias_ne[2];
    bool range_updated, flow_updated;
} FlightEstimates;
typedef struct {
    double signed_motor_demand[4];
    FlightEstimates estimate;
    double height_reference_m, velocity_reference_ne_mps[2];
    FlightMode mode;
    bool abort_requested;
} FlightOutput;
#endif
