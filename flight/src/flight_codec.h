#ifndef FLIGHT_CODEC_H
#define FLIGHT_CODEC_H
#include "flight_fields.h"
/* Private reset-relative transport representation. Application uses the
 * uint64-microsecond FlightSnapshot contract in flight_controller.h. */
typedef struct {
    double specific_force[3], angular_rate[3];
    double range_m, normalized_flow[2];
    bool range_new, flow_new, range_valid, flow_valid;
    double range_capture_s, flow_capture_s;
} FlightMeasurements;
/* Transport indices confined to this implementation boundary. */
void flight_pack_measurements(const FlightMeasurements *s, double u[20]);
void flight_unpack_output(const double y[27], FlightOutput *o);
void flight_output_vector(const FlightOutput *o, double y[27]);
#endif
