/* Pins the nav->rate reference handoff and rate->motor-service demand
 * semantics (README scheduler contract steps 4 and 6) BEFORE the two
 * mailboxes exist -- these are the rules the rtos-side mailbox and motor
 * service code must be written against, each verified here against the
 * actual library rather than read off the README:
 *
 *   - the fast-task owner must deliver EVERY nav result, in order, on
 *     exact 5ms grid timestamps: a skipped result, an off-grid
 *     timestamp, or a duplicate all latch the rate context;
 *   - nav errors and aborts must be pushed through flight_rate_reference
 *     too (not swallowed): they latch the context, which is what turns
 *     "nav died" into "motors stop";
 *   - a reference may arrive mid-slot, and at 2kHz survives being up to
 *     <500us late (the previous result expires at 5500us) -- this is the
 *     mailbox's entire delivery-latency budget;
 *   - RateDemand is only usable via flight_demand_current with the LAST
 *     step status in hand, so the demand mailbox must publish
 *     {demand, status} together, not the demand alone;
 *   - demand expiry is [capture_us, capture_us+2.5 periods), enforced
 *     to the microsecond, and a HELD slot keeps the ORIGINAL capture's
 *     expiry (holding does not extend anything).
 *
 * Single-threaded like upstream's test_scheduler.c; gyro samples are
 * fabricated fresh at each slot (filter not under test here). */
#include "flight_rate.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

#define EPOCH   2000000ull
#define PERIOD  500u    /* RATE_2KHZ */
#define NAV_US  5000u

static NavResult good_nav(void){
    NavResult n;memset(&n,0,sizeof(n));
    n.demand_valid=true;n.reference[0]=-.64746f;
    return n;
}
static RateGyro fresh(uint64_t t){RateGyro g={true,t,{0,0,0}};return g;}

/* reset + tick-0 reference + tick-0 step, leaving the context one slot in */
static void prime(RateContext *c,RateDemand *out){
    NavResult n=good_nav();
    RateGyro g=fresh(EPOCH);
    assert(flight_rate_reset(c,RATE_2KHZ,EPOCH));
    assert(flight_rate_reference(c,EPOCH,FLIGHT_OK,&n));
    assert(flight_rate_step(c,EPOCH,EPOCH,&g,out)==RATE_UPDATED);
}

/* step every slot from `from` to `to` inclusive, expecting UPDATED */
static void run_slots(RateContext *c,RateDemand *out,uint64_t from,uint64_t to){
    for(uint64_t t=from;t<=to;t+=PERIOD){
        RateGyro g=fresh(t);
        assert(flight_rate_step(c,t,t,&g,out)==RATE_UPDATED);
    }
}

int main(void){
    RateContext c;RateDemand out;NavResult n;

    /* -- delivery rules ------------------------------------------- */

    /* skipping a nav result is not survivable: t jumps by 10000 */
    prime(&c,&out);n=good_nav();
    assert(!flight_rate_reference(&c,EPOCH+2*NAV_US,FLIGHT_OK,&n));
    assert(flight_rate_step(&c,EPOCH+PERIOD,EPOCH+PERIOD,&(RateGyro){true,EPOCH+PERIOD,{0,0,0}},&out)==RATE_FAULT);
    puts("PASS skipped nav result latches");

    /* off-grid timestamp rejected */
    prime(&c,&out);n=good_nav();
    assert(!flight_rate_reference(&c,EPOCH+NAV_US-1,FLIGHT_OK,&n));
    puts("PASS off-grid reference timestamp latches");

    /* duplicate result (same t twice) rejected */
    prime(&c,&out);n=good_nav();
    run_slots(&c,&out,EPOCH+PERIOD,EPOCH+9*PERIOD);
    assert(flight_rate_reference(&c,EPOCH+NAV_US,FLIGHT_OK,&n));
    assert(!flight_rate_reference(&c,EPOCH+NAV_US,FLIGHT_OK,&n));
    puts("PASS duplicate reference latches");

    /* -- error/abort propagation ---------------------------------- */

    /* nav error must be pushed through and latches the rate side */
    prime(&c,&out);n=good_nav();
    run_slots(&c,&out,EPOCH+PERIOD,EPOCH+9*PERIOD);
    assert(!flight_rate_reference(&c,EPOCH+NAV_US,FLIGHT_INVALID_IMU,&n));
    assert(flight_rate_step(&c,EPOCH+10*PERIOD,EPOCH+10*PERIOD,&(RateGyro){true,EPOCH+10*PERIOD,{0,0,0}},&out)==RATE_FAULT);
    assert(!flight_demand_current(RATE_FAULT,&out,EPOCH+10*PERIOD));
    puts("PASS nav error propagates to motor stop");

    /* abort supersedes a valid demand likewise */
    prime(&c,&out);n=good_nav();n.controller.abort_requested=true;
    run_slots(&c,&out,EPOCH+PERIOD,EPOCH+9*PERIOD);
    assert(!flight_rate_reference(&c,EPOCH+NAV_US,FLIGHT_OK,&n));
    assert(flight_rate_step(&c,EPOCH+10*PERIOD,EPOCH+10*PERIOD,&(RateGyro){true,EPOCH+10*PERIOD,{0,0,0}},&out)==RATE_FAULT);
    puts("PASS abort propagates to motor stop");

    /* demand_valid=false (e.g. nav still in ABORT mode) also latches --
       the mailbox must not forward pre-validity results after tick 0 */
    prime(&c,&out);n=good_nav();n.demand_valid=false;
    run_slots(&c,&out,EPOCH+PERIOD,EPOCH+9*PERIOD);
    assert(!flight_rate_reference(&c,EPOCH+NAV_US,FLIGHT_OK,&n));
    puts("PASS invalid-demand result latches");

    /* -- the mailbox's latency budget ------------------------------ */

    /* no new reference: slots keep stepping until now-last_nav hits
       5500us, i.e. the old result's expiry -- the step AT 5500 faults */
    prime(&c,&out);
    run_slots(&c,&out,EPOCH+PERIOD,EPOCH+10*PERIOD); /* 5000: still fine */
    assert(flight_rate_step(&c,EPOCH+11*PERIOD,EPOCH+11*PERIOD,&(RateGyro){true,EPOCH+11*PERIOD,{0,0,0}},&out)==RATE_FAULT);
    puts("PASS stale reference expires at exactly 5500us");

    /* late delivery inside the budget: the t=+5000 result arrives AFTER
       the +5000 slot already stepped, before the +5500 slot -- legal */
    prime(&c,&out);n=good_nav();
    run_slots(&c,&out,EPOCH+PERIOD,EPOCH+10*PERIOD);
    assert(flight_rate_reference(&c,EPOCH+NAV_US,FLIGHT_OK,&n)); /* mid-slot arrival */
    run_slots(&c,&out,EPOCH+11*PERIOD,EPOCH+19*PERIOD);
    puts("PASS mid-slot (late) reference delivery accepted");

    /* -- demand expiry at the motor handoff ------------------------ */

    /* UPDATED demand: usable in [capture, capture+1250) exactly */
    prime(&c,&out);
    assert(out.capture_us==EPOCH && out.expires_us==EPOCH+2*PERIOD+PERIOD/2);
    assert(!flight_demand_current(RATE_UPDATED,&out,EPOCH-1));      /* before capture */
    assert(flight_demand_current(RATE_UPDATED,&out,EPOCH));
    assert(flight_demand_current(RATE_UPDATED,&out,EPOCH+1249));
    assert(!flight_demand_current(RATE_UPDATED,&out,EPOCH+1250));   /* expiry is exclusive */
    puts("PASS demand expiry window exact");

    /* HELD keeps the ORIGINAL capture's expiry: hold at +500 (NULL
       gyro), demand still expires 1250 after the +0 capture */
    prime(&c,&out);
    assert(flight_rate_step(&c,EPOCH+PERIOD,EPOCH+PERIOD,NULL,&out)==RATE_HELD);
    assert(out.capture_us==EPOCH && out.expires_us==EPOCH+1250);
    assert(flight_demand_current(RATE_HELD,&out,EPOCH+1249));
    assert(!flight_demand_current(RATE_HELD,&out,EPOCH+1250));
    puts("PASS held demand does not extend expiry");

    puts("PASS all handoff-contract scenarios");
    return 0;
}
