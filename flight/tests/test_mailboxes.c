/* Runs the REAL app/ mailbox modules (nav_result_state, rate_demand_state)
 * through the split-epoch handoff protocol against the real library --
 * single-threaded, simulated clock, kernel mutex stubbed (host_os_stub.c).
 *
 * The protocol under test is the one the production tasks will use (see
 * nav_result_state.h's EPOCH NOTE for why epochs split on real hardware):
 *   - nav publishes {result, error, scheduled_us} once per 5ms nav slot,
 *     ~1.4ms after the slot starts (its measured -O1 compute latency);
 *   - the rate task anchors its own epoch phase-offset 2.5ms into nav's
 *     grid, and at each of ITS 5ms boundaries consumes the mailbox:
 *     sequence must have advanced by exactly one (the phase window makes
 *     the mapping 1:1), then flight_rate_reference() with the RATE-grid
 *     timestamp; a stalled sequence means nav is late/dead -- no refresh,
 *     and the library's 5500us expiry latches if it persists;
 *   - every step's {demand, status} goes through the demand mailbox and
 *     the motor side gates on flight_demand_current() -- a latched fault
 *     must read as not-current at the motor end IMMEDIATELY, through the
 *     mailbox, with no other signal path.
 * Scenario: 50ms healthy run, nav dies (fault must land exactly at
 * last_ref+5500), nav revives, rate re-anchors, 25ms healthy again. */
#include "../../app/nav_result_state.h"
#include "../../app/rate_demand_state.h"
#include "flight_rate.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define NAV0      1000000ull /* nav epoch */
#define PHASE_US  2500u      /* rate epoch offset into nav's grid */
#define NAV_LAT   1400u      /* modeled nav publish latency after its slot */
#define PERIOD    500u
#define NAV_US    5000u

static NavResult synth_result(void){
    NavResult n;memset(&n,0,sizeof(n));
    n.demand_valid=true;n.reference[0]=-.64746f;
    return n;
}
static RateGyro fresh(uint64_t t){RateGyro g={true,t,{0,0,0}};return g;}

static uint64_t g_next_nav_slot=NAV0;
static void nav_produce_due(uint64_t now,int alive){
    while(alive && g_next_nav_slot+NAV_LAT<=now){
        NavResult n=synth_result();
        nav_result_publish(&n,FLIGHT_OK,g_next_nav_slot,g_next_nav_slot+NAV_LAT);
        g_next_nav_slot+=NAV_US;
    }
}

/* motor-service view: everything it knows arrives via the demand mailbox */
static void motor_expect(int want_current,uint64_t handoff){
    rate_demand_state_t m;rate_demand_read(&m);
    assert(flight_demand_current(m.status,&m.demand,handoff)==!!want_current);
}

static uint32_t g_last_seq;
static uint64_t g_last_ref_t;

/* anchor (or re-anchor) the rate context at epoch `r0` from the mailbox */
static void anchor(RateContext *c,RateDemand *out,uint64_t r0){
    nav_result_state_t m;
    nav_produce_due(r0,1);
    nav_result_read(&m);
    assert(m.sequence>g_last_seq); /* fresh result available at anchor */
    g_last_seq=m.sequence;
    assert(flight_rate_reset(c,RATE_2KHZ,r0));
    assert(flight_rate_reference(c,r0,m.error,&m.result));
    RateGyro g=fresh(r0);
    assert(flight_rate_step(c,r0,r0,&g,out)==RATE_UPDATED);
    rate_demand_publish(out,RATE_UPDATED,r0);
    g_last_ref_t=r0;
    motor_expect(1,r0);
}

/* run rate slots (r0, r0+span]; nav_alive controls the producer.
 * returns the slot time a FAULT landed on, or 0 if none. */
static uint64_t run(RateContext *c,RateDemand *out,uint64_t r0,uint64_t span,int nav_alive){
    for(uint64_t t=r0+PERIOD;t<=r0+span;t+=PERIOD){
        nav_produce_due(t,nav_alive);
        if((t-r0)%NAV_US==0){
            nav_result_state_t m;nav_result_read(&m);
            if(m.sequence!=g_last_seq){
                assert(m.sequence==g_last_seq+1);        /* 1:1, in order, none skipped */
                assert(t>m.published_us && t-m.published_us<NAV_US); /* latency budget */
                g_last_seq=m.sequence;
                assert(flight_rate_reference(c,t,m.error,&m.result));
                g_last_ref_t=t;
            } /* stalled: no refresh -- library expiry decides below */
        }
        RateGyro g=fresh(t);
        RateStatus want=(t-g_last_ref_t>=5500u)?RATE_FAULT:RATE_UPDATED;
        RateStatus s=flight_rate_step(c,t,t,&g,out);
        assert(s==want);
        rate_demand_publish(out,s,t);
        motor_expect(s==RATE_UPDATED,t); /* fault reads not-current at once */
        if(s==RATE_FAULT)return t;
    }
    return 0;
}

int main(void){
    RateContext c;RateDemand out;
    nav_result_state_init();rate_demand_state_init();

    /* never-published mailboxes read as sequence 0 / not current */
    nav_result_state_t nm;nav_result_read(&nm);assert(nm.sequence==0);
    motor_expect(0,NAV0);

    /* healthy: 50ms, every grid consumes exactly one new result */
    uint64_t r0=NAV0+PHASE_US;
    anchor(&c,&out,r0);
    assert(run(&c,&out,r0,50000,1)==0);
    puts("PASS 50ms healthy: 1:1 in-order consumption, latency inside budget");

    /* nav dies: next grid stalls, fault lands exactly at last_ref+5500,
       and the motor side sees not-current through the mailbox alone */
    uint64_t fault_t=run(&c,&out,r0+50000,20000,0);
    assert(fault_t==g_last_ref_t+5500u);
    puts("PASS nav death: expiry fault at exactly +5500us, motor stopped via mailbox");

    /* nav revives on its own grid: the slots it never published are
       gone for good (newest-wins mailbox, no backlog), so its next
       publish is the first slot whose publish time is still ahead */
    while(g_next_nav_slot+NAV_LAT<=fault_t)g_next_nav_slot+=NAV_US;
    uint64_t r1=g_next_nav_slot+PHASE_US;
    assert(r1>fault_t);
    anchor(&c,&out,r1);
    assert(run(&c,&out,r1,25000,1)==0);
    puts("PASS recovery: re-anchor on fresh result, 25ms healthy");

    puts("PASS all mailbox protocol scenarios");
    return 0;
}
