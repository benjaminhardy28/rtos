#include "flight_rate.h"
#include <assert.h>
#include <stdio.h>
/* Exercises both generated halves through the public API, with a nonzero epoch. */
int main(void){
    NavContext nav={0};RateContext rate;FlightConfig cfg;
    flight_default_config(&cfg);cfg.epoch_us=1000000;cfg.compiled_initial_conditions_verified=true;
    assert(flight_nav_reset(&nav,&cfg)==FLIGHT_OK);
    assert(flight_rate_reset(&rate,RATE_4KHZ,cfg.epoch_us));
    NavResult ref;RateDemand out;RateGyro gyro={true,0,{0,0,0}};
    for(unsigned us=0;us<=14000000;us+=250){
        uint64_t t=cfg.epoch_us+us;
        if(us%5000==0){
            FlightSnapshot s={0};s.specific_force_mps2[2]=-9.81;
            s.imu=(FlightSampleInfo){true,true,us/5000,t};
            s.range=(FlightSampleInfo){true,true,us/20000,t-us%20000};
            s.flow=s.range;s.beam_range_m=.4;
            FlightCommand cmd={true,t,FLIGHT_VELOCITY,.4,{us>=8000000 && us<10000000?.12:0,0}};
            FlightError error=flight_nav_step(&nav,t,t,&s,&cmd,&ref);
            assert(flight_rate_reference(&rate,t,error,&ref));
        }
        gyro.capture_us=t;
        assert(flight_rate_step(&rate,t,t,&gyro,&out)==RATE_UPDATED);
        for(int j=0;j<4;j++)assert(out.normalized_thrust[j]>=0 && out.normalized_thrust[j]<=1);
    }
    uint64_t t=gyro.capture_us+250;
    assert(flight_rate_step(&rate,t,t,NULL,&out)==RATE_HELD);
    assert(flight_demand_current(RATE_HELD,&out,out.expires_us-1));
    assert(!flight_demand_current(RATE_HELD,&out,out.expires_us));
    assert(flight_rate_step(&rate,t+750,t+750,NULL,&out)==RATE_FAULT);
    assert(!out.expires_us);
    assert(flight_rate_step(&rate,t+1000,t+1000,&gyro,&out)==RATE_FAULT);
    puts("PASS public navigation/fast API: 14 seconds, held demand, excess gap, latched fault");
}

