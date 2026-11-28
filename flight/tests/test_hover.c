/* Independent nominal near-hover plant, Euler rigid body, flat ground, 20 ms motor lag.
 * Body gyro and specific force feed both loops; navigation never receives true attitude. */
#include "flight_gyro.h"
#include <math.h>
#include <stdio.h>
#include <assert.h>
#include <string.h>
static void simulate(RateProfile profile,int delayed){
    NavContext nav={0};RateContext fast;GyroContext gyro;FlightConfig cfg;flight_default_config(&cfg);
    cfg.compiled_initial_conditions_verified=true;assert(flight_nav_reset(&nav,&cfg)==FLIGHT_OK);
    assert(flight_rate_reset(&fast,profile,0));assert(flight_gyro_reset(&gyro,profile));
    const double h=.000125,m=.066,g=9.81,a=.04385/sqrt(2),I[]={2.65754e-5,3.46855e-5,5.94428e-5};
    double xyz[]={0,0,-.05},v[3]={0},w[3]={0},ang[3]={0},th[4]={0},cmd[4]={0},pending[4]={0};
    double accsum[3]={0},wsum[3]={0};unsigned count=0,apply=0,period=1000000u/profile;
    FlightSnapshot s={0};NavResult n;RateDemand d;double alt2=0,vel2=0,maxangle=0;unsigned samples=0,sat=0;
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
        float raw[]={(float)w[0],(float)w[1],(float)w[2]};RateGyro prev=gyro.latest;
        assert(flight_gyro_push(&gyro,us,raw));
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
            FlightError e=flight_nav_step(&nav,us,us,&s,&c,&n);
            assert(flight_rate_reference(&fast,us,e,&n));
        }
        if(us%period==0 && !(delayed && (us/period)%83==46)){
            unsigned k=us/period;bool hold=delayed && k%83==16;
            RateGyro sample=delayed && k%5==2?prev:gyro.latest;
            RateStatus status=flight_rate_step(&fast,us,us+(delayed&&k%3==1?period/4:0),hold?NULL:&sample,&d);
            assert(status==(hold?RATE_HELD:RATE_UPDATED));
            if(status==RATE_UPDATED){
                apply=us+(delayed?250:0);assert(apply<d.expires_us);
                for(int j=0;j<4;j++)pending[j]=d.normalized_thrust[j];
                if(us==apply)memcpy(cmd,pending,sizeof(cmd));
            }
        }
        if((us>=4000000 && us<=5500000)||us>=12000000){
            alt2+=pow(-xyz[2]-height,2);vel2+=pow(v[0]-north,2)+v[1]*v[1];samples++;
        }
        maxangle=fmax(maxangle,fmax(fabs(ang[0]),fabs(ang[1])));
        if(us>1000000)for(int j=0;j<4;j++)if(cmd[j]>.99||cmd[j]<.01){sat++;break;}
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
    printf("%u Hz delayed=%d: 14 s height RMS %.5f m, horizontal speed RMS %.5f m/s, peak tilt %.3f deg, sat %.5f\n",
           profile,delayed,alt,vel,maxangle*180/3.14159265,sat/104000.);
    assert(alt<=.08 && vel<=.08 && maxangle<.2618 && sat/104000.<=.01);
}
int main(void){simulate(RATE_2KHZ,0);simulate(RATE_2KHZ,1);simulate(RATE_4KHZ,0);simulate(RATE_4KHZ,1);}

