// On hardware test for the vendored math library and the FPU aware
// context switch. No motors need to be connected for this test.
// Build with: make build BOARD=stm32f405 APP_SRC=app/bringup/math_lib_test.c
#include "../../include/os/task.h"
#include "../../include/os/tick.h"
#include "../../include/os/rtt.h"
#include "../usb_cdc_print.h"
#include "usb_cdc.h"
#include <math.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#define PI 3.14159265358979323846

static volatile double g_zero = 0.0;    // forces runtime (not constant-folded) div-by-zero/sqrt(-1)
static volatile double g_neg_one = -1.0;

static uint32_t g_pass, g_fail;

// Tiny diagnostic printer, not a general printf, just enough to show a
// double's value to 6 decimal digits over the existing USB CDC debug
// channel (see usb_cdc_print.h for the int only helpers this extends).
static void print_double(const char *label, double v)
{
    char buf[16];
    char fbuf[12];
    uint32_t len, flen, pad;
    int32_t ip;
    uint32_t fp;
    double av;

    usb_cdc_write((const uint8_t *)label, (uint32_t)strlen(label));

    if (v < 0.0) {
        usb_cdc_write((const uint8_t *)"-", 1u);
        av = -v;
    } else {
        av = v;
    }

    ip = (int32_t)av;
    fp = (uint32_t)((av - (double)ip) * 1000000.0 + 0.5);
    if (fp >= 1000000u) { // carry from rounding up at the 6th decimal digit
        fp -= 1000000u;
        ip += 1;
    }

    len = i32_to_str(ip, buf);
    usb_cdc_write((const uint8_t *)buf, len);
    usb_cdc_write((const uint8_t *)".", 1u);

    flen = u32_to_str(fp, fbuf);
    pad = 6u - flen;
    while (pad-- > 0u) {
        usb_cdc_write((const uint8_t *)"0", 1u);
    }
    usb_cdc_write((const uint8_t *)fbuf, flen);
    usb_cdc_write((const uint8_t *)" ", 1u);
}

static void check_near(const char *name, double actual, double expected, double tol)
{
    double d = actual - expected;

    if (d < 0.0) {
        d = -d;
    }
    if (d <= tol) {
        g_pass++;
        return;
    }

    g_fail++;
    usb_cdc_write((const uint8_t *)"FAIL ", 5u);
    usb_cdc_write((const uint8_t *)name, (uint32_t)strlen(name));
    print_double(" actual=", actual);
    print_double(" expected=", expected);
    usb_cdc_write((const uint8_t *)"\r\n", 2u);
}

static void check_true(const char *name, bool cond)
{
    if (cond) {
        g_pass++;
        return;
    }

    g_fail++;
    usb_cdc_write((const uint8_t *)"FAIL ", 5u);
    usb_cdc_write((const uint8_t *)name, (uint32_t)strlen(name));
    usb_cdc_write((const uint8_t *)"\r\n", 2u);
}

// Section 1: known-value spot checks, one per function we vendored
static void run_known_value_tests(void)
{
    check_near("fabs(-5.5)", fabs(-5.5), 5.5, 1e-12);
    check_near("fabs(5.5)", fabs(5.5), 5.5, 1e-12);
    check_near("fabs(0.0)", fabs(0.0), 0.0, 1e-12);

    check_near("floor(3.7)", floor(3.7), 3.0, 1e-12);
    check_near("floor(-3.7)", floor(-3.7), -4.0, 1e-12);
    check_near("floor(5.0)", floor(5.0), 5.0, 1e-12);

    check_near("sin(0)", sin(0.0), 0.0, 1e-12);
    check_near("sin(PI/2)", sin(PI / 2.0), 1.0, 1e-9);
    check_near("sin(PI)", sin(PI), 0.0, 1e-9);
    check_near("sin(3PI/2)", sin(3.0 * PI / 2.0), -1.0, 1e-9);

    check_near("cos(0)", cos(0.0), 1.0, 1e-12);
    check_near("cos(PI/2)", cos(PI / 2.0), 0.0, 1e-9);
    check_near("cos(PI)", cos(PI), -1.0, 1e-9);

    check_near("atan(0)", atan(0.0), 0.0, 1e-12);
    check_near("atan(1)", atan(1.0), PI / 4.0, 1e-9);
    check_near("atan(-1)", atan(-1.0), -PI / 4.0, 1e-9);

    check_near("atan2(1,1)", atan2(1.0, 1.0), PI / 4.0, 1e-9);
    check_near("atan2(1,0)", atan2(1.0, 0.0), PI / 2.0, 1e-9);
    check_near("atan2(0,-1)", atan2(0.0, -1.0), PI, 1e-9);

    check_near("asin(0)", asin(0.0), 0.0, 1e-12);
    check_near("asin(1)", asin(1.0), PI / 2.0, 1e-9);
    check_near("asin(0.5)", asin(0.5), PI / 6.0, 1e-9);

    check_near("sqrt(4)", sqrt(4.0), 2.0, 1e-12);
    check_near("sqrt(2)", sqrt(2.0), 1.4142135623730951, 1e-9);
    check_near("sqrt(0)", sqrt(0.0), 0.0, 1e-12);
    check_true("isnan(sqrt(-1))", isnan(sqrt(g_neg_one)));

    check_near("pow(2,10)", pow(2.0, 10.0), 1024.0, 1e-6);
    check_near("pow(10,2)", pow(10.0, 2.0), 100.0, 1e-9);
    check_near("pow(2,-1)", pow(2.0, -1.0), 0.5, 1e-9);
    check_near("pow(0,0)", pow(0.0, 0.0), 1.0, 1e-12);
    check_near("pow(2,3.5)", pow(2.0, 3.5), 11.313708498984760, 1e-6);

    check_near("scalbn(1,10)", scalbn(1.0, 10), 1024.0, 1e-9);
    check_near("scalbn(1,-1)", scalbn(1.0, -1), 0.5, 1e-9);

    check_near("copysign(3,-1)", copysign(3.0, -1.0), -3.0, 1e-12);
    check_near("copysign(-3,1)", copysign(-3.0, 1.0), 3.0, 1e-12);

    check_true("isfinite(1.0)", isfinite(1.0));
    check_true("!isfinite(1/0)", !isfinite(1.0 / g_zero));
    check_true("isinf(1/0)", isinf(1.0 / g_zero));
}

// Section 2: identity sweeps, dense coverage without needing a
// precomputed reference table for every point.
static void run_sweep_tests(void)
{
    int i;
    double x;

    for (i = 0; i < 200; i++) {
        x = -6.0 + (double)i * 0.06;
        check_near("sin^2+cos^2==1", sin(x) * sin(x) + cos(x) * cos(x), 1.0, 1e-9);
    }

    for (i = 1; i <= 200; i++) {
        double r;
        x = (double)i * 5.0; // 5 .. 1000
        r = sqrt(x);
        check_near("sqrt(x)^2==x", r * r, x, x * 1e-9 + 1e-9);
    }

    for (i = -50; i <= 50; i++) {
        if (i == 0) {
            continue;
        }
        x = (double)i / 10.0; // -5 .. 5
        check_near("pow(x,2)==x*x", pow(x, 2.0), x * x, 1e-6);
    }

    for (i = -78; i <= 78; i++) { // roughly -PI/2 .. PI/2
        x = (double)i * 0.02;
        check_near("asin(sin(x))==x", asin(sin(x)), x, 1e-6);
    }

    for (i = -500; i <= 500; i++) {
        double f;
        x = (double)i * 0.37;
        f = floor(x);
        check_true("floor(x)<=x", f <= x);
        check_true("x<floor(x)+1", x < f + 1.0);
    }
}

// Section 3: FPU context switch stress test. At -O0 a plain C loop
// around os_yield() proves nothing, so these naked functions directly
// probe d8-d15 (== s16-s31) in hardware, bypassing the compiler entirely.
__attribute__((naked)) static void fpu_bank_load(const double *src)
{
    __asm__ volatile(
        "vldmia r0, {d8-d15} \n"
        "bx lr                \n"
    );
}

__attribute__((naked)) static void fpu_bank_store(double *dst)
{
    __asm__ volatile(
        "vstmia r0, {d8-d15} \n"
        "bx lr                \n"
    );
}

static const double PATTERN_A[8] = { 10.5, 11.5, 12.5, 13.5, 14.5, 15.5, 16.5, 17.5 };
static const double PATTERN_B[8] = { -100.25, -101.25, -102.25, -103.25, -104.25, -105.25, -106.25, -107.25 };

static volatile uint32_t g_stress_a_iters, g_stress_a_fail;
static volatile uint32_t g_stress_b_iters, g_stress_b_fail;

// Two tasks at the same priority (os_yield only rotates within one
// priority level) each load their own pattern into d8-d15, yield, then
// check it reads back unchanged and not the other task's pattern.
static void fpu_stress_task_a(void *arg)
{
    double readback[8];
    double theta = 0.0;
    (void)arg;

    for (;;) {
        double s, c;
        int i, ok;

        fpu_bank_load(PATTERN_A);
        s = sin(theta);
        c = cos(theta);
        theta += 0.0137;

        os_yield();

        fpu_bank_store(readback);

        ok = 1;
        for (i = 0; i < 8; i++) {
            if (readback[i] != PATTERN_A[i]) {
                ok = 0;
            }
        }
        if (!ok || fabs(s * s + c * c - 1.0) > 1e-9) {
            g_stress_a_fail++;
        }
        g_stress_a_iters++;
    }
}

static void fpu_stress_task_b(void *arg)
{
    double readback[8];
    double x = 1.0;
    (void)arg;

    for (;;) {
        double x_used, r;
        int i, ok;

        x_used = x;
        fpu_bank_load(PATTERN_B);
        r = sqrt(x_used);
        x += 0.0251;
        if (x > 1.0e6) {
            x = 1.0;
        }

        os_yield();

        fpu_bank_store(readback);

        ok = 1;
        for (i = 0; i < 8; i++) {
            if (readback[i] != PATTERN_B[i]) {
                ok = 0;
            }
        }
        if (!ok || fabs(r * r - x_used) > (x_used * 1e-6 + 1e-6)) {
            g_stress_b_fail++;
        }
        g_stress_b_iters++;
    }
}

static void usb_cdc_poll_task(void *arg)
{
    (void)arg;
    usb_cdc_init();

    for (;;) {
        usb_cdc_task();
        os_delay_ticks(1);
    }
}

static void math_test_task(void *arg)
{
    (void)arg;

    os_delay_ticks(os_ticks_from_ms(500)); // let the USB CDC port enumerate before printing

    usb_cdc_write((const uint8_t *)"\r\n=== math_lib_test: known-value checks ===\r\n", 45u);
    run_known_value_tests();

    usb_cdc_write((const uint8_t *)"=== math_lib_test: identity sweeps ===\r\n", 40u);
    run_sweep_tests();

    usb_cdc_write((const uint8_t *)"=== one-shot totals ===\r\n", 25u);
    usb_cdc_print_field_u32("pass:", g_pass);
    usb_cdc_print_field_u32("fail:", g_fail);
    usb_cdc_write((const uint8_t *)"\r\n", 2u);

    usb_cdc_write((const uint8_t *)"=== FPU context-switch stress test running continuously, watch fail counts stay at 0 ===\r\n", 90u);

    for (;;) {
        os_delay_ticks(os_ticks_from_ms(2000));
        usb_cdc_print_field_u32("stressA_iters:", g_stress_a_iters);
        usb_cdc_print_field_u32("stressA_fail:", g_stress_a_fail);
        usb_cdc_print_field_u32("stressB_iters:", g_stress_b_iters);
        usb_cdc_print_field_u32("stressB_fail:", g_stress_b_fail);
        usb_cdc_write((const uint8_t *)"\r\n", 2u);
    }
}

void os_app_main(void)
{
    // All four at the same priority since os_yield() only rotates within
    // one priority level and the two stress tasks never block on their own.
    // Putting them higher would starve usb_cdc_poll_task/math_test_task.
    os_task_create(OS_TASK_MEDIUM, usb_cdc_poll_task, NULL, 256, "usb_cdc_poll");
    os_task_create(OS_TASK_MEDIUM, math_test_task, NULL, 512, "math_test");
    os_task_create(OS_TASK_MEDIUM, fpu_stress_task_a, NULL, 256, "fpu_stress_a");
    os_task_create(OS_TASK_MEDIUM, fpu_stress_task_b, NULL, 256, "fpu_stress_b");
}
