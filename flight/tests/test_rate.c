#include "flight_gyro.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static void disturbance(RateProfile profile,int delayed){
    const unsigned period=1000000u/profile;
    RateContext fast;GyroContext gyro;NavResult nav={0};RateDemand output={0};
    assert(flight_rate_reset(&fast,profile,0));assert(flight_gyro_reset(&gyro,profile));
    nav.demand_valid=true;nav.reference[0]=-.64746f;
    double roll=0,rate=0,torque=0,requested=0,pending=0,peak=0,squared=0;
    unsigned apply=0,misses=0,held=0,updates=0;
    for(unsigned t=0;t<2000000;t+=125){
        if(t==apply)requested=pending;
        if(t==250000)rate+=1.0;
        if(t%5000==0){nav.reference[3]=(float)(-4*roll);assert(flight_rate_reference(&fast,t,FLIGHT_OK,&nav));}
        RateGyro previous=gyro.latest; float w[3]={(float)rate,0,0};assert(flight_gyro_push(&gyro,t,w));
        if(t%period==0){
            unsigned tick=t/period;
            if((delayed&1) && tick%83==46){misses++;}
            else{
                bool gap=(delayed&2) && tick%83==16;
                unsigned now=t+((delayed&4) && tick%3==1?period/4:0);
                RateGyro sample=gyro.latest;
                
                /* Feed actual previous sample when simulating delivery lag. */
                
                if((delayed&8) && tick%5==2)sample=previous;
                RateStatus s=flight_rate_step(&fast,t,now,gap?NULL:&sample,&output);
                assert(s==(gap?RATE_HELD:RATE_UPDATED));
                if(s==RATE_UPDATED){
                    updates++;
                    const double *u=output.normalized_thrust;
                    pending=.45*(.04385/sqrt(2.0))*(u[0]-u[1]-u[2]+u[3]);
                    apply=t+((delayed&16)?250:((now-t+124)/125)*125);
                    assert(apply<output.expires_us);
                }else held++;
            }
        }
        if(t==apply)requested=pending;
        torque+=(requested-torque)*(1-exp(-.000125/.020));
        rate+=.000125*torque/2.6575449683333338e-5;
        roll+=.000125*rate;peak=fmax(peak,fabs(roll));squared+=rate*rate;
        assert(isfinite(rate));
    }
    assert(peak<.16 && fabs(roll)<.01 && fabs(rate)<.025);
    printf("%u Hz delayed=%d updates=%u missed=%u held=%u peak=%.5f rad final=%.6f rad rms_rate=%.5f\n",
           profile,delayed,updates,misses,held,peak,roll,sqrt(squared/16000));
}
int main(void){
    int masks[]={0,1,2,4,8,16,31};
    for(unsigned j=0;j<sizeof(masks)/sizeof(masks[0]);j++){disturbance(RATE_2KHZ,masks[j]);disturbance(RATE_4KHZ,masks[j]);}
    return 0;
}



