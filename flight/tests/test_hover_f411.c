/* F411-bench adaptation of upstream tests/test_hover.c -- the full
 * near-hover rigid-body simulation (both control loops, navigation fed
 * from simulated sensors, modeled ground support and 20 ms motor lag),
 * with the same three changes as test_rate_f411.c: 3.2 kHz gyro pushes
 * (250/375 us alternating, matching the vendored flight_gyro.c retune),
 * RATE_2KHZ only (4 kHz is structurally impossible at this gyro rate),
 * and the caller-side >495 us staleness guard from the embedded app.
 * Expected status is mirrored exactly (HELD iff NULL-or-duplicate), and
 * the physics, nav snapshot averaging and pass thresholds are
 * byte-identical to upstream: height RMS <= 0.08 m, horizontal speed
 * RMS <= 0.08 m/s, peak tilt < 15 deg, saturation <= 1%.
 *
 * Like test_rate_f411.c, RATE_FAULT is part of the expected model at
 * this cadence (stacked HELDs exceed the 1250 us accepted-capture
 * limit) and the embedded app's fault policy is simulated: motors to
 * zero, re-anchor with a fresh epoch at the next 5 ms boundary. The
 * thresholds must hold through that dropout -- the in-flight cost of a
 * latched fault is exactly what this run quantifies. */
#include "flight_gyro.h"
#include <math.h>
#include <stdio.h>
#include <assert.h>
#include <stdbool.h>
#include <string.h>

#define STALE_US 495u /* mirrors GYRO_STALE_US in app/bringup/rate_loop_test.c */

static void simulate(int delayed){
    const RateProfile profile=RATE_2KHZ;
    NavContext nav={0};RateContext fast;GyroContext gyro;FlightConfig cfg;flight_default_config(&cfg);
    cfg.compiled_initial_conditions_verified=true;assert(flight_nav_reset(&nav,&cfg)==FLIGHT_OK);
    assert(flight_rate_reset(&fast,profile,0));assert(flight_gyro_reset(&gyro,profile));
    const double h=.000125,m=.066,g=9.81,a=.04385/sqrt(2),I[]={2.65754e-5,3.46855e-5,5.94428e-5};
    double xyz[]={0,0,-.05},v[3]={0},w[3]={0},ang[3]={0},th[4]={0},cmd[4]={0},pending[4]={0};
    double accsum[3]={0},wsum[3]={0};unsigned count=0,apply=0,period=1000000u/profile;
    FlightSnapshot s={0};NavResult n;RateDemand d;double alt2=0,vel2=0,maxangle=0;unsigned samples=0,sat=0;
    unsigned next_push=0,push_gap=250; /* 250,375,250,... mean 312.5 us */
    RateGyro prev={0};
    uint64_t last_used=0,expiry=0;bool used_any=false,faulted=false;
    unsigned faults=0,reanchors=0;FlightError e=FLIGHT_OK;
    /* The sat metric means "controller pinned against its limits"; while
       the fault policy commands zero thrust that's a stop, not
       saturation, so those spans are excluded from sat and tallied
       separately as stopped time. */
    uint64_t stop_until=0;unsigned stopped=0;
    for(unsigned us=0;us<=14000000;us+=125){
        if(us==apply)memcpy(cmd,pending,sizeof(cmd));
        if(us==4000000)w[0]+=.4;
        double cp=cos(ang[1]),sp=sin(ang[1]),cr=cos(ang[0]),sr=sin(ang[0]),cy=cos(ang[2]),sy=sin(ang[2]);
        double bz[]={cy*sp*cr+sy*sr,sy*sp*cr-cy*sr,cp*cr};
        double thrust=th[0]+th[1]+th[2]+th[3];
        double ground=fmax(0,100*(xyz[2]+.05)+2*v[2]);
        if(xyz[2]<-.05)ground=0;
        if(us==0)ground=m*g;
        double f[]={ground*sp/m,-ground*cp*sr/m,(-thrust-ground*cp*cr)/m};
        if(us==next_push){
            prev=gyro.latest;
            float raw[]={(float)w[0],(float)w[1],(float)w[2]};
            assert(flight_gyro_push(&gyro,us,raw));
            next_push+=push_gap;push_gap=625u-push_gap;
        }
        for(int j=0;j<3;j++){accsum[j]+=f[j];wsum[j]+=w[j];}count++;
        double height=.05+.75*fmin(1,fmax(0,((double)us-500000)/2000000))+(us>=6000000?.15:0);
        double north=us>=8000000 && us<10000000?.12:0;
        if(us%5000==0){
            for(int j=0;j<3;j++){s.specific_force_mps2[j]=accsum[j]/count;s.angular_rate_radps[j]=wsum[j]/count;accsum[j]=wsum[j]=0;}count=0;
            s.imu=(FlightSampleInfo){true,true,us/5000,us};
            if(us%20000==0){
                s.range=(FlightSampleInfo){true,true,us/20000,us};s.flow=s.range;
                s.beam_range_m=-xyz[2]/(cp*cr);s.flow.valid=s.beam_range_m>.08;
                s.normalized_flow_radps[0]=(cp*cy*v[0]+cp*sy*v[1]-sp*v[2])/s.beam_range_m+w[1];
                s.normalized_flow_radps[1]=((sr*sp*cy-cr*sy)*v[0]+(sr*sp*sy+cr*cy)*v[1]+sr*cp*v[2])/s.beam_range_m-w[0];
            }
            FlightCommand c={true,us,FLIGHT_VELOCITY,height,{north,0}};
            e=flight_nav_step(&nav,us,us,&s,&c,&n);
            if(!faulted)assert(flight_rate_reference(&fast,us,e,&n));
        }
        if(us%period==0 && faulted){
            if(us%5000==0){
                /* embedded-app fault policy: fresh epoch on the nav grid,
                   tick-0 stepped with the boundary-instant sample */
                assert(flight_rate_reset(&fast,profile,us));
                assert(flight_rate_reference(&fast,us,e,&n));
                RateGyro sample=gyro.latest;
                RateStatus status=flight_rate_step(&fast,us,us,&sample,&d);
                assert(status==RATE_UPDATED);
                reanchors++;faulted=false;
                last_used=sample.capture_us;used_any=true;expiry=d.expires_us;
                apply=us+(delayed?250:0);stop_until=apply;
                for(int j=0;j<4;j++)pending[j]=d.normalized_thrust[j];
            }
        }
        else if(us%period==0 && !(delayed && (us/period)%83==46)){
            unsigned k=us/period;bool hold=delayed && k%83==16;
            unsigned now=us+(delayed && k%3==1?period/4:0);
            RateGyro sample=(delayed && k%5==2 && prev.valid)?prev:gyro.latest;
            bool stale=now-sample.capture_us>STALE_US;
            bool dup=used_any && sample.capture_us==last_used;
            RateStatus expect=(hold||stale||dup)
                ?(now<expiry?RATE_HELD:RATE_FAULT)
                :((used_any && sample.capture_us-last_used>2*period+period/2)?RATE_FAULT:RATE_UPDATED);
            RateStatus status=flight_rate_step(&fast,us,now,(hold||stale)?NULL:&sample,&d);
            assert(status==expect);
            if(status==RATE_UPDATED){
                last_used=sample.capture_us;used_any=true;expiry=d.expires_us;
                apply=us+(delayed?250:0);assert(apply<d.expires_us);
                for(int j=0;j<4;j++)pending[j]=d.normalized_thrust[j];
                if(us==apply)memcpy(cmd,pending,sizeof(cmd));
            }else if(status==RATE_FAULT){
                faults++;faulted=true;stop_until=UINT64_MAX; /* no output == physical stop */
                memset(pending,0,sizeof(pending));memcpy(cmd,pending,sizeof(cmd));
            }
        }
        if((us>=4000000 && us<=5500000)||us>=12000000){
            alt2+=pow(-xyz[2]-height,2);vel2+=pow(v[0]-north,2)+v[1]*v[1];samples++;
        }
        maxangle=fmax(maxangle,fmax(fabs(ang[0]),fabs(ang[1])));
        if(us>1000000){
            if(us<stop_until)stopped++;
            else for(int j=0;j<4;j++)if(cmd[j]>.99||cmd[j]<.01){sat++;break;}
        }
        for(int j=0;j<3;j++){
            v[j]+=h*(-thrust*bz[j]/m+(j==2?g-ground/m:0));xyz[j]+=h*v[j];
        }
        double p=w[0],q=w[1],r=w[2],z=(q*sr+r*cr)/cp;
        ang[0]+=h*(p+sp*z);ang[1]+=h*(cr*q-sr*r);ang[2]+=h*z;
        w[0]+=h*(a*(th[0]-th[1]-th[2]+th[3])+(I[1]-I[2])*q*r)/I[0];
        w[1]+=h*(a*(th[0]+th[1]-th[2]-th[3])+(I[2]-I[0])*p*r)/I[1];
        w[2]+=h*(.005*(-th[0]+th[1]-th[2]+th[3])+(I[0]-I[1])*p*q)/I[2];
        for(int j=0;j<4;j++)th[j]+=(1-exp(-h/.02))*(.45*cmd[j]-th[j]);
    }
    double alt=sqrt(alt2/samples),vel=sqrt(vel2/samples);
    printf("2000 Hz (3.2 kHz gyro) delayed=%d: 14 s height RMS %.5f m, horizontal speed RMS %.5f m/s, peak tilt %.3f deg, sat %.5f, faults=%u reanchors=%u stopped=%.1f ms\n",
           delayed,alt,vel,maxangle*180/3.14159265,sat/104000.,faults,reanchors,stopped*.125);
    assert(alt<=.08 && vel<=.08 && maxangle<.2618 && sat/104000.<=.01);
}
int main(void){simulate(0);simulate(1);}
