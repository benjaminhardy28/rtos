/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * File: flightLive.c
 *
 * Code generated for Simulink model 'flightLive'.
 *
 * Model version                  : 1.2
 * Simulink Coder version         : 26.2 (R2026b) 22-May-2026
 * C/C++ source code generated on : Sun Nov 15 21:22:37 2026
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: Intel->x86-64 (Windows64)
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#include "flightLive.h"
#include <math.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#define NumBitsPerChar                 8U

/* Invariant block signals (default storage) */
const ConstB_flightLive_T flightLive_ConstB = {
  0.0F,                                /* '<S2>/Data Type Conversion' */
  0.0F                                 /* '<S10>/Gain1' */
};

/* Constant parameters (default storage) */
const ConstP_flightLive_T flightLive_ConstP = {
  /* Pooled Parameter (Expression: Micro)
   * Referenced by:
   *   '<Root>/Commands and monitor'
   *   '<Root>/Decode'
   *   '<Root>/Linear KF'
   */
  {
    0.005,
    0.066,
    0.04385,

    { 2.6575449683333338e-5, 0.0, 0.0, 0.0, 3.4685480933333337e-5, 0.0, 0.0, 0.0,
      5.9442809783333343e-5 },
    0.0254,
    0.45,
    5000.0,
    0.005,

    { 0.0, 0.0, 0.0 },
    0.02,
    1.0,

    { 0.0, 0.0, 0.0 },

    { 0.0, 0.0, 0.0 },
    0.02,
    0.001,
    1.0,
    4.0,
    4.0,
    2.0,
    2.0,
    0.01,
    0.0,
    0.01,
    false,

    { 0.02, 6.0 },

    { 0.0, 0.0, 0.0 },

    { 1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0 },

    { 0.0, 0.0, 0.0 },

    { 1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0 },
    0.70710678118654757,
    0.08,
    0.1,
    1.0,
    0.5,

    { 0.0, 0.0, -0.05 },

    { 0.0, 0.0, 0.0 },

    { 0.0, 0.0, 0.0 },

    { 0.0, 0.0, 0.0 },
    0.05,
    100.0,
    2.0,
    0.8,
    0.15,

    { 0.12, 0.0 },
    14.0,
    710.0,
    1.0,
    1.0,
    1.0,
    0.7,
    0.6108652381980153,
    2.0,
    0.3,
    0.02,
    0.02,
    0.015,
    0.001,
    0.002,
    0.25,
    0.025,
    0.025,
    0.6,
    0.05,

    { 0.0, 0.0, 0.0 },

    { 0.0, 0.0 },

    { 0.0, 0.0, 0.0 },

    { 0.05, 1.5 },
    0.3
  },

  /* Computed Parameter: TorqueTotalThrustToThrustPerMot
   * Referenced by: '<S16>/TorqueTotalThrustToThrustPerMotor'
   */
  { 0.25F, 0.25F, 0.25F, 0.25F, 50.0F, -50.0F, 50.0F, -50.0F, -8.06279087F,
    -8.06279087F, 8.06279087F, 8.06279087F, -8.06279087F, 8.06279087F,
    8.06279087F, -8.06279087F }
};

extern float rt_powf_snf(float u0, float u1);
extern float rt_atan2f_snf(float u0, float u1);
static double rtGetInf(void);
static float rtGetInfF(void);
static double rtGetMinusInf(void);
static float rtGetMinusInfF(void);
static double rtGetNaN(void);
static float rtGetNaNF(void);

/*===========*
 * Constants *
 *===========*/
#define RT_PI                          3.14159265358979323846
#define RT_PIF                         3.1415927F
#define RT_LN_10                       2.30258509299404568402
#define RT_LN_10F                      2.3025851F
#define RT_LOG10E                      0.43429448190325182765
#define RT_LOG10EF                     0.43429449F
#define RT_E                           2.7182818284590452354
#define RT_EF                          2.7182817F

/*
 * UNUSED_PARAMETER(x)
 *   Used to specify that a function parameter (argument) is required but not
 *   accessed by the function body.
 */
#ifndef UNUSED_PARAMETER
#if defined(__LCC__)
#define UNUSED_PARAMETER(x)                                      /* do nothing */
#else

/*
 * This is the semi-ANSI standard way of indicating that an
 * unused function parameter is required.
 */
#define UNUSED_PARAMETER(x)            (void) (x)
#endif
#endif

#define NOT_USING_NONFINITE_LITERALS   1

extern double rtInf;
extern double rtMinusInf;
extern double rtNaN;
extern float rtInfF;
extern float rtMinusInfF;
extern float rtNaNF;
static void rt_InitInfAndNaN(size_t realSize);
static bool rtIsInf(double value);
static bool rtIsInfF(float value);
static bool rtIsNaN(double value);
static bool rtIsNaNF(float value);
typedef struct {
  struct {
    uint32_t wordH;
    uint32_t wordL;
  } words;
} BigEndianIEEEDouble;

typedef struct {
  struct {
    uint32_t wordL;
    uint32_t wordH;
  } words;
} LittleEndianIEEEDouble;

typedef struct {
  union {
    float wordLreal;
    uint32_t wordLuint;
  } wordL;
} IEEESingle;

double rtInf;
double rtMinusInf;
double rtNaN;
float rtInfF;
float rtMinusInfF;
float rtNaNF;

/*
 * Initialize rtInf needed by the generated code.
 * Inf is initialized as non-signaling. Assumes IEEE.
 */
static double rtGetInf(void)
{
  size_t bitsPerReal = sizeof(double) * (NumBitsPerChar);
  double inf = 0.0;
  if (bitsPerReal == 32U) {
    inf = rtGetInfF();
  } else {
    union {
      LittleEndianIEEEDouble bitVal;
      double fltVal;
    } tmpVal;

    tmpVal.bitVal.words.wordH = 0x7FF00000U;
    tmpVal.bitVal.words.wordL = 0x00000000U;
    inf = tmpVal.fltVal;
  }

  return inf;
}

/*
 * Initialize rtInfF needed by the generated code.
 * Inf is initialized as non-signaling. Assumes IEEE.
 */
static float rtGetInfF(void)
{
  IEEESingle infF;
  infF.wordL.wordLuint = 0x7F800000U;
  return infF.wordL.wordLreal;
}

/*
 * Initialize rtMinusInf needed by the generated code.
 * Inf is initialized as non-signaling. Assumes IEEE.
 */
static double rtGetMinusInf(void)
{
  size_t bitsPerReal = sizeof(double) * (NumBitsPerChar);
  double minf = 0.0;
  if (bitsPerReal == 32U) {
    minf = rtGetMinusInfF();
  } else {
    union {
      LittleEndianIEEEDouble bitVal;
      double fltVal;
    } tmpVal;

    tmpVal.bitVal.words.wordH = 0xFFF00000U;
    tmpVal.bitVal.words.wordL = 0x00000000U;
    minf = tmpVal.fltVal;
  }

  return minf;
}

/*
 * Initialize rtMinusInfF needed by the generated code.
 * Inf is initialized as non-signaling. Assumes IEEE.
 */
static float rtGetMinusInfF(void)
{
  IEEESingle minfF;
  minfF.wordL.wordLuint = 0xFF800000U;
  return minfF.wordL.wordLreal;
}

/*
 * Initialize rtNaN needed by the generated code.
 * NaN is initialized as non-signaling. Assumes IEEE.
 */
static double rtGetNaN(void)
{
  size_t bitsPerReal = sizeof(double) * (NumBitsPerChar);
  double nan = 0.0;
  if (bitsPerReal == 32U) {
    nan = rtGetNaNF();
  } else {
    union {
      LittleEndianIEEEDouble bitVal;
      double fltVal;
    } tmpVal;

    tmpVal.bitVal.words.wordH = 0xFFF80000U;
    tmpVal.bitVal.words.wordL = 0x00000000U;
    nan = tmpVal.fltVal;
  }

  return nan;
}

/*
 * Initialize rtNaNF needed by the generated code.
 * NaN is initialized as non-signaling. Assumes IEEE.
 */
static float rtGetNaNF(void)
{
  IEEESingle nanF = { { 0.0F } };

  nanF.wordL.wordLuint = 0xFFC00000U;
  return nanF.wordL.wordLreal;
}

/*
 * Initialize the rtInf, rtMinusInf, and rtNaN needed by the
 * generated code. NaN is initialized as non-signaling. Assumes IEEE.
 */
static void rt_InitInfAndNaN(size_t realSize)
{
  (void) (realSize);
  rtNaN = rtGetNaN();
  rtNaNF = rtGetNaNF();
  rtInf = rtGetInf();
  rtInfF = rtGetInfF();
  rtMinusInf = rtGetMinusInf();
  rtMinusInfF = rtGetMinusInfF();
}

/* Test if value is infinite */
static bool rtIsInf(double value)
{
  return (bool)((value==rtInf || value==rtMinusInf) ? 1U : 0U);
}

/* Test if single-precision value is infinite */
static bool rtIsInfF(float value)
{
  return (bool)(((value)==rtInfF || (value)==rtMinusInfF) ? 1U : 0U);
}

/* Test if value is not a number */
static bool rtIsNaN(double value)
{
  bool result = (bool) 0;
  size_t bitsPerReal = sizeof(double) * (NumBitsPerChar);
  if (bitsPerReal == 32U) {
    result = rtIsNaNF((float)value);
  } else {
    union {
      LittleEndianIEEEDouble bitVal;
      double fltVal;
    } tmpVal;

    tmpVal.fltVal = value;
    result = (bool)((tmpVal.bitVal.words.wordH & 0x7FF00000) == 0x7FF00000 &&
                    ( (tmpVal.bitVal.words.wordH & 0x000FFFFF) != 0 ||
                     (tmpVal.bitVal.words.wordL != 0) ));
  }

  return result;
}

/* Test if single-precision value is not a number */
static bool rtIsNaNF(float value)
{
  IEEESingle tmp;
  tmp.wordL.wordLreal = value;
  return (bool)( (tmp.wordL.wordLuint & 0x7F800000) == 0x7F800000 &&
                (tmp.wordL.wordLuint & 0x007FFFFF) != 0 );
}

float rt_powf_snf(float u0, float u1)
{
  float tmp;
  float tmp_0;
  float y;
  if (rtIsNaNF(u0) || rtIsNaNF(u1)) {
    y = (rtNaNF);
  } else {
    tmp = (float)fabs(u0);
    tmp_0 = (float)fabs(u1);
    if (rtIsInfF(u1)) {
      if (tmp == 1.0F) {
        y = 1.0F;
      } else if (tmp > 1.0F) {
        if (u1 > 0.0F) {
          y = (rtInfF);
        } else {
          y = 0.0F;
        }
      } else if (u1 > 0.0F) {
        y = 0.0F;
      } else {
        y = (rtInfF);
      }
    } else if (tmp_0 == 0.0F) {
      y = 1.0F;
    } else if (tmp_0 == 1.0F) {
      if (u1 > 0.0F) {
        y = u0;
      } else {
        y = 1.0F / u0;
      }
    } else if (u1 == 2.0F) {
      y = u0 * u0;
    } else if ((u1 == 0.5F) && (u0 >= 0.0F)) {
      y = (float)sqrt(u0);
    } else if ((u0 < 0.0F) && (u1 > (float)floor(u1))) {
      y = (rtNaNF);
    } else {
      y = (float)pow(u0, u1);
    }
  }

  return y;
}

float rt_atan2f_snf(float u0, float u1)
{
  float y;
  int32_t tmp;
  int32_t tmp_0;
  if (rtIsNaNF(u0) || rtIsNaNF(u1)) {
    y = (rtNaNF);
  } else if (rtIsInfF(u0) && rtIsInfF(u1)) {
    if (u0 > 0.0F) {
      tmp = 1;
    } else {
      tmp = -1;
    }

    if (u1 > 0.0F) {
      tmp_0 = 1;
    } else {
      tmp_0 = -1;
    }

    y = (float)atan2((float)tmp, (float)tmp_0);
  } else if (u1 == 0.0F) {
    if (u0 > 0.0F) {
      y = RT_PIF / 2.0F;
    } else if (u0 < 0.0F) {
      y = -(RT_PIF / 2.0F);
    } else {
      y = 0.0F;
    }
  } else {
    y = (float)atan2(u0, u1);
  }

  return y;
}

/* Model step function */
void flightLive_step(RT_MODEL_flightLive_T *const flightLive_M, double
                     flightLive_U_input[20], double flightLive_Y_output[27])
{
  DW_flightLive_T *flightLive_DW = flightLive_M->dwork;
  double Av[16];
  double Av_0[16];
  double Pv_tmp[16];
  double d[16];
  double d_0[16];
  double R[9];
  double T[9];
  double a_tmp[9];
  double b_A[9];
  double A_tmp_0[8];
  double K[8];
  double b_B[8];
  double rtb_health[6];
  double A[4];
  double A_1[4];
  double P_tmp[4];
  double Rv[4];
  double Rv_0[4];
  double a[3];
  double beamCos[3];
  double A_0[2];
  double B[2];
  double R_tmp;
  double cp;
  double cr;
  double cy;
  double rtb_imu_tmp;
  double rtb_imu_tmp_0;
  double rtb_imu_tmp_1;
  double rtb_imu_tmp_idx_0;
  double rtb_imu_tmp_idx_1;
  double rtb_imu_tmp_idx_2;
  double sp;
  double sr;
  double sy;
  float x[12];
  float rtb_VectorConcatenate[9];
  float rtb_VectorConcatenate_0[9];
  float rtb_imu[6];
  float tmp[4];
  float DiscreteTransferFcn_tmp;
  float DiscreteTransferFcn_tmp_idx_0;
  float rtb_DeadZone_p_0;
  float rtb_DeadZone_p_idx_0;
  float rtb_DiscreteTransferFcn_idx_0;
  float rtb_DiscreteTransferFcn_idx_1;
  float rtb_FilterCoefficient_idx_0;
  float rtb_IntegralGain_0;
  float rtb_IntegralGain_idx_1;
  float rtb_MathFunction_idx_0;
  float rtb_MathFunction_idx_1;
  float rtb_MathFunction_idx_2;
  float rtb_SaturationThrust;
  float rtb_Saturation_f;
  float rtb_Saturation_idx_0;
  float rtb_TmpSignalConversionAtSFun_0;
  float rtb_TmpSignalConversionAtSFun_1;
  float rtb_TmpSignalConversionAtSFun_2;
  float tmp_0;
  float tmp_1;
  float tmp_2;
  float tmp_3;
  int32_t Pv_tmp_tmp;
  int32_t r1;
  int32_t r2;
  int32_t r3;
  int32_t rtemp;
  int8_t A_tmp[8];
  int8_t tmp_4;
  int8_t tmp_5;
  bool b_x[12];
  bool b[6];
  bool newF;
  bool newR;
  static const double e[3] = { 0.0, 0.0, 9.81 };

  static const int8_t f[8] = { 0, 0, 0, 0, 1, 0, 0, 1 };

  static const int8_t g_b[3] = { 0, 0, 1 };

  static const int8_t h[8] = { 1, 0, 0, 0, 0, 1, 0, 0 };

  static const int8_t h_b[8] = { 1, 0, 0, 1, 0, 0, 0, 0 };

  /* MATLAB Function: '<Root>/Decode' incorporates:
   *  Inport: '<Root>/input'
   */
  rtb_imu_tmp_idx_0 = 0.0;
  rtb_imu_tmp_idx_1 = 0.0;
  rtb_imu_tmp_idx_2 = 0.0;
  rtb_imu_tmp = 0.0;
  rtb_imu_tmp_0 = 0.0;
  rtb_imu_tmp_1 = 0.0;
  for (r1 = 0; r1 < 3; r1++) {
    cy = flightLive_U_input[r1 + 3];
    sy = flightLive_ConstP.pooled1.imuToBody[3 * r1];
    rtb_imu_tmp_idx_0 += sy * cy;
    cp = flightLive_ConstP.pooled1.imuToBody[3 * r1 + 1];
    rtb_imu_tmp_idx_1 += cp * cy;
    sp = flightLive_ConstP.pooled1.imuToBody[3 * r1 + 2];
    rtb_imu_tmp_idx_2 += sp * cy;
    cy = flightLive_U_input[r1];
    rtb_imu_tmp += sy * cy;
    rtb_imu_tmp_0 += cp * cy;
    rtb_imu_tmp_1 += sp * cy;
  }

  /* SignalConversion generated from: '<S13>/Trigonometric Function' incorporates:
   *  Memory: '<S2>/Memory'
   */
  rtb_TmpSignalConversionAtSFun_1 = flightLive_DW->Memory_PreviousInput[1];
  rtb_TmpSignalConversionAtSFun_2 = flightLive_DW->Memory_PreviousInput[0];

  /* SignalConversion generated from: '<S14>/Vector Concatenate' incorporates:
   *  Constant: '<S13>/Constant'
   */
  rtb_VectorConcatenate[0] = 0.0F;

  /* SignalConversion generated from: '<S14>/Vector Concatenate' incorporates:
   *  Constant: '<S13>/Constant'
   */
  rtb_VectorConcatenate[1] = 0.0F;

  /* MATLAB Function: '<Root>/Decode' */
  rtb_imu[0] = (float)rtb_imu_tmp;
  rtb_imu[3] = (float)rtb_imu_tmp_idx_0;

  /* Trigonometry: '<S13>/Trigonometric Function' incorporates:
   *  Memory: '<S2>/Memory'
   *  SignalConversion generated from: '<S13>/Trigonometric Function'
   */
  flightLive_DW->Memory_PreviousInput[0] = (float)sin
    (flightLive_DW->Memory_PreviousInput[2]);
  rtb_MathFunction_idx_0 = (float)cos(flightLive_DW->Memory_PreviousInput[2]);

  /* MATLAB Function: '<Root>/Decode' */
  rtb_imu[1] = (float)rtb_imu_tmp_0;
  rtb_imu[4] = (float)rtb_imu_tmp_idx_1;

  /* Trigonometry: '<S13>/Trigonometric Function' incorporates:
   *  Memory: '<S2>/Memory'
   *  SignalConversion generated from: '<S13>/Trigonometric Function'
   */
  flightLive_DW->Memory_PreviousInput[1] = (float)sin
    (flightLive_DW->Memory_PreviousInput[1]);
  rtb_MathFunction_idx_1 = (float)cos(rtb_TmpSignalConversionAtSFun_1);

  /* MATLAB Function: '<Root>/Decode' */
  rtb_imu[2] = (float)rtb_imu_tmp_1;
  rtb_imu[5] = (float)rtb_imu_tmp_idx_2;

  /* SignalConversion generated from: '<S14>/Vector Concatenate' */
  rtb_VectorConcatenate[2] = rtb_MathFunction_idx_1;

  /* SignalConversion generated from: '<S14>/Vector Concatenate' */
  rtb_VectorConcatenate[3] = flightLive_DW->Memory_PreviousInput[0];

  /* Product: '<S13>/Product1' */
  rtb_VectorConcatenate[4] = rtb_MathFunction_idx_0 * rtb_MathFunction_idx_1;

  /* Product: '<S13>/Product3' */
  rtb_VectorConcatenate[5] = flightLive_DW->Memory_PreviousInput[0] *
    flightLive_DW->Memory_PreviousInput[1];

  /* SignalConversion generated from: '<S14>/Vector Concatenate' */
  rtb_VectorConcatenate[6] = rtb_MathFunction_idx_0;

  /* Product: '<S13>/Product2' incorporates:
   *  Gain: '<S13>/Gain'
   */
  rtb_VectorConcatenate[7] = rtb_MathFunction_idx_1 *
    -flightLive_DW->Memory_PreviousInput[0];

  /* Product: '<S13>/Product4' */
  rtb_VectorConcatenate[8] = rtb_MathFunction_idx_0 *
    flightLive_DW->Memory_PreviousInput[1];

  /* Product: '<S13>/Divide' incorporates:
   *  Reshape: '<S14>/Reshape (9) to [3x3] column-major'
   */
  for (r1 = 0; r1 < 9; r1++) {
    rtb_VectorConcatenate_0[r1] = rtb_VectorConcatenate[r1] /
      rtb_MathFunction_idx_1;
  }

  /* End of Product: '<S13>/Divide' */

  /* Product: '<S2>/Product' incorporates:
   *  Reshape: '<Root>/IMU vector'
   */
  rtb_MathFunction_idx_0 = 0.0F;
  rtb_MathFunction_idx_1 = 0.0F;
  rtb_MathFunction_idx_2 = 0.0F;
  for (r1 = 0; r1 < 3; r1++) {
    rtb_SaturationThrust = rtb_imu[r1 + 3];
    rtb_MathFunction_idx_0 += rtb_VectorConcatenate_0[3 * r1] *
      rtb_SaturationThrust;
    rtb_MathFunction_idx_1 += rtb_VectorConcatenate_0[3 * r1 + 1] *
      rtb_SaturationThrust;
    rtb_MathFunction_idx_2 += rtb_VectorConcatenate_0[3 * r1 + 2] *
      rtb_SaturationThrust;
  }

  /* End of Product: '<S2>/Product' */

  /* If: '<S2>/If1' */
  if (flightLive_ConstB.DataTypeConversion > 0.0F) {
    /* Outputs for IfAction SubSystem: '<S2>/If Action Subsystem1' incorporates:
     *  ActionPort: '<S10>/Action Port'
     */
    /* Sum: '<S10>/Sum' incorporates:
     *  Gain: '<S10>/Gain'
     *  Gain: '<S2>/gyro_sensitivity'
     *  Sum: '<S2>/Sum'
     */
    rtb_TmpSignalConversionAtSFun_2 = 0.8F * (rtb_TmpSignalConversionAtSFun_2 +
      0.005F * rtb_MathFunction_idx_0) + flightLive_ConstB.Gain1;

    /* End of Outputs for SubSystem: '<S2>/If Action Subsystem1' */
  } else {
    /* Outputs for IfAction SubSystem: '<S2>/If Action Subsystem3' incorporates:
     *  ActionPort: '<S12>/Action Port'
     */
    /* SignalConversion generated from: '<S12>/yawin' incorporates:
     *  Gain: '<S2>/gyro_sensitivity'
     *  Sum: '<S2>/Sum'
     */
    rtb_TmpSignalConversionAtSFun_2 += 0.005F * rtb_MathFunction_idx_0;

    /* End of Outputs for SubSystem: '<S2>/If Action Subsystem3' */
  }

  /* End of If: '<S2>/If1' */

  /* Sqrt: '<S2>/Sqrt' incorporates:
   *  MATLAB Function: '<Root>/Decode'
   *  Math: '<S2>/Math Function'
   *  Sum: '<S2>/Sum of Elements'
   */
  rtb_SaturationThrust = (float)sqrt((rt_powf_snf((float)rtb_imu_tmp, 2.0F) +
    rt_powf_snf((float)rtb_imu_tmp_0, 2.0F)) + rt_powf_snf((float)rtb_imu_tmp_1,
    2.0F));

  /* If: '<S2>/If' incorporates:
   *  Constant: '<S7>/Constant'
   *  Constant: '<S8>/Constant'
   *  Logic: '<S2>/Logical Operator'
   *  RelationalOperator: '<S7>/Compare'
   *  RelationalOperator: '<S8>/Compare'
   */
  if ((rtb_SaturationThrust > 9.79038F) && (rtb_SaturationThrust < 9.82962F)) {
    /* Outputs for IfAction SubSystem: '<S2>/If Action Subsystem' incorporates:
     *  ActionPort: '<S9>/Action Port'
     */
    /* Sum: '<S9>/Sum' incorporates:
     *  Gain: '<S2>/gyro_sensitivity'
     *  Gain: '<S9>/Gain'
     *  Gain: '<S9>/Gain1'
     *  MATLAB Function: '<Root>/Decode'
     *  Memory: '<S2>/Memory'
     *  Merge: '<S2>/Merge'
     *  Product: '<S9>/Divide'
     *  SignalConversion generated from: '<S13>/Trigonometric Function'
     *  Sum: '<S2>/Sum'
     *  Trigonometry: '<S9>/Trigonometric Function'
     */
    flightLive_DW->Merge[1] = 0.999F * (flightLive_DW->Memory_PreviousInput[2] +
      0.005F * rtb_MathFunction_idx_2) + 0.001F * (float)atan((float)
      rtb_imu_tmp_0 / (float)rtb_imu_tmp_1);

    /* Gain: '<S9>/Gain2' incorporates:
     *  MATLAB Function: '<Root>/Decode'
     */
    rtb_IntegralGain_idx_1 = 0.1019368F * (float)rtb_imu_tmp;

    /* Trigonometry: '<S9>/Trigonometric Function1' */
    if (rtb_IntegralGain_idx_1 > 1.0F) {
      rtb_IntegralGain_idx_1 = 1.0F;
    } else if (rtb_IntegralGain_idx_1 < -1.0F) {
      rtb_IntegralGain_idx_1 = -1.0F;
    }

    /* Sum: '<S9>/Sum1' incorporates:
     *  Gain: '<S2>/gyro_sensitivity'
     *  Gain: '<S9>/Gain3'
     *  Gain: '<S9>/Gain4'
     *  Merge: '<S2>/Merge'
     *  Sum: '<S2>/Sum'
     *  Trigonometry: '<S9>/Trigonometric Function1'
     */
    flightLive_DW->Merge[0] = 0.999F * (rtb_TmpSignalConversionAtSFun_1 + 0.005F
      * rtb_MathFunction_idx_1) + 0.001F * (float)asin(rtb_IntegralGain_idx_1);

    /* End of Outputs for SubSystem: '<S2>/If Action Subsystem' */
  } else {
    /* Outputs for IfAction SubSystem: '<S2>/If Action Subsystem2' incorporates:
     *  ActionPort: '<S11>/Action Port'
     */
    /* Merge: '<S2>/Merge' incorporates:
     *  Gain: '<S2>/gyro_sensitivity'
     *  Memory: '<S2>/Memory'
     *  SignalConversion generated from: '<S11>/prin'
     *  SignalConversion generated from: '<S13>/Trigonometric Function'
     *  Sum: '<S2>/Sum'
     */
    flightLive_DW->Merge[0] = rtb_TmpSignalConversionAtSFun_1 + 0.005F *
      rtb_MathFunction_idx_1;
    flightLive_DW->Merge[1] = flightLive_DW->Memory_PreviousInput[2] + 0.005F *
      rtb_MathFunction_idx_2;

    /* End of Outputs for SubSystem: '<S2>/If Action Subsystem2' */
  }

  /* End of If: '<S2>/If' */

  /* MATLAB Function: '<Root>/Linear KF' incorporates:
   *  Inport: '<Root>/input'
   *  MATLAB Function: '<Root>/Decode'
   *  SignalConversion generated from: '<S6>/ SFunction '
   */
  if (!flightLive_DW->z_not_empty) {
    flightLive_DW->z[0] = -0.05;
    flightLive_DW->z[1] = 0.0;
    flightLive_DW->z_not_empty = true;
    flightLive_DW->v[2] = 0.0;
    flightLive_DW->v[3] = 0.0;
    flightLive_DW->v[0] = 0.0;
    flightLive_DW->xy[0] = 0.0;
    flightLive_DW->v[1] = 0.0;
    flightLive_DW->xy[1] = 0.0;
  }

  cy = cos(rtb_TmpSignalConversionAtSFun_2);
  sy = sin(rtb_TmpSignalConversionAtSFun_2);
  cp = cos(flightLive_DW->Merge[0]);
  sp = sin(flightLive_DW->Merge[0]);
  cr = cos(flightLive_DW->Merge[1]);
  sr = sin(flightLive_DW->Merge[1]);
  R[0] = cp * cy;
  R[3] = cp * sy;
  R[6] = -sp;
  R_tmp = sr * sp;
  R[1] = R_tmp * cy - cr * sy;
  R[4] = R_tmp * sy + cr * cy;
  R[7] = sr * cp;
  R_tmp = cr * sp;
  R[2] = R_tmp * cy + sr * sy;
  R[5] = R_tmp * sy - sr * cy;
  R[8] = cr * cp;
  sy = 0.0 * rtb_imu_tmp_idx_2;
  cp = rtb_imu_tmp_idx_1 * 0.0;
  sp = cp - sy;
  cy = rtb_imu_tmp_idx_0 * 0.0;
  sy -= cy;
  cp = cy - cp;
  for (r1 = 0; r1 < 3; r1++) {
    a_tmp[3 * r1] = R[r1];
    a_tmp[3 * r1 + 1] = R[r1 + 3];
    a_tmp[3 * r1 + 2] = R[r1 + 6];
  }

  cy = rtb_imu_tmp - (rtb_imu_tmp_idx_1 * cp - sy * rtb_imu_tmp_idx_2);
  rtb_imu_tmp_0 -= sp * rtb_imu_tmp_idx_2 - rtb_imu_tmp_idx_0 * cp;
  rtb_imu_tmp_1 -= rtb_imu_tmp_idx_0 * sy - sp * rtb_imu_tmp_idx_1;
  for (r1 = 0; r1 < 3; r1++) {
    a[r1] = ((a_tmp[r1] * cy + a_tmp[r1 + 3] * rtb_imu_tmp_0) + a_tmp[r1 + 6] *
             rtb_imu_tmp_1) + e[r1];
  }

  B[0] = 1.25E-5;
  B[1] = 0.005;
  A_0[0] = (flightLive_DW->z[0] + flightLive_DW->z[1] * 0.005) + 1.25E-5 * a[2];
  A_0[1] = (flightLive_DW->z[0] * 0.0 + flightLive_DW->z[1]) + 0.005 * a[2];
  for (r1 = 0; r1 < 2; r1++) {
    flightLive_DW->z[r1] = A_0[r1];
    r2 = r1 << 1;
    rtb_imu_tmp_1 = flightLive_DW->P[r2];
    rtb_imu_tmp_0 = B[r1];
    Rv[r2] = 1.25E-5 * rtb_imu_tmp_0;
    cy = flightLive_DW->P[r2 + 1];
    A[r2] = rtb_imu_tmp_1 + 0.005 * cy;
    A[r2 + 1] = 0.0 * rtb_imu_tmp_1 + cy;
    Rv[r2 + 1] = 0.005 * rtb_imu_tmp_0;
  }

  for (r1 = 0; r1 < 2; r1++) {
    rtb_imu_tmp_1 = A[r1];
    cy = A[r1 + 2];
    flightLive_DW->P[r1] = (rtb_imu_tmp_1 + cy * 0.005) + Rv[r1] * 0.09;
    flightLive_DW->P[r1 + 2] = (rtb_imu_tmp_1 * 0.0 + cy) + Rv[r1 + 2] * 0.09;
  }

  Av[0] = 1.0;
  Av[8] = -0.005;
  Av[1] = 0.0;
  Av[9] = -0.0;
  Av[4] = 0.0;
  Av[12] = -0.0;
  Av[5] = 1.0;
  Av[13] = -0.005;
  rtb_imu_tmp_1 = 0.0;
  rtb_imu_tmp_0 = 0.0;
  rtb_imu_tmp = 0.0;
  cr = 0.0;
  for (r1 = 0; r1 < 4; r1++) {
    rtemp = r1 << 1;
    r2 = r1 << 2;
    Av[r2 + 2] = f[rtemp];
    Av[r2 + 3] = f[rtemp + 1];
    cy = flightLive_DW->v[r1];
    rtb_imu_tmp_1 += Av[r2] * cy;
    rtb_imu_tmp_0 += Av[r2 + 1] * cy;
    rtb_imu_tmp += Av[r2 + 2] * cy;
    cr += Av[r2 + 3] * cy;
  }

  flightLive_DW->v[0] = rtb_imu_tmp_1 + 0.005 * a[0];
  flightLive_DW->v[1] = rtb_imu_tmp_0 + 0.005 * a[1];
  flightLive_DW->v[2] = rtb_imu_tmp;
  flightLive_DW->v[3] = cr;
  A[0] = 2.25E-6;
  A[2] = 2.0000000000000003E-6;
  A[1] = 2.25E-6;
  A[3] = 2.0000000000000003E-6;
  memset(&d[0], 0, sizeof(double) << 4U);
  for (r2 = 0; r2 < 4; r2++) {
    r3 = r2 << 2;
    d[r2 + r3] = A[r2];
    rtb_imu_tmp_1 = 0.0;
    rtb_imu_tmp_0 = 0.0;
    rtb_imu_tmp = 0.0;
    cr = 0.0;
    for (r1 = 0; r1 < 4; r1++) {
      cy = flightLive_DW->Pv[r1 + r3];
      rtemp = r1 << 2;
      rtb_imu_tmp_1 += Av[rtemp] * cy;
      rtb_imu_tmp_0 += Av[rtemp + 1] * cy;
      rtb_imu_tmp += Av[rtemp + 2] * cy;
      cr += Av[rtemp + 3] * cy;
    }

    Av_0[r3 + 3] = cr;
    Av_0[r3 + 2] = rtb_imu_tmp;
    Av_0[r3 + 1] = rtb_imu_tmp_0;
    Av_0[r3] = rtb_imu_tmp_1;
  }

  for (r1 = 0; r1 < 4; r1++) {
    rtb_imu_tmp_1 = Av_0[r1];
    rtb_imu_tmp_0 = Av_0[r1 + 4];
    rtb_imu_tmp = Av_0[r1 + 8];
    cr = Av_0[r1 + 12];
    for (r2 = 0; r2 < 4; r2++) {
      r3 = r1 + (r2 << 2);
      flightLive_DW->Pv[r3] = (((rtb_imu_tmp_1 * Av[r2] + rtb_imu_tmp_0 * Av[r2
        + 4]) + rtb_imu_tmp * Av[r2 + 8]) + cr * Av[r2 + 12]) + d[r3];
    }
  }

  rtb_imu_tmp_0 = 0.0;
  for (r1 = 0; r1 < 3; r1++) {
    rtb_imu_tmp = 0.0;
    cr = 0.0;
    rtb_imu_tmp_1 = 0.0;
    for (r2 = 0; r2 < 3; r2++) {
      cy = flightLive_ConstP.pooled1.sensorToBody[r2 + 3 * r1];
      rtb_imu_tmp += a_tmp[3 * r2] * cy;
      cr += a_tmp[3 * r2 + 1] * cy;
      rtb_imu_tmp_1 += a_tmp[3 * r2 + 2] * cy;
    }

    r2 = 3 * r1 + 2;
    T[r2] = rtb_imu_tmp_1;
    T[3 * r1 + 1] = cr;
    T[3 * r1] = rtb_imu_tmp;
    rtb_imu_tmp_0 += T[r2] * (double)g_b[r1];
  }

  rtb_imu_tmp_1 = flightLive_U_input[15] - flightLive_U_input[13];
  newR = ((flightLive_U_input[9] > 0.0) && ((flightLive_U_input[11] > 0.0) &&
           ((flightLive_U_input[13] > flightLive_DW->lastRange) &&
            ((rtb_imu_tmp_1 <= 0.1) && ((flightLive_U_input[6] > 0.02) &&
              ((flightLive_U_input[6] < 6.0) && (rtb_imu_tmp_0 >
    0.7071067811865476)))))));
  if (newR) {
    flightLive_DW->beam = flightLive_U_input[6];
    flightLive_DW->rangeStamp = flightLive_U_input[13];
    flightLive_DW->lastRange = flightLive_U_input[13];
    B[0] = flightLive_DW->P[0] / (flightLive_DW->P[0] + 0.000225);
    B[1] = flightLive_DW->P[1] / (flightLive_DW->P[0] + 0.000225);
    cy = 0.0;
    for (r1 = 0; r1 < 3; r1++) {
      cy += a_tmp[3 * r1 + 2] * 0.0;
    }

    rtb_imu_tmp_1 = ((-flightLive_DW->beam * rtb_imu_tmp_0 - cy) +
                     flightLive_DW->z[1] * rtb_imu_tmp_1) - flightLive_DW->z[0];
    flightLive_DW->z[0] += B[0] * rtb_imu_tmp_1;
    flightLive_DW->z[1] += B[1] * rtb_imu_tmp_1;
    A[1] = 0.0;
    A[2] = 0.0;
    A[0] = 1.0;
    A[3] = 1.0;
    P_tmp[0] = B[0];
    P_tmp[1] = B[1];
    P_tmp[2] = B[0] * 0.0;
    P_tmp[3] = B[1] * 0.0;
    rtb_imu_tmp_0 = 1.0 - B[0];
    rtb_imu_tmp = 0.0 - B[1];
    cr = 0.0 - P_tmp[2];
    sr = 1.0 - P_tmp[3];
    for (r1 = 0; r1 < 2; r1++) {
      r2 = r1 << 1;
      cy = flightLive_DW->P[r2];
      A_1[r2] = A[r1] - P_tmp[r1];
      Rv_0[r2] = 0.0;
      rtb_imu_tmp_1 = flightLive_DW->P[r2 + 1];
      Rv[r2] = rtb_imu_tmp_0 * cy + cr * rtb_imu_tmp_1;
      Rv[r2 + 1] = rtb_imu_tmp * cy + sr * rtb_imu_tmp_1;
      A_1[r2 + 1] = A[r1 + 2] - P_tmp[r1 + 2];
      Rv_0[r2 + 1] = 0.0;
    }

    rtb_imu_tmp_0 = Rv[0];
    rtb_imu_tmp = Rv[1];
    cr = Rv[2];
    sr = Rv[3];
    for (r1 = 0; r1 < 2; r1++) {
      r2 = r1 << 1;
      cy = A_1[r2];
      R_tmp = Rv_0[r2 + 1] + rtb_imu_tmp * cy;
      rtb_imu_tmp_1 = A_1[r2 + 1];
      Rv_0[r2] = (Rv_0[r2] + rtb_imu_tmp_0 * cy) + cr * rtb_imu_tmp_1;
      Rv_0[r2 + 1] = R_tmp + sr * rtb_imu_tmp_1;
    }

    rtb_imu_tmp_1 = B[0] * 0.000225;
    flightLive_DW->P[0] = Rv_0[0] + rtb_imu_tmp_1 * B[0];
    cy = B[1] * 0.000225;
    flightLive_DW->P[1] = Rv_0[1] + cy * B[0];
    flightLive_DW->P[2] = Rv_0[2] + rtb_imu_tmp_1 * B[1];
    flightLive_DW->P[3] = Rv_0[3] + cy * B[1];
  }

  rtb_imu_tmp_1 = flightLive_U_input[15] - flightLive_DW->rangeStamp;
  newF = ((flightLive_U_input[10] > 0.0) && ((flightLive_U_input[12] > 0.0) &&
           ((flightLive_U_input[14] > flightLive_DW->lastFlow) &&
            ((flightLive_U_input[15] - flightLive_U_input[14] <= 0.1) &&
             ((rtb_imu_tmp_1 <= 0.1) && (flightLive_DW->beam > 0.08))))));
  if (newF) {
    flightLive_DW->lastFlow = flightLive_U_input[14];
    flightLive_DW->flowStamp = flightLive_U_input[14];
    for (r1 = 0; r1 < 3; r1++) {
      beamCos[r1] = (flightLive_ConstP.pooled1.sensorToBody[3 * r1] *
                     rtb_imu_tmp_idx_0 + flightLive_ConstP.pooled1.sensorToBody
                     [3 * r1 + 1] * rtb_imu_tmp_idx_1) +
        flightLive_ConstP.pooled1.sensorToBody[3 * r1 + 2] * rtb_imu_tmp_idx_2;
    }

    B[0] = flightLive_U_input[7] - beamCos[1];
    B[1] = flightLive_U_input[8] - (-beamCos[0]);
    for (r1 = 0; r1 < 3; r1++) {
      a_tmp[3 * r1] = flightLive_ConstP.pooled1.sensorToBody[r1];
      T[3 * r1] = 0.0;
      r2 = 3 * r1 + 1;
      a_tmp[r2] = flightLive_ConstP.pooled1.sensorToBody[r1 + 3];
      T[r2] = 0.0;
      r2 = 3 * r1 + 2;
      a_tmp[r2] = flightLive_ConstP.pooled1.sensorToBody[r1 + 6];
      T[r2] = 0.0;
    }

    a[0] = sp;
    a[1] = sy;
    a[2] = cp;
    rtb_imu_tmp = 0.0;
    cr = 0.0;
    for (r1 = 0; r1 < 3; r1++) {
      sy = T[3 * r1];
      r3 = 3 * r1 + 1;
      cp = T[r3];
      rtemp = 3 * r1 + 2;
      sp = T[rtemp];
      for (r2 = 0; r2 < 3; r2++) {
        cy = R[r2 + 3 * r1];
        sy += a_tmp[3 * r2] * cy;
        cp += a_tmp[3 * r2 + 1] * cy;
        sp += a_tmp[3 * r2 + 2] * cy;
      }

      T[rtemp] = sp;
      T[r3] = cp;
      T[3 * r1] = sy;
      b_A[3 * r1] = sy;
      b_A[r3] = cp;
      b_A[rtemp] = g_b[r1];
      cy = a[r1];
      rtb_imu_tmp += a_tmp[3 * r1] * cy;
      cr += a_tmp[r3] * cy;
    }

    beamCos[0] = B[0] * flightLive_DW->beam - rtb_imu_tmp;
    beamCos[1] = B[1] * flightLive_DW->beam - cr;
    beamCos[2] = flightLive_DW->z[1];
    r1 = 0;
    r2 = 1;
    r3 = 2;
    cy = fabs(b_A[0]);
    sy = fabs(b_A[1]);
    if (sy > cy) {
      cy = sy;
      r1 = 1;
      r2 = 0;
    }

    if (fabs(b_A[2]) > cy) {
      r1 = 2;
      r2 = 1;
      r3 = 0;
    }

    b_A[r2] /= b_A[r1];
    b_A[r3] /= b_A[r1];
    b_A[r2 + 3] -= b_A[r2] * b_A[r1 + 3];
    b_A[r3 + 3] -= b_A[r3] * b_A[r1 + 3];
    b_A[r2 + 6] -= b_A[r2] * b_A[r1 + 6];
    b_A[r3 + 6] -= b_A[r3] * b_A[r1 + 6];
    if (fabs(b_A[r3 + 3]) > fabs(b_A[r2 + 3])) {
      rtemp = r2;
      r2 = r3;
      r3 = rtemp;
    }

    b_A[r3 + 3] /= b_A[r2 + 3];
    b_A[r3 + 6] -= b_A[r3 + 3] * b_A[r2 + 6];
    a[1] = beamCos[r2] - beamCos[r1] * b_A[r2];
    a[2] = (beamCos[r3] - beamCos[r1] * b_A[r3]) - a[1] * b_A[r3 + 3];
    a[2] /= b_A[r3 + 6];
    a[0] = beamCos[r1] - a[2] * b_A[r1 + 6];
    a[1] -= a[2] * b_A[r2 + 6];
    a[1] /= b_A[r2 + 3];
    a[0] -= a[1] * b_A[r1 + 3];
    a[0] /= b_A[r1];
    Rv[0] = 0.0004;
    Rv[1] = 0.0;
    Rv[2] = 0.0;
    Rv[3] = 0.0004;
    for (r1 = 0; r1 < 8; r1++) {
      K[r1] = h[r1];
    }

    for (r1 = 0; r1 < 2; r1++) {
      cy = 0.0;
      sy = 0.0;
      cp = 0.0;
      sp = 0.0;
      for (r2 = 0; r2 < 4; r2++) {
        Pv_tmp_tmp = (int32_t)K[r2 + (r1 << 2)];
        r3 = r2 << 2;
        cy += flightLive_DW->Pv[r3] * (double)Pv_tmp_tmp;
        sy += flightLive_DW->Pv[r3 + 1] * (double)Pv_tmp_tmp;
        cp += flightLive_DW->Pv[r3 + 2] * (double)Pv_tmp_tmp;
        sp += flightLive_DW->Pv[r3 + 3] * (double)Pv_tmp_tmp;
      }

      r3 = r1 << 2;
      b_B[r3 + 3] = sp;
      b_B[r3 + 2] = cp;
      b_B[r3 + 1] = sy;
      b_B[r3] = cy;
    }

    for (r1 = 0; r1 < 8; r1++) {
      A_tmp[r1] = h_b[r1];
    }

    for (r1 = 0; r1 < 4; r1++) {
      sy = 0.0;
      cp = 0.0;
      for (r2 = 0; r2 < 4; r2++) {
        cy = flightLive_DW->Pv[r2 + (r1 << 2)];
        r3 = r2 << 1;
        sy += (double)A_tmp[r3] * cy;
        cp += (double)A_tmp[r3 + 1] * cy;
      }

      r3 = r1 << 1;
      A_tmp_0[r3 + 1] = cp;
      A_tmp_0[r3] = sy;
    }

    for (r1 = 0; r1 < 2; r1++) {
      sy = A_tmp_0[r1];
      cp = A_tmp_0[r1 + 2];
      cy = A_tmp_0[r1 + 4];
      sp = A_tmp_0[r1 + 6];
      for (r2 = 0; r2 < 2; r2++) {
        r3 = r2 << 2;
        rtemp = r1 + (r2 << 1);
        A[rtemp] = (((sy * K[r3] + cp * K[r3 + 1]) + cy * K[r3 + 2]) + sp * K[r3
                    + 3]) + Rv[rtemp];
      }
    }

    if (fabs(A[1]) > fabs(A[0])) {
      r1 = 1;
      r2 = 0;
    } else {
      r1 = 0;
      r2 = 1;
    }

    cy = A[r2] / A[r1];
    sy = A[r1 + 2];
    cp = A[r2 + 2] - cy * sy;
    r3 = r1 << 2;
    K[r3] = b_B[0] / A[r1];
    r2 <<= 2;
    K[r2] = (b_B[4] - K[r3] * sy) / cp;
    K[r3] -= K[r2] * cy;
    K[r3 + 1] = b_B[1] / A[r1];
    K[r2 + 1] = (b_B[5] - K[r3 + 1] * sy) / cp;
    K[r3 + 1] -= K[r2 + 1] * cy;
    K[r3 + 2] = b_B[2] / A[r1];
    K[r2 + 2] = (b_B[6] - K[r3 + 2] * sy) / cp;
    K[r3 + 2] -= K[r2 + 2] * cy;
    K[r3 + 3] = b_B[3] / A[r1];
    K[r2 + 3] = (b_B[7] - K[r3 + 3] * sy) / cp;
    K[r3 + 3] -= K[r2 + 3] * cy;
    cy = flightLive_DW->v[0];
    sy = flightLive_DW->v[1];
    cp = flightLive_DW->v[2];
    sp = flightLive_DW->v[3];
    for (r1 = 0; r1 < 2; r1++) {
      A_0[r1] = a[r1] - ((((double)A_tmp[r1] * cy + (double)A_tmp[r1 + 2] * sy)
                          + (double)A_tmp[r1 + 4] * cp) + (double)A_tmp[r1 + 6] *
                         sp);
    }

    cy = A_0[0];
    sy = A_0[1];
    for (r1 = 0; r1 < 4; r1++) {
      flightLive_DW->v[r1] += K[r1] * cy + K[r1 + 4] * sy;
    }

    memset(&Av[0], 0, sizeof(double) << 4U);
    Av[0] = 1.0;
    Av[5] = 1.0;
    Av[10] = 1.0;
    Av[15] = 1.0;
    memset(&d[0], 0, sizeof(double) << 4U);
    for (rtemp = 0; rtemp < 4; rtemp++) {
      r3 = rtemp << 2;
      d[rtemp + r3] = 1.0;
      cy = 0.0;
      sy = 0.0;
      cp = 0.0;
      sp = 0.0;
      for (r1 = 0; r1 < 2; r1++) {
        r2 = A_tmp[r1 + (rtemp << 1)];
        Pv_tmp_tmp = r1 << 2;
        cy += K[Pv_tmp_tmp] * (double)r2;
        sy += K[Pv_tmp_tmp + 1] * (double)r2;
        cp += K[Pv_tmp_tmp + 2] * (double)r2;
        sp += K[Pv_tmp_tmp + 3] * (double)r2;
      }

      Pv_tmp[r3 + 3] = sp;
      Pv_tmp[r3 + 2] = cp;
      Pv_tmp[r3 + 1] = sy;
      Pv_tmp[r3] = cy;
    }

    for (r1 = 0; r1 < 16; r1++) {
      d_0[r1] = d[r1] - Pv_tmp[r1];
    }

    for (r1 = 0; r1 < 4; r1++) {
      sy = 0.0;
      cp = 0.0;
      sp = 0.0;
      rtb_imu_tmp_0 = 0.0;
      for (r2 = 0; r2 < 4; r2++) {
        Pv_tmp_tmp = r2 + (r1 << 2);
        cy = flightLive_DW->Pv[Pv_tmp_tmp];
        r3 = r2 << 2;
        sy += d_0[r3] * cy;
        cp += d_0[r3 + 1] * cy;
        sp += d_0[r3 + 2] * cy;
        rtb_imu_tmp_0 += d_0[r3 + 3] * cy;
        rtemp = r1 + r3;
        Av_0[Pv_tmp_tmp] = Av[rtemp] - Pv_tmp[rtemp];
      }

      r3 = r1 << 2;
      d[r3 + 3] = rtb_imu_tmp_0;
      d[r3 + 2] = sp;
      d[r3 + 1] = cp;
      d[r3] = sy;
    }

    for (r1 = 0; r1 < 2; r1++) {
      sy = 0.0;
      cp = 0.0;
      sp = 0.0;
      rtb_imu_tmp_0 = 0.0;
      for (r2 = 0; r2 < 2; r2++) {
        cy = Rv[r2 + (r1 << 1)];
        r3 = r2 << 2;
        sy += K[r3] * cy;
        cp += K[r3 + 1] * cy;
        sp += K[r3 + 2] * cy;
        rtb_imu_tmp_0 += K[r3 + 3] * cy;
      }

      r3 = r1 << 2;
      b_B[r3 + 3] = rtb_imu_tmp_0;
      b_B[r3 + 2] = sp;
      b_B[r3 + 1] = cp;
      b_B[r3] = sy;
    }

    for (r1 = 0; r1 < 4; r1++) {
      sy = 0.0;
      cp = 0.0;
      sp = 0.0;
      rtb_imu_tmp_0 = 0.0;
      for (r2 = 0; r2 < 4; r2++) {
        Pv_tmp_tmp = r2 + (r1 << 2);
        cy = Av_0[Pv_tmp_tmp];
        r3 = r2 << 2;
        sy += d[r3] * cy;
        cp += d[r3 + 1] * cy;
        sp += d[r3 + 2] * cy;
        rtb_imu_tmp_0 += d[r3 + 3] * cy;
        Av[Pv_tmp_tmp] = 0.0;
      }

      r3 = r1 << 2;
      d_0[r3 + 3] = rtb_imu_tmp_0;
      d_0[r3 + 2] = sp;
      d_0[r3 + 1] = cp;
      d_0[r3] = sy;
      sy = Av[r3];
      cp = Av[r3 + 1];
      sp = Av[r3 + 2];
      rtb_imu_tmp_0 = Av[r3 + 3];
      for (r2 = 0; r2 < 2; r2++) {
        Pv_tmp_tmp = r2 << 2;
        cy = K[r1 + Pv_tmp_tmp];
        sy += b_B[Pv_tmp_tmp] * cy;
        cp += b_B[Pv_tmp_tmp + 1] * cy;
        sp += b_B[Pv_tmp_tmp + 2] * cy;
        rtb_imu_tmp_0 += b_B[Pv_tmp_tmp + 3] * cy;
      }

      Av[r3 + 3] = rtb_imu_tmp_0;
      Av[r3 + 2] = sp;
      Av[r3 + 1] = cp;
      Av[r3] = sy;
    }

    for (r1 = 0; r1 < 16; r1++) {
      flightLive_DW->Pv[r1] = d_0[r1] + Av[r1];
    }
  }

  flightLive_DW->xy[0] += 0.005 * flightLive_DW->v[0];
  a[0] = flightLive_DW->v[0];
  flightLive_DW->xy[1] += 0.005 * flightLive_DW->v[1];
  a[1] = flightLive_DW->v[1];
  a[2] = flightLive_DW->z[1];
  rtb_imu_tmp_0 = 0.0;
  sy = 0.0;
  for (r1 = 0; r1 < 3; r1++) {
    cy = a[r1];
    rtb_imu_tmp_0 += R[3 * r1] * cy;
    sy += R[3 * r1 + 1] * cy;
  }

  rtb_health[0] = rtb_imu_tmp_1;
  rtb_health[1] = flightLive_U_input[15] - flightLive_DW->flowStamp;
  rtb_health[2] = newR;
  rtb_health[3] = newF;

  /* MATLAB Function: '<Root>/Commands and monitor' incorporates:
   *  Inport: '<Root>/input'
   */
  if (flightLive_U_input[16] >= 0.05) {
    cy = flightLive_U_input[16];
  } else {
    cy = 0.05;
  }

  if (!(cy <= 1.5)) {
    cy = 1.5;
  }

  /* MATLAB Function: '<Root>/Linear KF' */
  rtb_health[4] = flightLive_DW->v[2];

  /* MATLAB Function: '<Root>/Commands and monitor' */
  B[0] = 0.0;

  /* MATLAB Function: '<Root>/Linear KF' */
  rtb_health[5] = flightLive_DW->v[3];

  /* MATLAB Function: '<Root>/Commands and monitor' incorporates:
   *  Inport: '<Root>/input'
   *  MATLAB Function: '<Root>/Decode'
   *  MATLAB Function: '<Root>/Linear KF'
   *  SignalConversion generated from: '<S6>/ SFunction '
   */
  B[1] = 0.0;
  if (flightLive_U_input[19] == 1.0) {
    B[0] = flightLive_U_input[17];
    B[1] = flightLive_U_input[18];
  }

  if (B[0] >= -0.3) {
    cp = B[0];
  } else {
    cp = -0.3;
  }

  if (cp <= 0.3) {
    B[0] = cp;
  } else {
    B[0] = 0.3;
  }

  if (B[1] >= -0.3) {
    cp = B[1];
  } else {
    cp = -0.3;
  }

  if (cp <= 0.3) {
    B[1] = cp;
  } else {
    B[1] = 0.3;
  }

  r2 = 2;
  newR = ((rtb_health[1] < 0.1) || (flightLive_U_input[15] < 1.0));
  if (!newR) {
    r2 = 3;
  }

  if (fabs(flightLive_DW->Merge[1]) > 0.6108652381980153) {
    newF = true;
  } else if (fabs(flightLive_DW->Merge[0]) > 0.6108652381980153) {
    newF = true;
  } else if (-(double)(float)flightLive_DW->z[0] > 2.0) {
    newF = true;
  } else if ((flightLive_U_input[15] > 1.0) && (rtb_imu_tmp_1 > 0.7)) {
    newF = true;
  } else if ((flightLive_U_input[15] > 2.0) && (rtb_health[1] > 0.7)) {
    newF = true;
  } else {
    for (r1 = 0; r1 < 6; r1++) {
      rtb_imu_tmp_1 = rtb_health[r1];
      b[r1] = (!rtIsInf(rtb_imu_tmp_1) && !rtIsNaN(rtb_imu_tmp_1));
    }

    newF = false;
    r1 = 0;
    while (r1 < 6) {
      if (!b[r1]) {
        newF = true;
        break;
      } else {
        r1++;
      }
    }

    if (newF) {
      newF = true;
    } else {
      x[0] = (float)flightLive_DW->xy[0];
      x[1] = (float)flightLive_DW->xy[1];
      x[2] = (float)flightLive_DW->z[0];
      x[3] = flightLive_DW->Merge[1];
      x[4] = flightLive_DW->Merge[0];
      x[5] = rtb_TmpSignalConversionAtSFun_2;
      x[6] = (float)rtb_imu_tmp_0;
      x[7] = (float)sy;
      x[8] = (float)flightLive_DW->z[1];
      x[9] = (float)rtb_imu_tmp_idx_0;
      x[10] = (float)rtb_imu_tmp_idx_1;
      x[11] = (float)rtb_imu_tmp_idx_2;
      for (r1 = 0; r1 < 12; r1++) {
        rtb_SaturationThrust = x[r1];
        b_x[r1] = (rtIsInfF(rtb_SaturationThrust) || rtIsNaNF
                   (rtb_SaturationThrust));
      }

      newF = false;
      r1 = 0;
      while (r1 < 12) {
        if (b_x[r1]) {
          newF = true;
          break;
        } else {
          r1++;
        }
      }

      newF = (newF || ((flightLive_U_input[15] > 0.2) && ((float)
                flightLive_DW->z[0] > 0.02)));
    }
  }

  if (newF) {
    r2 = 4;
  }

  /* Sum: '<S19>/Sum3' incorporates:
   *  MATLAB Function: '<Root>/Commands and monitor'
   *  MATLAB Function: '<Root>/Linear KF'
   */
  rtb_TmpSignalConversionAtSFun_1 = (float)-cy - (float)flightLive_DW->z[0];

  /* Trigonometry: '<S237>/Atan2' incorporates:
   *  MATLAB Function: '<Root>/Commands and monitor'
   *  MATLAB Function: '<Root>/Linear KF'
   *  SignalConversion generated from: '<S6>/ SFunction '
   *  Sum: '<S18>/Sum1'
   *  Trigonometry: '<S237>/Cos'
   *  Trigonometry: '<S237>/Sin'
   */
  rtb_Saturation_f = rt_atan2f_snf((float)sin(0.0F -
    rtb_TmpSignalConversionAtSFun_2), (float)cos(0.0F -
    rtb_TmpSignalConversionAtSFun_2));

  /* Saturate: '<S18>/Saturation' */
  if (rtb_Saturation_f > 0.5235988F) {
    rtb_Saturation_f = 0.5235988F;
  } else if (rtb_Saturation_f < -0.5235988F) {
    rtb_Saturation_f = -0.5235988F;
  }

  /* End of Saturate: '<S18>/Saturation' */

  /* Trigonometry: '<S17>/Trigonometric Function' incorporates:
   *  MATLAB Function: '<Root>/Linear KF'
   *  SignalConversion generated from: '<S6>/ SFunction '
   */
  rtb_SaturationThrust = (float)sin(rtb_TmpSignalConversionAtSFun_2);
  rtb_MathFunction_idx_2 = (float)cos(rtb_TmpSignalConversionAtSFun_2);

  /* Sum: '<S17>/Sum17' incorporates:
   *  MATLAB Function: '<Root>/Commands and monitor'
   *  MATLAB Function: '<Root>/Linear KF'
   */
  rtb_MathFunction_idx_0 = (float)((float)flightLive_DW->xy[0] + B[0] / 0.7) -
    (float)flightLive_DW->xy[0];
  rtb_MathFunction_idx_1 = (float)((float)flightLive_DW->xy[1] + B[1] / 0.7) -
    (float)flightLive_DW->xy[1];

  /* Sum: '<S17>/Sum18' incorporates:
   *  Gain: '<S170>/Proportional Gain'
   *  Gain: '<S17>/Gain'
   *  MATLAB Function: '<Root>/Linear KF'
   *  Product: '<S17>/Product'
   *  SignalConversion generated from: '<S17>/Vector Concatenate1'
   *  SignalConversion generated from: '<S17>/Vector Concatenate'
   * */
  rtb_TmpSignalConversionAtSFun_0 = 0.7F * (rtb_MathFunction_idx_2 *
    rtb_MathFunction_idx_0 + rtb_SaturationThrust * rtb_MathFunction_idx_1) -
    (float)rtb_imu_tmp_0;
  rtb_IntegralGain_idx_1 = 0.7F * (-rtb_SaturationThrust *
    rtb_MathFunction_idx_0 + rtb_MathFunction_idx_2 * rtb_MathFunction_idx_1) -
    (float)sy;

  /* Gain: '<S212>/Derivative Gain' incorporates:
   *  Gain: '<S216>/Integral Gain'
   */
  rtb_MathFunction_idx_1 = 0.025F * rtb_TmpSignalConversionAtSFun_0;
  rtb_MathFunction_idx_0 = rtb_MathFunction_idx_1;

  /* Gain: '<S222>/Filter Coefficient' incorporates:
   *  DiscreteIntegrator: '<S214>/Filter'
   *  Gain: '<S212>/Derivative Gain'
   *  Sum: '<S214>/SumD'
   */
  rtb_MathFunction_idx_2 = 100.0F * (rtb_MathFunction_idx_1 -
    flightLive_DW->Filter_DSTATE[0]);
  rtb_FilterCoefficient_idx_0 = rtb_MathFunction_idx_2;

  /* Sum: '<S228>/Sum' incorporates:
   *  DiscreteIntegrator: '<S219>/Integrator'
   *  Gain: '<S212>/Derivative Gain'
   *  Gain: '<S224>/Proportional Gain'
   */
  rtb_IntegralGain_0 = (0.25F * rtb_TmpSignalConversionAtSFun_0 +
                        flightLive_DW->Integrator_DSTATE[0]) +
    rtb_MathFunction_idx_2;
  rtb_TmpSignalConversionAtSFun_0 = rtb_IntegralGain_0;

  /* Saturate: '<S226>/Saturation' */
  if (rtb_IntegralGain_0 > 0.34906584F) {
    rtb_IntegralGain_0 = 0.34906584F;
  } else if (rtb_IntegralGain_0 < -0.34906584F) {
    rtb_IntegralGain_0 = -0.34906584F;
  }

  /* DiscreteTransferFcn: '<S17>/Discrete Transfer Fcn' incorporates:
   *  Saturate: '<S226>/Saturation'
   */
  DiscreteTransferFcn_tmp = (rtb_IntegralGain_0 - -6.957747F *
    flightLive_DW->DiscreteTransferFcn_states[0]) / 8.957747F;
  DiscreteTransferFcn_tmp_idx_0 = DiscreteTransferFcn_tmp;
  rtb_DiscreteTransferFcn_idx_0 = DiscreteTransferFcn_tmp +
    flightLive_DW->DiscreteTransferFcn_states[0];

  /* Gain: '<S212>/Derivative Gain' incorporates:
   *  Gain: '<S216>/Integral Gain'
   */
  rtb_MathFunction_idx_1 = 0.025F * rtb_IntegralGain_idx_1;

  /* Gain: '<S222>/Filter Coefficient' incorporates:
   *  DiscreteIntegrator: '<S214>/Filter'
   *  Gain: '<S212>/Derivative Gain'
   *  Sum: '<S214>/SumD'
   */
  rtb_MathFunction_idx_2 = 100.0F * (rtb_MathFunction_idx_1 -
    flightLive_DW->Filter_DSTATE[1]);

  /* Sum: '<S228>/Sum' incorporates:
   *  DiscreteIntegrator: '<S219>/Integrator'
   *  Gain: '<S212>/Derivative Gain'
   *  Gain: '<S224>/Proportional Gain'
   */
  rtb_IntegralGain_0 = (0.25F * rtb_IntegralGain_idx_1 +
                        flightLive_DW->Integrator_DSTATE[1]) +
    rtb_MathFunction_idx_2;

  /* Saturate: '<S226>/Saturation' */
  if (rtb_IntegralGain_0 > 0.34906584F) {
    rtb_SaturationThrust = 0.34906584F;
  } else if (rtb_IntegralGain_0 < -0.34906584F) {
    rtb_SaturationThrust = -0.34906584F;
  } else {
    rtb_SaturationThrust = rtb_IntegralGain_0;
  }

  /* DiscreteTransferFcn: '<S17>/Discrete Transfer Fcn' incorporates:
   *  Saturate: '<S226>/Saturation'
   */
  DiscreteTransferFcn_tmp = (rtb_SaturationThrust - -6.957747F *
    flightLive_DW->DiscreteTransferFcn_states[1]) / 8.957747F;
  rtb_DiscreteTransferFcn_idx_1 = DiscreteTransferFcn_tmp +
    flightLive_DW->DiscreteTransferFcn_states[1];

  /* Switch: '<S5>/Switch_refAtt' incorporates:
   *  DiscreteTransferFcn: '<S17>/Discrete Transfer Fcn'
   *  Gain: '<S17>/Gain1'
   *  MATLAB Function: '<Root>/Commands and monitor'
   */
  if (newR) {
    rtb_DiscreteTransferFcn_idx_0 = -rtb_DiscreteTransferFcn_idx_0;
  } else {
    rtb_DiscreteTransferFcn_idx_0 = 0.0F;
    rtb_DiscreteTransferFcn_idx_1 = 0.0F;
  }

  /* End of Switch: '<S5>/Switch_refAtt' */

  /* Sum: '<S15>/Sum1' incorporates:
   *  Gain: '<S62>/Proportional Gain'
   *  MATLAB Function: '<Root>/Linear KF'
   *  SignalConversion generated from: '<S6>/ SFunction '
   *  Sum: '<S15>/Sum19'
   */
  rtb_DiscreteTransferFcn_idx_0 = 4.0F * (rtb_DiscreteTransferFcn_idx_0 -
    flightLive_DW->Merge[0]) - (float)rtb_imu_tmp_idx_1;
  rtb_DiscreteTransferFcn_idx_1 = 4.0F * (rtb_DiscreteTransferFcn_idx_1 -
    flightLive_DW->Merge[1]) - (float)rtb_imu_tmp_idx_0;

  /* Sum: '<S19>/Sum4' incorporates:
   *  DiscreteIntegrator: '<S19>/Discrete-Time Integrator'
   *  Gain: '<S19>/D_z'
   *  Gain: '<S19>/P_z'
   *  MATLAB Function: '<Root>/Linear KF'
   *  Sum: '<S19>/Sum15'
   *  Switch: '<S19>/TakeoffOrControl_Switch'
   */
  rtb_IntegralGain_idx_1 = ((flightLive_DW->DiscreteTimeIntegrator_DSTATE +
    0.83809525F * rtb_TmpSignalConversionAtSFun_1) - 0.31428573F * (float)
    flightLive_DW->z[1]) - 0.64746F;

  /* Saturate: '<S19>/SaturationThrust' */
  if (rtb_IntegralGain_idx_1 > 1.656F) {
    /* SignalConversion generated from: '<S16>/Product' */
    tmp[0] = 1.656F;
  } else if (rtb_IntegralGain_idx_1 < -1.656F) {
    /* SignalConversion generated from: '<S16>/Product' */
    tmp[0] = -1.656F;
  } else {
    /* SignalConversion generated from: '<S16>/Product' */
    tmp[0] = rtb_IntegralGain_idx_1;
  }

  /* End of Saturate: '<S19>/SaturationThrust' */

  /* SignalConversion generated from: '<S16>/Product' incorporates:
   *  DiscreteIntegrator: '<S18>/Discrete-Time Integrator'
   *  Gain: '<S18>/D_yaw'
   *  Gain: '<S18>/I_yaw'
   *  Gain: '<S18>/P_yaw'
   *  MATLAB Function: '<Root>/Linear KF'
   *  Sum: '<S18>/Sum2'
   */
  rtb_SaturationThrust = 0.004F * rtb_Saturation_f;
  tmp[1] = (flightLive_DW->DiscreteTimeIntegrator_DSTATE_k +
            rtb_SaturationThrust) - 0.0012F * (float)rtb_imu_tmp_idx_2;

  /* Gain: '<S114>/Filter Coefficient' incorporates:
   *  DiscreteIntegrator: '<S106>/Filter'
   *  Gain: '<S104>/Derivative Gain'
   *  Sum: '<S106>/SumD'
   */
  rtb_Saturation_f = 70.0F * (3.4834786E-5F * rtb_DiscreteTransferFcn_idx_0 -
    flightLive_DW->Filter_DSTATE_o[0]);
  rtb_Saturation_idx_0 = rtb_Saturation_f;

  /* Sum: '<S120>/Sum' incorporates:
   *  DiscreteIntegrator: '<S111>/Integrator'
   *  Gain: '<S104>/Derivative Gain'
   *  Gain: '<S116>/Proportional Gain'
   */
  rtb_DeadZone_p_0 = (0.00087086967F * rtb_DiscreteTransferFcn_idx_0 +
                      flightLive_DW->Integrator_DSTATE_n[0]) + rtb_Saturation_f;
  rtb_DeadZone_p_idx_0 = rtb_DeadZone_p_0;

  /* Saturate: '<S118>/Saturation' */
  if (rtb_DeadZone_p_0 > 0.02F) {
    /* SignalConversion generated from: '<S16>/Product' */
    tmp[2] = 0.02F;
  } else if (rtb_DeadZone_p_0 < -0.02F) {
    /* SignalConversion generated from: '<S16>/Product' */
    tmp[2] = -0.02F;
  } else {
    /* SignalConversion generated from: '<S16>/Product' */
    tmp[2] = rtb_DeadZone_p_0;
  }

  /* Gain: '<S114>/Filter Coefficient' incorporates:
   *  DiscreteIntegrator: '<S106>/Filter'
   *  Gain: '<S104>/Derivative Gain'
   *  Sum: '<S106>/SumD'
   */
  rtb_Saturation_f = 70.0F * (2.659109E-5F * rtb_DiscreteTransferFcn_idx_1 -
    flightLive_DW->Filter_DSTATE_o[1]);

  /* Sum: '<S120>/Sum' incorporates:
   *  DiscreteIntegrator: '<S111>/Integrator'
   *  Gain: '<S104>/Derivative Gain'
   *  Gain: '<S116>/Proportional Gain'
   */
  rtb_DeadZone_p_0 = (0.00066477724F * rtb_DiscreteTransferFcn_idx_1 +
                      flightLive_DW->Integrator_DSTATE_n[1]) + rtb_Saturation_f;

  /* Saturate: '<S118>/Saturation' */
  if (rtb_DeadZone_p_0 > 0.02F) {
    /* SignalConversion generated from: '<S16>/Product' */
    tmp[3] = 0.02F;
  } else if (rtb_DeadZone_p_0 < -0.02F) {
    /* SignalConversion generated from: '<S16>/Product' */
    tmp[3] = -0.02F;
  } else {
    /* SignalConversion generated from: '<S16>/Product' */
    tmp[3] = rtb_DeadZone_p_0;
  }

  /* Product: '<S16>/Product' incorporates:
   *  Constant: '<S16>/TorqueTotalThrustToThrustPerMotor'
   */
  rtb_IntegralGain_idx_1 = 0.0F;
  tmp_1 = 0.0F;
  tmp_2 = 0.0F;
  tmp_3 = 0.0F;
  for (r1 = 0; r1 < 4; r1++) {
    tmp_0 = tmp[r1];
    r3 = r1 << 2;
    rtb_IntegralGain_idx_1 +=
      flightLive_ConstP.TorqueTotalThrustToThrustPerMot[r3] * tmp_0;
    tmp_1 += flightLive_ConstP.TorqueTotalThrustToThrustPerMot[r3 + 1] * tmp_0;
    tmp_2 += flightLive_ConstP.TorqueTotalThrustToThrustPerMot[r3 + 2] * tmp_0;
    tmp_3 += flightLive_ConstP.TorqueTotalThrustToThrustPerMot[r3 + 3] * tmp_0;
  }

  /* End of Product: '<S16>/Product' */

  /* Saturate: '<S20>/Saturation5' incorporates:
   *  Gain: '<S20>/ThrustToMotorCommand'
   */
  rtb_IntegralGain_idx_1 *= -1111.1111F;
  if (rtb_IntegralGain_idx_1 > 500.0F) {
    /* Outport: '<Root>/output' incorporates:
     *  Gain: '<S20>/MotorDirections'
     *  MATLAB Function: '<Root>/Encode'
     */
    flightLive_Y_output[0] = 500.0;
  } else if (rtb_IntegralGain_idx_1 < 0.0F) {
    /* Outport: '<Root>/output' incorporates:
     *  Gain: '<S20>/MotorDirections'
     *  MATLAB Function: '<Root>/Encode'
     */
    flightLive_Y_output[0] = 0.0;
  } else {
    /* Outport: '<Root>/output' incorporates:
     *  Gain: '<S20>/MotorDirections'
     *  MATLAB Function: '<Root>/Encode'
     */
    flightLive_Y_output[0] = rtb_IntegralGain_idx_1;
  }

  rtb_IntegralGain_idx_1 = -1111.1111F * tmp_1;
  if (rtb_IntegralGain_idx_1 > 500.0F) {
    /* Outport: '<Root>/output' incorporates:
     *  Gain: '<S20>/MotorDirections'
     *  MATLAB Function: '<Root>/Encode'
     */
    flightLive_Y_output[1] = -500.0;
  } else if (rtb_IntegralGain_idx_1 < 0.0F) {
    /* Outport: '<Root>/output' incorporates:
     *  Gain: '<S20>/MotorDirections'
     *  MATLAB Function: '<Root>/Encode'
     */
    flightLive_Y_output[1] = -0.0;
  } else {
    /* Outport: '<Root>/output' incorporates:
     *  Gain: '<S20>/MotorDirections'
     *  MATLAB Function: '<Root>/Encode'
     */
    flightLive_Y_output[1] = -rtb_IntegralGain_idx_1;
  }

  rtb_IntegralGain_idx_1 = -1111.1111F * tmp_2;
  if (rtb_IntegralGain_idx_1 > 500.0F) {
    /* Outport: '<Root>/output' incorporates:
     *  Gain: '<S20>/MotorDirections'
     *  MATLAB Function: '<Root>/Encode'
     */
    flightLive_Y_output[2] = 500.0;
  } else if (rtb_IntegralGain_idx_1 < 0.0F) {
    /* Outport: '<Root>/output' incorporates:
     *  Gain: '<S20>/MotorDirections'
     *  MATLAB Function: '<Root>/Encode'
     */
    flightLive_Y_output[2] = 0.0;
  } else {
    /* Outport: '<Root>/output' incorporates:
     *  Gain: '<S20>/MotorDirections'
     *  MATLAB Function: '<Root>/Encode'
     */
    flightLive_Y_output[2] = rtb_IntegralGain_idx_1;
  }

  rtb_IntegralGain_idx_1 = -1111.1111F * tmp_3;
  if (rtb_IntegralGain_idx_1 > 500.0F) {
    /* Outport: '<Root>/output' incorporates:
     *  Gain: '<S20>/MotorDirections'
     *  MATLAB Function: '<Root>/Encode'
     */
    flightLive_Y_output[3] = -500.0;
  } else if (rtb_IntegralGain_idx_1 < 0.0F) {
    /* Outport: '<Root>/output' incorporates:
     *  Gain: '<S20>/MotorDirections'
     *  MATLAB Function: '<Root>/Encode'
     */
    flightLive_Y_output[3] = -0.0;
  } else {
    /* Outport: '<Root>/output' incorporates:
     *  Gain: '<S20>/MotorDirections'
     *  MATLAB Function: '<Root>/Encode'
     */
    flightLive_Y_output[3] = -rtb_IntegralGain_idx_1;
  }

  /* Outport: '<Root>/output' incorporates:
   *  MATLAB Function: '<Root>/Commands and monitor'
   *  MATLAB Function: '<Root>/Encode'
   *  MATLAB Function: '<Root>/Linear KF'
   *  Saturate: '<S20>/Saturation5'
   *  SignalConversion generated from: '<S6>/ SFunction '
   */
  flightLive_Y_output[4] = (float)flightLive_DW->xy[0];
  flightLive_Y_output[5] = (float)flightLive_DW->xy[1];
  flightLive_Y_output[6] = (float)flightLive_DW->z[0];
  flightLive_Y_output[7] = rtb_TmpSignalConversionAtSFun_2;
  flightLive_Y_output[8] = flightLive_DW->Merge[0];
  flightLive_Y_output[9] = flightLive_DW->Merge[1];
  flightLive_Y_output[10] = (float)rtb_imu_tmp_0;
  flightLive_Y_output[11] = (float)sy;
  flightLive_Y_output[12] = (float)flightLive_DW->z[1];
  flightLive_Y_output[13] = (float)rtb_imu_tmp_idx_0;
  flightLive_Y_output[14] = (float)rtb_imu_tmp_idx_1;
  flightLive_Y_output[15] = (float)rtb_imu_tmp_idx_2;
  for (r1 = 0; r1 < 6; r1++) {
    flightLive_Y_output[r1 + 16] = rtb_health[r1];
  }

  flightLive_Y_output[22] = cy;
  flightLive_Y_output[25] = r2;
  flightLive_Y_output[26] = newF;

  /* Update for Memory: '<S2>/Memory' */
  flightLive_DW->Memory_PreviousInput[0] = rtb_TmpSignalConversionAtSFun_2;

  /* Outport: '<Root>/output' incorporates:
   *  MATLAB Function: '<Root>/Commands and monitor'
   *  MATLAB Function: '<Root>/Encode'
   *  Saturate: '<S20>/Saturation5'
   */
  flightLive_Y_output[23] = B[0];

  /* DeadZone: '<S103>/DeadZone' */
  if (rtb_DeadZone_p_idx_0 > 0.02F) {
    rtb_DeadZone_p_idx_0 -= 0.02F;
  } else if (rtb_DeadZone_p_idx_0 >= -0.02F) {
    rtb_DeadZone_p_idx_0 = 0.0F;
  } else {
    rtb_DeadZone_p_idx_0 -= -0.02F;
  }

  /* Gain: '<S108>/Integral Gain' */
  rtb_DiscreteTransferFcn_idx_0 *= 0.0017417393F;

  /* DeadZone: '<S211>/DeadZone' */
  if (rtb_TmpSignalConversionAtSFun_0 > 0.34906584F) {
    rtb_TmpSignalConversionAtSFun_0 -= 0.34906584F;
  } else if (rtb_TmpSignalConversionAtSFun_0 >= -0.34906584F) {
    rtb_TmpSignalConversionAtSFun_0 = 0.0F;
  } else {
    rtb_TmpSignalConversionAtSFun_0 -= -0.34906584F;
  }

  /* Update for Memory: '<S2>/Memory' */
  flightLive_DW->Memory_PreviousInput[1] = flightLive_DW->Merge[0];

  /* Outport: '<Root>/output' incorporates:
   *  MATLAB Function: '<Root>/Commands and monitor'
   *  MATLAB Function: '<Root>/Encode'
   *  Saturate: '<S20>/Saturation5'
   */
  flightLive_Y_output[24] = B[1];

  /* DeadZone: '<S103>/DeadZone' incorporates:
   *  Sum: '<S120>/Sum'
   */
  if (rtb_DeadZone_p_0 > 0.02F) {
    rtb_TmpSignalConversionAtSFun_2 = rtb_DeadZone_p_0 - 0.02F;
  } else if (rtb_DeadZone_p_0 >= -0.02F) {
    rtb_TmpSignalConversionAtSFun_2 = 0.0F;
  } else {
    rtb_TmpSignalConversionAtSFun_2 = rtb_DeadZone_p_0 - -0.02F;
  }

  /* Gain: '<S108>/Integral Gain' */
  rtb_DiscreteTransferFcn_idx_1 *= 0.0013295545F;

  /* DeadZone: '<S211>/DeadZone' incorporates:
   *  Sum: '<S228>/Sum'
   */
  if (rtb_IntegralGain_0 > 0.34906584F) {
    rtb_IntegralGain_idx_1 = rtb_IntegralGain_0 - 0.34906584F;
  } else if (rtb_IntegralGain_0 >= -0.34906584F) {
    rtb_IntegralGain_idx_1 = 0.0F;
  } else {
    rtb_IntegralGain_idx_1 = rtb_IntegralGain_0 - -0.34906584F;
  }

  /* Update for Memory: '<S2>/Memory' */
  flightLive_DW->Memory_PreviousInput[2] = flightLive_DW->Merge[1];

  /* Update for DiscreteIntegrator: '<S19>/Discrete-Time Integrator' incorporates:
   *  Gain: '<S19>/I_z'
   */
  flightLive_DW->DiscreteTimeIntegrator_DSTATE += 0.005F * (0.25142857F *
    rtb_TmpSignalConversionAtSFun_1);
  if (flightLive_DW->DiscreteTimeIntegrator_DSTATE > 2.0F) {
    flightLive_DW->DiscreteTimeIntegrator_DSTATE = 2.0F;
  } else if (flightLive_DW->DiscreteTimeIntegrator_DSTATE < -2.0F) {
    flightLive_DW->DiscreteTimeIntegrator_DSTATE = -2.0F;
  }

  /* End of Update for DiscreteIntegrator: '<S19>/Discrete-Time Integrator' */

  /* Update for DiscreteIntegrator: '<S18>/Discrete-Time Integrator' */
  flightLive_DW->DiscreteTimeIntegrator_DSTATE_k += 0.005F *
    rtb_SaturationThrust;
  if (flightLive_DW->DiscreteTimeIntegrator_DSTATE_k > 0.002F) {
    flightLive_DW->DiscreteTimeIntegrator_DSTATE_k = 0.002F;
  } else if (flightLive_DW->DiscreteTimeIntegrator_DSTATE_k < -0.002F) {
    flightLive_DW->DiscreteTimeIntegrator_DSTATE_k = -0.002F;
  }

  /* End of Update for DiscreteIntegrator: '<S18>/Discrete-Time Integrator' */

  /* Switch: '<S209>/Switch1' incorporates:
   *  Constant: '<S209>/Clamping_zero'
   *  Constant: '<S209>/Constant'
   *  Constant: '<S209>/Constant2'
   *  RelationalOperator: '<S209>/fix for DT propagation issue'
   */
  if (rtb_TmpSignalConversionAtSFun_0 > 0.0F) {
    tmp_4 = 1;
  } else {
    tmp_4 = -1;
  }

  /* Switch: '<S209>/Switch2' incorporates:
   *  Constant: '<S209>/Clamping_zero'
   *  Constant: '<S209>/Constant3'
   *  Constant: '<S209>/Constant4'
   *  Gain: '<S216>/Integral Gain'
   *  RelationalOperator: '<S209>/fix for DT propagation issue1'
   */
  if (rtb_MathFunction_idx_0 > 0.0F) {
    tmp_5 = 1;
  } else {
    tmp_5 = -1;
  }

  /* Switch: '<S209>/Switch' incorporates:
   *  Constant: '<S209>/Clamping_zero'
   *  Constant: '<S209>/Constant1'
   *  Logic: '<S209>/AND3'
   *  RelationalOperator: '<S209>/Equal1'
   *  RelationalOperator: '<S209>/Relational Operator'
   *  Switch: '<S209>/Switch1'
   *  Switch: '<S209>/Switch2'
   */
  if ((rtb_TmpSignalConversionAtSFun_0 != 0.0F) && (tmp_4 == tmp_5)) {
    rtb_MathFunction_idx_0 = 0.0F;
  }

  /* Update for DiscreteIntegrator: '<S219>/Integrator' incorporates:
   *  Switch: '<S209>/Switch'
   */
  flightLive_DW->Integrator_DSTATE[0] += 0.005F * rtb_MathFunction_idx_0;

  /* Update for DiscreteIntegrator: '<S214>/Filter' */
  flightLive_DW->Filter_DSTATE[0] += 0.005F * rtb_FilterCoefficient_idx_0;

  /* Update for DiscreteTransferFcn: '<S17>/Discrete Transfer Fcn' */
  flightLive_DW->DiscreteTransferFcn_states[0] = DiscreteTransferFcn_tmp_idx_0;

  /* Switch: '<S101>/Switch1' incorporates:
   *  Constant: '<S101>/Clamping_zero'
   *  Constant: '<S101>/Constant'
   *  Constant: '<S101>/Constant2'
   *  RelationalOperator: '<S101>/fix for DT propagation issue'
   */
  if (rtb_DeadZone_p_idx_0 > 0.0F) {
    tmp_4 = 1;
  } else {
    tmp_4 = -1;
  }

  /* Switch: '<S101>/Switch2' incorporates:
   *  Constant: '<S101>/Clamping_zero'
   *  Constant: '<S101>/Constant3'
   *  Constant: '<S101>/Constant4'
   *  RelationalOperator: '<S101>/fix for DT propagation issue1'
   */
  if (rtb_DiscreteTransferFcn_idx_0 > 0.0F) {
    tmp_5 = 1;
  } else {
    tmp_5 = -1;
  }

  /* Switch: '<S101>/Switch' incorporates:
   *  Constant: '<S101>/Clamping_zero'
   *  Constant: '<S101>/Constant1'
   *  Logic: '<S101>/AND3'
   *  RelationalOperator: '<S101>/Equal1'
   *  RelationalOperator: '<S101>/Relational Operator'
   *  Switch: '<S101>/Switch1'
   *  Switch: '<S101>/Switch2'
   */
  if ((rtb_DeadZone_p_idx_0 != 0.0F) && (tmp_4 == tmp_5)) {
    rtb_DiscreteTransferFcn_idx_0 = 0.0F;
  }

  /* Update for DiscreteIntegrator: '<S111>/Integrator' incorporates:
   *  Switch: '<S101>/Switch'
   */
  flightLive_DW->Integrator_DSTATE_n[0] += 0.005F *
    rtb_DiscreteTransferFcn_idx_0;

  /* Update for DiscreteIntegrator: '<S106>/Filter' */
  flightLive_DW->Filter_DSTATE_o[0] += 0.005F * rtb_Saturation_idx_0;

  /* Switch: '<S209>/Switch1' incorporates:
   *  Constant: '<S209>/Clamping_zero'
   *  Constant: '<S209>/Constant'
   *  Constant: '<S209>/Constant2'
   *  RelationalOperator: '<S209>/fix for DT propagation issue'
   */
  if (rtb_IntegralGain_idx_1 > 0.0F) {
    tmp_4 = 1;
  } else {
    tmp_4 = -1;
  }

  /* Switch: '<S209>/Switch2' incorporates:
   *  Constant: '<S209>/Clamping_zero'
   *  Constant: '<S209>/Constant3'
   *  Constant: '<S209>/Constant4'
   *  Gain: '<S212>/Derivative Gain'
   *  RelationalOperator: '<S209>/fix for DT propagation issue1'
   */
  if (rtb_MathFunction_idx_1 > 0.0F) {
    tmp_5 = 1;
  } else {
    tmp_5 = -1;
  }

  /* Switch: '<S209>/Switch' incorporates:
   *  Constant: '<S209>/Clamping_zero'
   *  Constant: '<S209>/Constant1'
   *  Logic: '<S209>/AND3'
   *  RelationalOperator: '<S209>/Equal1'
   *  RelationalOperator: '<S209>/Relational Operator'
   *  Switch: '<S209>/Switch1'
   *  Switch: '<S209>/Switch2'
   */
  if ((rtb_IntegralGain_idx_1 != 0.0F) && (tmp_4 == tmp_5)) {
    rtb_MathFunction_idx_1 = 0.0F;
  }

  /* Update for DiscreteIntegrator: '<S219>/Integrator' incorporates:
   *  Switch: '<S209>/Switch'
   */
  flightLive_DW->Integrator_DSTATE[1] += 0.005F * rtb_MathFunction_idx_1;

  /* Update for DiscreteIntegrator: '<S214>/Filter' incorporates:
   *  Gain: '<S222>/Filter Coefficient'
   */
  flightLive_DW->Filter_DSTATE[1] += 0.005F * rtb_MathFunction_idx_2;

  /* Update for DiscreteTransferFcn: '<S17>/Discrete Transfer Fcn' */
  flightLive_DW->DiscreteTransferFcn_states[1] = DiscreteTransferFcn_tmp;

  /* Switch: '<S101>/Switch1' incorporates:
   *  Constant: '<S101>/Clamping_zero'
   *  Constant: '<S101>/Constant'
   *  Constant: '<S101>/Constant2'
   *  RelationalOperator: '<S101>/fix for DT propagation issue'
   */
  if (rtb_TmpSignalConversionAtSFun_2 > 0.0F) {
    tmp_4 = 1;
  } else {
    tmp_4 = -1;
  }

  /* Switch: '<S101>/Switch2' incorporates:
   *  Constant: '<S101>/Clamping_zero'
   *  Constant: '<S101>/Constant3'
   *  Constant: '<S101>/Constant4'
   *  RelationalOperator: '<S101>/fix for DT propagation issue1'
   */
  if (rtb_DiscreteTransferFcn_idx_1 > 0.0F) {
    tmp_5 = 1;
  } else {
    tmp_5 = -1;
  }

  /* Switch: '<S101>/Switch' incorporates:
   *  Constant: '<S101>/Clamping_zero'
   *  Constant: '<S101>/Constant1'
   *  Logic: '<S101>/AND3'
   *  RelationalOperator: '<S101>/Equal1'
   *  RelationalOperator: '<S101>/Relational Operator'
   *  Switch: '<S101>/Switch1'
   *  Switch: '<S101>/Switch2'
   */
  if ((rtb_TmpSignalConversionAtSFun_2 != 0.0F) && (tmp_4 == tmp_5)) {
    rtb_DiscreteTransferFcn_idx_1 = 0.0F;
  }

  /* Update for DiscreteIntegrator: '<S111>/Integrator' incorporates:
   *  Switch: '<S101>/Switch'
   */
  flightLive_DW->Integrator_DSTATE_n[1] += 0.005F *
    rtb_DiscreteTransferFcn_idx_1;

  /* Update for DiscreteIntegrator: '<S106>/Filter' incorporates:
   *  Gain: '<S114>/Filter Coefficient'
   */
  flightLive_DW->Filter_DSTATE_o[1] += 0.005F * rtb_Saturation_f;
}

/* Model initialize function */
void flightLive_initialize(RT_MODEL_flightLive_T *const flightLive_M, double
  flightLive_U_input[20], double flightLive_Y_output[27])
{
  DW_flightLive_T *flightLive_DW = flightLive_M->dwork;

  /* Registration code */

  /* initialize non-finites */
  rt_InitInfAndNaN(sizeof(double));

  /* states (dwork) */
  (void) memset((void *)flightLive_DW, 0,
                sizeof(DW_flightLive_T));

  /* external inputs */
  (void)memset(&flightLive_U_input[0], 0, 20U * sizeof(double));

  /* external outputs */
  (void)memset(&flightLive_Y_output[0], 0, 27U * sizeof(double));

  /* SystemInitialize for Merge: '<S2>/Merge' */
  flightLive_DW->Merge[0] = 0.0F;
  flightLive_DW->Merge[1] = 0.0F;

  /* SystemInitialize for MATLAB Function: '<Root>/Linear KF' */
  flightLive_DW->z_not_empty = false;
  flightLive_DW->P[1] = 0.0;
  flightLive_DW->P[2] = 0.0;
  flightLive_DW->P[0] = 0.01;
  flightLive_DW->P[3] = 0.1;
  memset(&flightLive_DW->Pv[0], 0, sizeof(double) << 4U);
  flightLive_DW->Pv[0] = 0.1;
  flightLive_DW->Pv[5] = 0.1;
  flightLive_DW->Pv[10] = 0.25;
  flightLive_DW->Pv[15] = 0.25;
  flightLive_DW->lastRange = -1.0;
  flightLive_DW->lastFlow = -1.0;
  flightLive_DW->beam = 0.05;
  flightLive_DW->rangeStamp = -1.0;
  flightLive_DW->flowStamp = -1.0;
}

/* Model terminate function */
void flightLive_terminate(RT_MODEL_flightLive_T *const flightLive_M)
{
  /* (no terminate code required) */
  UNUSED_PARAMETER(flightLive_M);
}

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
