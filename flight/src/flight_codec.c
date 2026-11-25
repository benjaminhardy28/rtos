#include "flight_codec.h"
#include <string.h>
enum { ACCEL=0, GYRO=3, RANGE=6, FLOW=7, RANGE_NEW=9, FLOW_NEW=10,
       RANGE_VALID=11, FLOW_VALID=12, RANGE_TIME=13, FLOW_TIME=14 };
void flight_pack_measurements(const FlightMeasurements *s,double u[20]) {
    for(int k=0;k<3;k++){u[ACCEL+k]=s->specific_force[k];u[GYRO+k]=s->angular_rate[k];}
    u[RANGE]=s->range_m;
    for(int k=0;k<2;k++)u[FLOW+k]=s->normalized_flow[k];
    u[RANGE_NEW]=s->range_new;u[FLOW_NEW]=s->flow_new;
    u[RANGE_VALID]=s->range_valid;u[FLOW_VALID]=s->flow_valid;
    u[RANGE_TIME]=s->range_capture_s;u[FLOW_TIME]=s->flow_capture_s;
}
void flight_unpack_output(const double y[27],FlightOutput *o) {
    memset(o,0,sizeof(*o));
    for(int k=0;k<4;k++)o->signed_motor_demand[k]=y[k];
    for(int k=0;k<3;k++){
        o->estimate.position_ned_m[k]=y[4+k];o->estimate.yaw_pitch_roll_rad[k]=y[7+k];
        o->estimate.body_vx_vy_down_vz_mps[k]=y[10+k];o->estimate.body_rates_radps[k]=y[13+k];
    }
    for(int k=0;k<2;k++){
        o->estimate.sensor_age_s[k]=y[16+k];o->estimate.effective_accel_bias_ne[k]=y[20+k];
        o->velocity_reference_ne_mps[k]=y[23+k];
    }
    o->estimate.range_updated=y[18]!=0;o->estimate.flow_updated=y[19]!=0;
    o->height_reference_m=y[22];o->mode=(FlightMode)(int)y[25];o->abort_requested=y[26]!=0;
}
void flight_output_vector(const FlightOutput *o,double y[27]) {
    for(int k=0;k<4;k++)y[k]=o->signed_motor_demand[k];
    for(int k=0;k<3;k++){
        y[4+k]=o->estimate.position_ned_m[k];y[7+k]=o->estimate.yaw_pitch_roll_rad[k];
        y[10+k]=o->estimate.body_vx_vy_down_vz_mps[k];y[13+k]=o->estimate.body_rates_radps[k];
    }
    for(int k=0;k<2;k++){
        y[16+k]=o->estimate.sensor_age_s[k];y[20+k]=o->estimate.effective_accel_bias_ne[k];
        y[23+k]=o->velocity_reference_ne_mps[k];
    }
    y[18]=o->estimate.range_updated;y[19]=o->estimate.flow_updated;
    y[22]=o->height_reference_m;y[25]=o->mode;y[26]=o->abort_requested;
}
