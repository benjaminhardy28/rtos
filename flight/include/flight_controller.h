#ifndef FLIGHT_CONTROLLER_H
#define FLIGHT_CONTROLLER_H
#include "flight_fields.h"
#ifdef __cplusplus
extern "C" {
#endif
#include "flightLive.h" /* concrete storage follows generated layout; never packed */
#include <stdint.h>
typedef enum { FLIGHT_OK=0, FLIGHT_BAD_ARGUMENT, FLIGHT_INITIALIZATION_GAP,
    FLIGHT_RESET_REQUIRED, FLIGHT_BAD_TIME, FLIGHT_MISSED_DEADLINE,
    FLIGHT_INVALID_IMU, FLIGHT_INVALID_MEASUREMENT, FLIGHT_BAD_COMMAND,
    FLIGHT_BAD_MOTOR_DEMAND } FlightError;
typedef enum { FLIGHT_HOLD=0, FLIGHT_VELOCITY=1 } FlightCommandMode;
typedef struct {
    uint64_t epoch_us, max_imu_age_us, max_command_age_us;
    bool compiled_initial_conditions_verified; /* see generated configuration */
} FlightConfig;
typedef struct { bool present,valid; uint32_t sequence; uint64_t capture_us; } FlightSampleInfo;
typedef struct {
    double specific_force_mps2[3], angular_rate_radps[3];
    FlightSampleInfo imu;
    double beam_range_m, normalized_flow_radps[2];
    FlightSampleInfo range, flow;
} FlightSnapshot;
typedef struct {
    bool valid;
    uint64_t issued_us;
    FlightCommandMode mode;
    double height_m, velocity_ne_mps[2];
} FlightCommand;
enum { FLIGHT_RANGE_OLD=1, FLIGHT_FLOW_OLD=2, FLIGHT_RANGE_DUPLICATE=4,
       FLIGHT_FLOW_DUPLICATE=8, FLIGHT_RANGE_OUT_OF_ORDER=16, FLIGHT_FLOW_OUT_OF_ORDER=32 };
typedef struct {
    FlightOutput controller;
    double normalized_thrust[4]; /* model order only; NOT ESC throttle */
    unsigned measurement_warnings;
    bool demand_valid; /* false on error or controller abort */
} FlightResult;
typedef struct { bool seen; uint32_t sequence; uint64_t capture_us; } FlightSampleState;
typedef struct FlightContext {
    RT_MODEL_flightLive_T model;
    DW_flightLive_T state;
    double input[20], output[27];
    FlightConfig config;
    FlightSampleState range,flow;
    uint64_t next_tick;
    struct FlightContext *owner;
    bool initialized, faulted;
} FlightContext;
/* Serialize reset against ALL generated execution. One task owns each context.
 * Zero-initialize storage before first use; never move/copy initialized storage. */
FlightError flight_reset(FlightContext *c,const FlightConfig *config);
void flight_default_config(FlightConfig *config);
FlightError flight_validate_config(const FlightConfig *config);
FlightError flight_step(FlightContext *c,uint64_t scheduled_us,uint64_t delivered_us,
                       const FlightSnapshot *s,const FlightCommand *command,FlightResult *out);
/* Validates expected rotor signs before conversion; never blindly applies abs. */
FlightError flight_normalize_motors(const double signed_demand[4],double normalized[4]);
/* model_to_channel[k] is destination channel for model motor k, zero based. */
FlightError flight_permute_motors(const double model[4],const uint8_t model_to_channel[4],double channels[4]);
#ifdef __cplusplus
}
#endif
#endif
