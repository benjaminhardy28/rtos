// Minimal public <math.h> for the vendored fdlibm/newlib sources in
// third_party/newlib_libm/src/. This toolchain has no real libc, so
// there is no real math.h to pull the public function declarations from.
#pragma once

double sin(double x);
double cos(double x);
double atan(double x);
double atan2(double y, double x);
double asin(double x);
double sqrt(double x);
double pow(double x, double y);
double floor(double x);
double fabs(double x);
double scalbn(double x, int n);    // used internally by the vendored k_rem_pio2.c
double copysign(double x, double y); // used internally by the vendored s_scalbn.c

// Float variants, for the multirate flight controller's rate/gyro half
// (rate_kernel.c needs fminf/fmaxf every call, flight_gyro_reset needs
// sinf/cosf once, flight_rate.c/flight_gyro.c use fabsf).
float sinf(float x);
float cosf(float x);
float fminf(float x, float y);
float fmaxf(float x, float y);
float fabsf(float x);
float floorf(float x);             // used internally by the vendored kf_rem_pio2.c
float scalbnf(float x, int n);     // used internally by the vendored kf_rem_pio2.c
float copysignf(float x, float y); // used internally by the vendored sf_scalbn.c

// fpclassify support: sf_fmin.c/sf_fmax.c do their NaN checks through
// __fpclassifyf (vendored sf_fpclassify.c). Constant values match
// newlib's own libc/include/math.h.
#define FP_NAN       0
#define FP_INFINITE  1
#define FP_ZERO      2
#define FP_SUBNORMAL 3
#define FP_NORMAL    4
int __fpclassifyf(float x);

// Classification checks, not numerical algorithms, just IEEE-754 bit
// tests, so these use GCC's own compiler builtins rather than vendored
// source.
#define isfinite(x) __builtin_isfinite(x)
#define isnan(x)    __builtin_isnan(x)
#define isinf(x)    __builtin_isinf(x)
