/* F411-bench adaptation of upstream tests/test_rate.c (quadcopter repo,
 * branch multirate) -- same roll-axis plant, disturbance masks and
 * stability thresholds, but driven the way THIS tree actually runs the
 * library on the F411/BMI270 bench:
 *
 *  - gyro pushed at 3.2 kHz, not 8 kHz: capture intervals alternate
 *    250/375 us (mean 312.5 us), matching the vendored flight_gyro.c
 *    retune (fs=3200, push gate 250..700 us) -- the upstream test's
 *    125 us pushes would fault that gate on the very first sample.
 *  - RATE_2KHZ only: the 4 kHz profile's 250 us max gyro age is tighter
 *    than the BMI270's 312.5 us sample period, structurally impossible
 *    on this bench (needs the F405's 8 kHz ICM42688P).
 *  - caller-side staleness guard, same as app/bringup/rate_loop_test.c:
 *    samples older than 495 us at delivery are passed as NULL (RATE_HELD
 *    path). At this cadence the delayed-sample masks can push age past
 *    the library's 500 us hard-fault line (flight_rate.c faults, it does
 *    not hold, on a too-old sample) -- the guard is part of the calling
 *    convention being validated, not a test convenience.
 *  - expected status is mirrored exactly: HELD iff the slot got NULL
 *    (forced gap or stale) or a capture the kernel already consumed
 *    (coarse pushes make "previous sample" a genuine duplicate at some
 *    slot phases); UPDATED otherwise. No assert is weakened.
 *  - RATE_FAULT is part of the expected model, not a failure: at this
 *    cadence the combined mask stacks a forced-gap HELD onto a stale
 *    HELD, putting 1500 us between accepted captures -- over the
 *    library's 1250 us limit, so it latches by design ("a skipped slot
 *    and jitter cannot be added indefinitely"). 8 kHz callers never get
 *    two HELDs in a row from this suite; 3.2 kHz callers must own a
 *    fault policy. Modeled here exactly as the embedded app does it:
 *    demand treated as physical stop (motors zeroed), re-anchor with a
 *    fresh epoch on the next 5 ms nav boundary (a push lands exactly on
 *    every boundary since 5000 % 625 == 0, giving the epoch-instant
 *    tick-0 sample the contract demands).
 *
 * Plant integration stays at 125 us and the pass thresholds are
 * byte-identical to upstream: peak roll < 0.16 rad, final < 0.01 rad,
 * residual rate < 0.025 rad/s -- they must hold THROUGH the modeled
 * fault/stop/re-anchor dropout. */
#include "flight_gyro.h"
#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>

#define STALE_US 495u /* mirrors GYRO_STALE_US in app/bringup/rate_loop_test.c */

static void disturbance(int delayed){
    const unsigned period=1000000u/RATE_2KHZ;
    RateContext fast;GyroContext gyro;NavResult nav={0};RateDemand output={0};
    assert(flight_rate_reset(&fast,RATE_2KHZ,0));assert(flight_gyro_reset(&gyro,RATE_2KHZ));
    nav.demand_valid=true;nav.reference[0]=-.64746f;
    double roll=0,rate=0,torque=0,requested=0,pending=0,peak=0,squared=0;
    unsigned apply=0,misses=0,held=0,updates=0,faults=0,reanchors=0;
    unsigned next_push=0,push_gap=250; /* 250,375,250,... mean 312.5 us */
    RateGyro previous={0};
    uint64_t last_used=0,expiry=0;bool used_any=false,faulted=false;
    for(unsigned t=0;t<2000000;t+=125){
        if(t==apply)requested=pending;
        if(t==250000)rate+=1.0;
        if(t%5000==0 && !faulted){nav.reference[3]=(float)(-4*roll);assert(flight_rate_reference(&fast,t,FLIGHT_OK,&nav));}
        if(t==next_push){
            previous=gyro.latest;
            float w[3]={(float)rate,0,0};assert(flight_gyro_push(&gyro,t,w));
            next_push+=push_gap;push_gap=625u-push_gap;
        }
        if(t%period==0){
            unsigned tick=t/period;
            if(faulted){
                if(t%5000==0){
                    /* embedded-app fault policy: fresh epoch on the nav grid,
                       tick-0 stepped with the boundary-instant sample */
                    assert(flight_rate_reset(&fast,RATE_2KHZ,t));
                    nav.reference[3]=(float)(-4*roll);
                    assert(flight_rate_reference(&fast,t,FLIGHT_OK,&nav));
                    RateGyro sample=gyro.latest;
                    RateStatus s=flight_rate_step(&fast,t,t,&sample,&output);
                    assert(s==RATE_UPDATED);
                    updates++;reanchors++;faulted=false;
                    last_used=sample.capture_us;used_any=true;expiry=output.expires_us;
                    const double *u=output.normalized_thrust;
                    pending=.45*(.04385/sqrt(2.0))*(u[0]-u[1]-u[2]+u[3]);
                    apply=t+((delayed&16)?250:125);
                }
            }
            else if((delayed&1) && tick%83==46){misses++;}
            else{
                bool gap=(delayed&2) && tick%83==16;
                unsigned now=t+((delayed&4) && tick%3==1?period/4:0);
                RateGyro sample=((delayed&8) && tick%5==2 && previous.valid)?previous:gyro.latest;
                bool stale=now-sample.capture_us>STALE_US;
                bool dup=used_any && sample.capture_us==last_used;
                RateStatus expect=(gap||stale||dup)
                    ?(now<expiry?RATE_HELD:RATE_FAULT)
                    :((used_any && sample.capture_us-last_used>2*period+period/2)?RATE_FAULT:RATE_UPDATED);
                RateStatus s=flight_rate_step(&fast,t,now,(gap||stale)?NULL:&sample,&output);
                assert(s==expect);
                if(s==RATE_UPDATED){
                    updates++;last_used=sample.capture_us;used_any=true;expiry=output.expires_us;
                    const double *u=output.normalized_thrust;
                    pending=.45*(.04385/sqrt(2.0))*(u[0]-u[1]-u[2]+u[3]);
                    apply=t+((delayed&16)?250:((now-t+124)/125)*125);
                    assert(apply<output.expires_us);
                }else if(s==RATE_HELD)held++;
                else{faults++;faulted=true;requested=pending=0;} /* no output == physical stop */
            }
        }
        if(t==apply)requested=pending;
        torque+=(requested-torque)*(1-exp(-.000125/.020));
        rate+=.000125*torque/2.6575449683333338e-5;
        roll+=.000125*rate;peak=fmax(peak,fabs(roll));squared+=rate*rate;
        assert(isfinite(rate));
    }
    assert(peak<.16 && fabs(roll)<.01 && fabs(rate)<.025);
    printf("2000 Hz (3.2 kHz gyro) delayed=%d updates=%u missed=%u held=%u faults=%u reanchors=%u peak=%.5f rad final=%.6f rad rms_rate=%.5f\n",
           delayed,updates,misses,held,faults,reanchors,peak,roll,sqrt(squared/16000));
}
int main(void){
    int masks[]={0,1,2,4,8,16,31};
    for(unsigned j=0;j<sizeof(masks)/sizeof(masks[0]);j++)disturbance(masks[j]);
    return 0;
}
