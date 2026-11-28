#include "flight_gyro.h"
#include <math.h>
#include <string.h>
/* GYRO ACQUISITION RATE (F411 bench retune, 2026-11-27): this front-end
 * was written for the drone's 8 kHz IMU stream (ICM42688P on the F405);
 * the bench board's BMI270 tops out at 3.2 kHz ODR (312.5us), so builds
 * that define FLIGHT_GYRO_FS_3200 (the stm32f411 board flags, and the
 * f411-variant host tests) redesign the filter at fs = 3200 Hz (same
 * fc = 0.20 * PID rate) and widen the sample-spacing gate to match: the
 * wide upper bound tolerates one dropped sample (task preempted across
 * a data-ready) before declaring the stream broken. The default is the
 * upstream 8 kHz tuning, byte-equivalent to the quadcopter repo's copy,
 * so the F405 build and the upstream host tests get the original values
 * with no edits. */
#ifdef FLIGHT_GYRO_FS_3200
#define GYRO_PERIOD_US 312
#define GYRO_FS_HZ     3200.f
#define GYRO_GATE_MIN  250
#define GYRO_GATE_MAX  700
#else
#define GYRO_PERIOD_US 125
#define GYRO_FS_HZ     8000.f
#define GYRO_GATE_MIN  100
#define GYRO_GATE_MAX  150
#endif
bool flight_gyro_reset(GyroContext *c,RateProfile profile){
    if(!c)return false;
    memset(c,0,sizeof(*c));
    if(profile!=RATE_2KHZ && profile!=RATE_4KHZ)return false;
    c->period_us=GYRO_PERIOD_US;
    /* Butterworth fourth order, fc = 0.20 * PID rate. */
    const float q[2]={0.5411961f,1.3065630f};
    float w=6.283185307f*.20f*(float)profile/GYRO_FS_HZ;
    for(int j=0;j<2;j++){
        float a=sinf(w)/(2*q[j]), b=(1-cosf(w))/(2*(1+a));
        float *k=c->coefficients[j];
        k[0]=b;k[1]=2*b;k[2]=b;k[3]=-2*cosf(w)/(1+a);k[4]=(1-a)/(1+a);
    }
    return true;
}
bool flight_gyro_push(GyroContext *c,uint64_t t,const float rate[3]){
    if(!c||!c->period_us||c->fault)return false;
    if(!rate||(c->started&&(t<=c->last_us||t-c->last_us<GYRO_GATE_MIN||t-c->last_us>GYRO_GATE_MAX)))goto bad;
    for(int i=0;i<3;i++)if(!isfinite(rate[i])||fabsf(rate[i])>10.f)goto bad;
    for(int i=0;i<3;i++){
        float x=rate[i];
        for(int j=0;j<2;j++){
            float *k=c->coefficients[j],*z=c->z[j][i];
            if(!c->started){z[0]=(1-k[0])*x;z[1]=(k[2]-k[4])*x;}
            float y=k[0]*x+z[0];z[0]=k[1]*x-k[3]*y+z[1];z[1]=k[2]*x-k[4]*y;x=y;
        }
        c->latest.body_rad_s[i]=x;
    }
    c->started=true;c->last_us=t;c->latest.valid=true;c->latest.capture_us=t;return true;
bad:
    c->fault=true;c->latest.valid=false;return false;
}
