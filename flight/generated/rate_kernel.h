/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 * File: rate_kernel.h
 *
 * MATLAB Coder version            : 26.2
 * C/C++ source code generated on  : 25-Nov-2026 19:06:52
 */

#ifndef RATE_KERNEL_H
#define RATE_KERNEL_H

/* Include Files */
#include "rtwtypes.h"
#include <stddef.h>
#include <stdlib.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Function Declarations */
extern void rate_kernel(const float ref[4], const float gyro[3], float dt,
                        const float integral[2], const float filter[2],
                        float demand[4], float integralNext[2],
                        float filterNext[2]);

#ifdef __cplusplus
}
#endif

#endif
/*
 * File trailer for rate_kernel.h
 *
 * [EOF]
 */
