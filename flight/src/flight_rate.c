#include "flight_rate.h"
#include "kernel_bridge.h"
#include <math.h>
#include <string.h>
bool flight_demand_current(RateStatus status,const RateDemand *out,uint64_t handoff_us){
    return out && (status==RATE_UPDATED || status==RATE_HELD) &&
           handoff_us>=out->capture_us && handoff_us<out->expires_us;
}
bool flight_rate_reset(RateContext *c,RateProfile profile,uint64_t epoch){
    if(!c)return false;
    memset(c,0,sizeof(*c));
    if((profile!=RATE_2KHZ && profile!=RATE_4KHZ)||epoch>UINT64_MAX-10000)return false;
    c->period_us=1000000u/(unsigned)profile;
    c->epoch_us=epoch;
    return true;
}
bool flight_rate_reference(RateContext *c,uint64_t t,FlightError error,const NavResult *n){
    if(!c)return false;
    if(!c->period_us || c->fault || !n || error!=FLIGHT_OK || !n->demand_valid ||
       n->controller.abort_requested || t<c->epoch_us || (t-c->epoch_us)%5000 ||
       (!c->nav_valid && t!=c->epoch_us) || (c->nav_valid && (t<=c->last_nav || t-c->last_nav!=5000))){
        c->fault=true;return false;
    }
    for(int i=0;i<4;i++)if(!isfinite(n->reference[i])){c->fault=true;return false;}
    memcpy(c->ref,n->reference,sizeof(c->ref));c->last_nav=t;c->nav_valid=true;
    return true;
}
static RateStatus fail(RateContext *c){c->fault=true;return RATE_FAULT;}
RateStatus flight_rate_step(RateContext *c,uint64_t slot,uint64_t now,const RateGyro *g,RateDemand *out){
    if(out)memset(out,0,sizeof(*out));
    if(!out||!c)return RATE_INVALID;
    uint32_t p=c->period_us;
    if(!p||c->fault||!c->nav_valid||slot<c->epoch_us||now<slot||now>UINT64_MAX-3*p||
       now-slot>p/2||(slot-c->epoch_us)%p||slot<c->last_nav||now-c->last_nav>=5500||
       (!c->called&&slot!=c->epoch_us)||
       (c->called&&(slot<=c->last_slot||slot-c->last_slot>2*p||now<=c->last_delivery)))return fail(c);
    unsigned skipped=c->called?(unsigned)((slot-c->last_slot)/p-1):0;
    c->last_slot=slot;c->last_delivery=now;c->called=true;
    if(g && (g->capture_us>now || (c->started && g->capture_us<c->last_capture)))return fail(c);
    if(!g||!g->valid||(c->started && g->capture_us==c->last_capture)){
        if(!c->started||now>=c->last.expires_us)return fail(c);
        *out=c->last;out->skipped_slots=skipped;return RATE_HELD;
    }
    if(g->capture_us<c->epoch_us||now-g->capture_us>p ||
       (c->started && g->capture_us-c->last_capture>2*p+p/2))return fail(c);
    for(int i=0;i<3;i++)if(!isfinite(g->body_rad_s[i]) || fabsf(g->body_rad_s[i])>10.f)return fail(c);
    float dt=(float)(c->started?g->capture_us-c->last_capture:p)*1e-6f;
    float d[4],inext[2],fnext[2];
    run_rate_kernel(c->ref,g->body_rad_s,dt,c->integral,c->filter,d,inext,fnext);
    for(int i=0;i<2;i++)if(!isfinite(inext[i])||!isfinite(fnext[i]))return fail(c);
    double signed_d[4]={d[0],d[1],d[2],d[3]};
    if(flight_normalize_motors(signed_d,out->normalized_thrust)!=FLIGHT_OK)return fail(c);
    memcpy(c->integral,inext,sizeof(inext));memcpy(c->filter,fnext,sizeof(fnext));
    c->started=true;c->last_capture=g->capture_us;
    out->capture_us=g->capture_us;out->expires_us=g->capture_us+2*p+p/2;
    out->skipped_slots=skipped;c->last=*out;return RATE_UPDATED;
}


