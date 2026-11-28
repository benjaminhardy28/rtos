#include "flight_nav.h"
#include "flight_codec.h"
#include <float.h>
#include <limits.h>
#include <math.h>
#include <string.h>
_Static_assert(CHAR_BIT==8 && sizeof(float)==4 && sizeof(double)==8,"IEEE sizes required");
_Static_assert(FLT_MANT_DIG==24 && DBL_MANT_DIG==53 && sizeof(uint32_t)==4,"Precision mismatch");
enum { TIME=15, HEIGHT=16, NORTH=17, EAST=18, COMMAND_MODE=19 };
static FlightError fault(NavContext *c,FlightError e,uint64_t t){
    (void)t;
    c->faulted=true;
    return e;
}
void flight_default_config(FlightConfig *config){
    if(config)*config=(FlightConfig){0,10000,100000,false};
}
FlightError flight_validate_config(const FlightConfig *config){
    if(!config||!config->max_imu_age_us||!config->max_command_age_us||config->epoch_us>UINT64_MAX-5000)
        return FLIGHT_BAD_ARGUMENT;
    if(!config->compiled_initial_conditions_verified)return FLIGHT_INITIALIZATION_GAP;
    return FLIGHT_OK;
}
FlightError flight_nav_reset(NavContext *c,const FlightConfig *config){
    if(!c||!config)return FLIGHT_BAD_ARGUMENT;
    FlightError e=flight_validate_config(config);
    if(e!=FLIGHT_OK){memset(c,0,sizeof(*c));return e;}
    FlightConfig copy=*config;
    memset(c,0,sizeof(*c));c->config=copy;c->model.dwork=&c->state;
    flightNav_initialize(&c->model,c->input,c->output);
    c->owner=c;c->initialized=true;return FLIGHT_OK;
}
FlightError flight_permute_motors(const double model[4],const uint8_t map[4],double channels[4]){
    if(!model||!map||!channels)return FLIGHT_BAD_ARGUMENT;
    double result[4];unsigned seen=0;
    for(int k=0;k<4;k++){
        if(map[k]>3||(seen&(1u<<map[k]))||!isfinite(model[k])||model[k]<0||model[k]>1){
            memset(channels,0,4*sizeof(double));return FLIGHT_BAD_MOTOR_DEMAND;
        }
        seen|=1u<<map[k];result[map[k]]=model[k];
    }
    memcpy(channels,result,sizeof(result));return FLIGHT_OK;
}
FlightError flight_normalize_motors(const double d[4],double n[4]){
    static const double spin[4]={1,-1,1,-1};
    if(!d||!n)return FLIGHT_BAD_ARGUMENT;
    double values[4];
    for(int k=0;k<4;k++){
        values[k]=d[k]*spin[k];
        if(!isfinite(values[k])||values[k]<0||values[k]>500){
            memset(n,0,4*sizeof(double));return FLIGHT_BAD_MOTOR_DEMAND;
        }
    }
    for(int k=0;k<4;k++)n[k]=values[k]/500;
    return FLIGHT_OK;
}
static bool fresh(const FlightSampleInfo *s,FlightSampleState *last,uint64_t epoch,
                  unsigned old,unsigned duplicate,unsigned ordering,unsigned *warnings){
    if(!s->present)return false;
    if(s->capture_us<epoch){*warnings|=old;return false;}
    if(last->seen){
        uint32_t delta=s->sequence-last->sequence;
        if(s->capture_us==last->capture_us||delta==0){*warnings|=duplicate;return false;}
        if(s->capture_us<last->capture_us||delta>=UINT32_C(0x80000000)){
            *warnings|=ordering;return false;
        }
    }
    last->seen=true;last->sequence=s->sequence;last->capture_us=s->capture_us;return true;
}
FlightError flight_nav_step(NavContext *c,uint64_t scheduled,uint64_t delivered,
                       const FlightSnapshot *s,const FlightCommand *cmd,NavResult *out){
    if(out)memset(out,0,sizeof(*out));
    if(!c||!s||!cmd||!out)return FLIGHT_BAD_ARGUMENT;
    if(!c->initialized||c->owner!=c||c->faulted)return FLIGHT_RESET_REQUIRED;
    if(scheduled<c->config.epoch_us||c->next_tick>UINT32_MAX||
       scheduled-c->config.epoch_us!=c->next_tick*UINT64_C(5000)||delivered<scheduled)
        return fault(c,FLIGHT_BAD_TIME,scheduled);
    if(delivered-scheduled>=5000)return fault(c,FLIGHT_MISSED_DEADLINE,scheduled);
    if(!s->imu.present||!s->imu.valid||s->imu.capture_us<c->config.epoch_us||
       s->imu.capture_us>scheduled||delivered-s->imu.capture_us>c->config.max_imu_age_us)
        return fault(c,FLIGHT_INVALID_IMU,scheduled);
    for(int k=0;k<3;k++)if(!isfinite(s->specific_force_mps2[k])||!isfinite(s->angular_rate_radps[k]))
        return fault(c,FLIGHT_INVALID_IMU,scheduled);
    if(!isfinite(s->beam_range_m)||!isfinite(s->normalized_flow_radps[0])||!isfinite(s->normalized_flow_radps[1]))
        return fault(c,FLIGHT_INVALID_MEASUREMENT,scheduled);
    if((s->range.present&&s->range.capture_us>scheduled)||(s->flow.present&&s->flow.capture_us>scheduled))
        return fault(c,FLIGHT_BAD_TIME,scheduled);
    if(!cmd->valid||cmd->issued_us<c->config.epoch_us||cmd->issued_us>scheduled||
       delivered-cmd->issued_us>c->config.max_command_age_us||
       (cmd->mode!=FLIGHT_HOLD&&cmd->mode!=FLIGHT_VELOCITY)||!isfinite(cmd->height_m)||
       !isfinite(cmd->velocity_ne_mps[0])||!isfinite(cmd->velocity_ne_mps[1]))
        return fault(c,FLIGHT_BAD_COMMAND,scheduled);
    FlightMeasurements m={0};
    for(int k=0;k<3;k++){m.specific_force[k]=s->specific_force_mps2[k];m.angular_rate[k]=s->angular_rate_radps[k];}
    m.range_m=s->beam_range_m;
    for(int k=0;k<2;k++)m.normalized_flow[k]=s->normalized_flow_radps[k];
    m.range_new=fresh(&s->range,&c->range,c->config.epoch_us,FLIGHT_RANGE_OLD,
        FLIGHT_RANGE_DUPLICATE,FLIGHT_RANGE_OUT_OF_ORDER,&out->measurement_warnings);
    m.flow_new=fresh(&s->flow,&c->flow,c->config.epoch_us,FLIGHT_FLOW_OLD,
        FLIGHT_FLOW_DUPLICATE,FLIGHT_FLOW_OUT_OF_ORDER,&out->measurement_warnings);
    m.range_valid=s->range.present&&s->range.valid&&s->range.capture_us>=c->config.epoch_us;
    m.flow_valid=s->flow.present&&s->flow.valid&&s->flow.capture_us>=c->config.epoch_us;
    m.range_capture_s=m.range_valid?(double)(s->range.capture_us-c->config.epoch_us)/1e6:0;
    m.flow_capture_s=m.flow_valid?(double)(s->flow.capture_us-c->config.epoch_us)/1e6:0;
    flight_pack_measurements(&m,c->input);
    c->input[TIME]=(double)c->next_tick*0.005;c->input[HEIGHT]=cmd->height_m;
    c->input[NORTH]=cmd->velocity_ne_mps[0];c->input[EAST]=cmd->velocity_ne_mps[1];c->input[COMMAND_MODE]=cmd->mode;
    flightNav_step(&c->model,c->input,c->output);c->next_tick++;
    for(int k=0;k<27;k++)if(!isfinite(c->output[k]))return fault(c,FLIGHT_INVALID_MEASUREMENT,scheduled);
    flight_unpack_output(c->output,&out->controller);
    for(int i=0;i<4;i++){
        out->reference[i]=(float)c->output[i];
        out->controller.signed_motor_demand[i]=0; /* navigation has no motor outputs */
    }
    out->demand_valid=!out->controller.abort_requested;
    return FLIGHT_OK;
}
