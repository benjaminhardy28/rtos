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

// Classification checks, not numerical algorithms, just IEEE-754 bit
// tests, so these use GCC's own compiler builtins rather than vendored
// source.
#define isfinite(x) __builtin_isfinite(x)
#define isnan(x)    __builtin_isnan(x)
#define isinf(x)    __builtin_isinf(x)
