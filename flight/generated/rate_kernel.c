/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 * File: rate_kernel.c
 *
 * MATLAB Coder version            : 26.2
 * C/C++ source code generated on  : 25-Nov-2026 19:06:52
 */

/* Include Files */
#include "rate_kernel.h"
#include <math.h>
#include <string.h>

/* Function Definitions */
/*
 * ref = [collective force; yaw torque before damping; pitch rate; roll rate].
 *  Continuous gains from flightLive. State is explicit so holds do not advance
 * it.
 *
 * Arguments    : const float ref[4]
 *                const float gyro[3]
 *                float dt
 *                const float integral[2]
 *                const float filter[2]
 *                float demand[4]
 *                float integralNext[2]
 *                float filterNext[2]
 * Return Type  : void
 */
void rate_kernel(const float ref[4], const float gyro[3], float dt,
                 const float integral[2], const float filter[2],
                 float demand[4], float integralNext[2], float filterNext[2])
{
  static const float b_a[16] = {0.25F,      0.25F,      0.25F,     0.25F,
                                50.0F,      -50.0F,     50.0F,     -50.0F,
                                -8.062791F, -8.062791F, 8.062791F, 8.062791F,
                                -8.062791F, 8.062791F,  8.062791F, -8.062791F};
  float a[4];
  float b_integralNext_tmp;
  float f;
  float integralNext_tmp;
  float torque_idx_0;
  float torque_idx_0_tmp;
  float torque_idx_1;
  float torque_idx_1_tmp;
  int i;
  integralNext_tmp = ref[2] - gyro[1];
  f = 70.0F * (3.4834786E-5F * integralNext_tmp - filter[0]);
  filterNext[0] = f;
  torque_idx_0_tmp = (0.00087086967F * integralNext_tmp + integral[0]) + f;
  torque_idx_0 = fminf(fmaxf(torque_idx_0_tmp, -0.02F), 0.02F);
  b_integralNext_tmp = 0.0017417393F * integralNext_tmp;
  integralNext[0] = b_integralNext_tmp;
  integralNext_tmp = ref[3] - gyro[0];
  f = 70.0F * (2.659109E-5F * integralNext_tmp - filter[1]);
  torque_idx_1_tmp = (0.00066477724F * integralNext_tmp + integral[1]) + f;
  torque_idx_1 = fminf(fmaxf(torque_idx_1_tmp, -0.02F), 0.02F);
  integralNext_tmp *= 0.0013295545F;
  integralNext[1] = integralNext_tmp;
  if (((torque_idx_0_tmp > torque_idx_0) && (b_integralNext_tmp > 0.0F)) ||
      ((torque_idx_0_tmp < torque_idx_0) && (b_integralNext_tmp < 0.0F))) {
    integralNext[0] = 0.0F;
  }
  if (((torque_idx_1_tmp > torque_idx_1) && (integralNext_tmp > 0.0F)) ||
      ((torque_idx_1_tmp < torque_idx_1) && (integralNext_tmp < 0.0F))) {
    integralNext[1] = 0.0F;
  }
  demand[0] = ref[0];
  demand[1] = ref[1] - 0.0012F * gyro[2];
  integralNext[0] = integral[0] + dt * integralNext[0];
  filterNext[0] = filter[0] + dt * filterNext[0];
  demand[2] = torque_idx_0;
  integralNext[1] = integral[1] + dt * integralNext[1];
  filterNext[1] = filter[1] + dt * f;
  demand[3] = torque_idx_1;
  memset(&a[0], 0, sizeof(float) << 2);
  integralNext_tmp = a[0];
  b_integralNext_tmp = a[1];
  torque_idx_1_tmp = a[2];
  torque_idx_1 = a[3];
  for (i = 0; i < 4; i++) {
    int a_tmp;
    a_tmp = i << 2;
    f = demand[i];
    integralNext_tmp += b_a[a_tmp] * f;
    b_integralNext_tmp += b_a[a_tmp + 1] * f;
    torque_idx_1_tmp += b_a[a_tmp + 2] * f;
    torque_idx_1 += b_a[a_tmp + 3] * f;
  }
  demand[0] = fminf(fmaxf(-1111.1111F * integralNext_tmp, 0.0F), 500.0F);
  demand[1] = -fminf(fmaxf(-1111.1111F * b_integralNext_tmp, 0.0F), 500.0F);
  demand[2] = fminf(fmaxf(-1111.1111F * torque_idx_1_tmp, 0.0F), 500.0F);
  demand[3] = -fminf(fmaxf(-1111.1111F * torque_idx_1, 0.0F), 500.0F);
}

/*
 * File trailer for rate_kernel.c
 *
 * [EOF]
 */
