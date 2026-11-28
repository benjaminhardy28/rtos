/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * File: flightNav.h
 *
 * Code generated for Simulink model 'flightNav'.
 *
 * Model version                  : 1.3
 * Simulink Coder version         : 26.2 (R2026b) 22-May-2026
 * C/C++ source code generated on : Wed Nov 25 19:05:41 2026
 *
 * Target selection: ert.tlc
 * Embedded hardware selection: Intel->x86-64 (Windows64)
 * Code generation objectives: Unspecified
 * Validation result: Not run
 */

#ifndef flightNav_h_
#define flightNav_h_
#ifndef flightNav_COMMON_INCLUDES_
#define flightNav_COMMON_INCLUDES_
#include <stdbool.h>
#include <stdint.h>
#include "complex_types.h"
#endif                                 /* flightNav_COMMON_INCLUDES_ */

#include <string.h>

/* Macros for accessing real-time model data structure */
#ifndef rtmGetErrorStatus
#define rtmGetErrorStatus(rtm)         ((rtm)->errorStatus)
#endif

#ifndef rtmSetErrorStatus
#define rtmSetErrorStatus(rtm, val)    ((rtm)->errorStatus = (val))
#endif

/* Forward declaration for rtModel */
typedef struct tag_RTM_flightNav_T RT_MODEL_flightNav_T;

#ifndef DEFINED_TYPEDEF_FOR_CommandBus_
#define DEFINED_TYPEDEF_FOR_CommandBus_

typedef struct {
  bool controlModePosVSOrient;
  float pos_ref[3];
  bool takeoff_flag;
  float orient_ref[3];
  uint32_t live_time_ticks;
} CommandBus;

#endif

#ifndef DEFINED_TYPEDEF_FOR_statesEstim_t_
#define DEFINED_TYPEDEF_FOR_statesEstim_t_

typedef struct {
  float X;
  float Y;
  float Z;
  float yaw;
  float pitch;
  float roll;
  float dx;
  float dy;
  float dz;
  float p;
  float q;
  float r;
} statesEstim_t;

#endif

#ifndef DEFINED_TYPEDEF_FOR_struct_IM2V5zh0z3rgbdlTKCKXtF_
#define DEFINED_TYPEDEF_FOR_struct_IM2V5zh0z3rgbdlTKCKXtF_

typedef struct {
  double Ts;
  double mass;
  double arm;
  double inertia[9];
  double rotorRadius;
  double maxThrust;
  double maxOmega;
  double torquePerThrust;
  double cg[3];
  double motorTau;
  double thrustScale;
  double accBias[3];
  double gyroBias[3];
  double accStd;
  double gyroStd;
  double imuDelay;
  double rangePeriod;
  double flowPeriod;
  double rangeDelay;
  double flowDelay;
  double rangeStd;
  double rangeBias;
  double flowStd;
  bool flowRotationCompensated;
  double rangeLimits[2];
  double sensorPosition[3];
  double sensorToBody[9];
  double imuPosition[3];
  double imuToBody[9];
  double minCosTilt;
  double minFlowHeight;
  double maxAge;
  double flowQuality;
  double minQuality;
  double initialPosition[3];
  double initialVelocity[3];
  double initialEuler[3];
  double initialRates[3];
  double groundClearance;
  double groundStiffness;
  double groundDamping;
  double hoverHeight;
  double altitudeStep;
  double velocityCommand[2];
  double stopTime;
  double noiseSeed;
  double massScale;
  double inertiaScale;
  double actuatorScale;
  double hardTimeout;
  double maxTilt;
  double maxHeight;
  double estAccelNoise;
  double estFlowStd;
  double estAccelBiasWalk;
  double estRangeStd;
  double complementaryWeight;
  double complementaryThreshold;
  double horizontalP;
  double horizontalI;
  double horizontalD;
  double rateGainScale;
  double estInitialHeight;
  double estInitialVelocityNed[3];
  double estInitialPositionNE[2];
  double estInitialYawPitchRoll[3];
  double referenceHeightLimits[2];
  double referenceVelocityLimit;
} struct_IM2V5zh0z3rgbdlTKCKXtF;

#endif

/* Block signals and states (default storage) for system '<Root>' */
typedef struct {
  double z[2];                         /* '<Root>/Linear KF' */
  double P[4];                         /* '<Root>/Linear KF' */
  double v[4];                         /* '<Root>/Linear KF' */
  double Pv[16];                       /* '<Root>/Linear KF' */
  double xy[2];                        /* '<Root>/Linear KF' */
  double lastRange;                    /* '<Root>/Linear KF' */
  double lastFlow;                     /* '<Root>/Linear KF' */
  double beam;                         /* '<Root>/Linear KF' */
  double rangeStamp;                   /* '<Root>/Linear KF' */
  double flowStamp;                    /* '<Root>/Linear KF' */
  float Merge[2];                      /* '<S2>/Merge' */
  float Integrator_DSTATE[2];          /* '<S163>/Integrator' */
  float Filter_DSTATE[2];              /* '<S158>/Filter' */
  float DiscreteTransferFcn_states[2]; /* '<S17>/Discrete Transfer Fcn' */
  float Memory_PreviousInput[3];       /* '<S2>/Memory' */
  float DiscreteTimeIntegrator_DSTATE; /* '<S19>/Discrete-Time Integrator' */
  float DiscreteTimeIntegrator_DSTATE_k;/* '<S18>/Discrete-Time Integrator' */
  bool z_not_empty;                    /* '<Root>/Linear KF' */
} DW_flightNav_T;

/* Invariant block signals (default storage) */
typedef struct {
  const float DataTypeConversion;      /* '<S2>/Data Type Conversion' */
  const float Gain1;                   /* '<S10>/Gain1' */
} ConstB_flightNav_T;

/* Constant parameters (default storage) */
typedef struct {
  /* Pooled Parameter (Expression: Micro)
   * Referenced by:
   *   '<Root>/Commands and monitor'
   *   '<Root>/Decode'
   *   '<Root>/Linear KF'
   */
  struct_IM2V5zh0z3rgbdlTKCKXtF pooled1;
} ConstP_flightNav_T;

/* Real-time Model Data Structure */
struct tag_RTM_flightNav_T {
  const char * volatile errorStatus;
  DW_flightNav_T *dwork;
};

extern const ConstB_flightNav_T flightNav_ConstB;/* constant block i/o */

/* Constant parameters (default storage) */
extern const ConstP_flightNav_T flightNav_ConstP;

/* Model entry point functions */
extern void flightNav_initialize(RT_MODEL_flightNav_T *const flightNav_M, double
  flightNav_U_input[20], double flightNav_Y_output[27]);
extern void flightNav_step(RT_MODEL_flightNav_T *const flightNav_M, double
  flightNav_U_input[20], double flightNav_Y_output[27]);
extern void flightNav_terminate(RT_MODEL_flightNav_T *const flightNav_M);

/*-
 * These blocks were eliminated from the model due to optimizations:
 *
 * Block '<S2>/Data Type Conversion1' : Unused code path elimination
 * Block '<S15>/Sum1' : Unused code path elimination
 * Block '<S16>/TorqueTotalThrustToThrustPerMotor' : Unused code path elimination
 * Block '<S2>/Data Type Conversion2' : Eliminate redundant data type conversion
 * Block '<S2>/Data Type Conversion3' : Eliminate redundant data type conversion
 */

/*-
 * The generated code includes comments that allow you to trace directly
 * back to the appropriate location in the model.  The basic format
 * is <system>/block_name, where system is the system number (uniquely
 * assigned by Simulink) and block_name is the name of the block.
 *
 * Use the MATLAB hilite_system command to trace the generated code back
 * to the model.  For example,
 *
 * hilite_system('<S3>')    - opens system 3
 * hilite_system('<S3>/Kp') - opens and selects block Kp which resides in S3
 *
 * Here is the system hierarchy for this model
 *
 * '<Root>' : 'flightNav'
 * '<S1>'   : 'flightNav/Commands and monitor'
 * '<S2>'   : 'flightNav/Complementary attitude'
 * '<S3>'   : 'flightNav/Decode'
 * '<S4>'   : 'flightNav/Encode'
 * '<S5>'   : 'flightNav/Flight Controller'
 * '<S6>'   : 'flightNav/Linear KF'
 * '<S7>'   : 'flightNav/Complementary attitude/Compare To Constant'
 * '<S8>'   : 'flightNav/Complementary attitude/Compare To Constant1'
 * '<S9>'   : 'flightNav/Complementary attitude/If Action Subsystem'
 * '<S10>'  : 'flightNav/Complementary attitude/If Action Subsystem1'
 * '<S11>'  : 'flightNav/Complementary attitude/If Action Subsystem2'
 * '<S12>'  : 'flightNav/Complementary attitude/If Action Subsystem3'
 * '<S13>'  : 'flightNav/Complementary attitude/Wbe'
 * '<S14>'  : 'flightNav/Complementary attitude/Wbe/Create 3x3 Matrix'
 * '<S15>'  : 'flightNav/Flight Controller/Attitude'
 * '<S16>'  : 'flightNav/Flight Controller/ControlMixer'
 * '<S17>'  : 'flightNav/Flight Controller/XY-to-reference-orientation'
 * '<S18>'  : 'flightNav/Flight Controller/Yaw'
 * '<S19>'  : 'flightNav/Flight Controller/gravity feedforward//equilibrium thrust'
 * '<S20>'  : 'flightNav/Flight Controller/Attitude/PID Controller'
 * '<S21>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Anti-windup'
 * '<S22>'  : 'flightNav/Flight Controller/Attitude/PID Controller/D Gain'
 * '<S23>'  : 'flightNav/Flight Controller/Attitude/PID Controller/External Derivative'
 * '<S24>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Filter'
 * '<S25>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Filter ICs'
 * '<S26>'  : 'flightNav/Flight Controller/Attitude/PID Controller/I Gain'
 * '<S27>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Ideal P Gain'
 * '<S28>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Ideal P Gain Fdbk'
 * '<S29>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Integrator'
 * '<S30>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Integrator ICs'
 * '<S31>'  : 'flightNav/Flight Controller/Attitude/PID Controller/N Copy'
 * '<S32>'  : 'flightNav/Flight Controller/Attitude/PID Controller/N Gain'
 * '<S33>'  : 'flightNav/Flight Controller/Attitude/PID Controller/P Copy'
 * '<S34>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Parallel P Gain'
 * '<S35>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Reset Signal'
 * '<S36>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Saturation'
 * '<S37>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Saturation Fdbk'
 * '<S38>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Sum'
 * '<S39>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Sum Fdbk'
 * '<S40>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Tracking Mode'
 * '<S41>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Tracking Mode Sum'
 * '<S42>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Tsamp - Integral'
 * '<S43>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Tsamp - Ngain'
 * '<S44>'  : 'flightNav/Flight Controller/Attitude/PID Controller/postSat Signal'
 * '<S45>'  : 'flightNav/Flight Controller/Attitude/PID Controller/preInt Signal'
 * '<S46>'  : 'flightNav/Flight Controller/Attitude/PID Controller/preSat Signal'
 * '<S47>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Anti-windup/Disabled'
 * '<S48>'  : 'flightNav/Flight Controller/Attitude/PID Controller/D Gain/Disabled'
 * '<S49>'  : 'flightNav/Flight Controller/Attitude/PID Controller/External Derivative/Disabled'
 * '<S50>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Filter/Disabled'
 * '<S51>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Filter ICs/Disabled'
 * '<S52>'  : 'flightNav/Flight Controller/Attitude/PID Controller/I Gain/Disabled'
 * '<S53>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Ideal P Gain/Passthrough'
 * '<S54>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Ideal P Gain Fdbk/Disabled'
 * '<S55>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Integrator/Disabled'
 * '<S56>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Integrator ICs/Disabled'
 * '<S57>'  : 'flightNav/Flight Controller/Attitude/PID Controller/N Copy/Disabled wSignal Specification'
 * '<S58>'  : 'flightNav/Flight Controller/Attitude/PID Controller/N Gain/Disabled'
 * '<S59>'  : 'flightNav/Flight Controller/Attitude/PID Controller/P Copy/Disabled'
 * '<S60>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Parallel P Gain/Internal Parameters'
 * '<S61>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Reset Signal/Disabled'
 * '<S62>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Saturation/Passthrough'
 * '<S63>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Saturation Fdbk/Disabled'
 * '<S64>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Sum/Passthrough_P'
 * '<S65>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Sum Fdbk/Disabled'
 * '<S66>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Tracking Mode/Disabled'
 * '<S67>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Tracking Mode Sum/Passthrough'
 * '<S68>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Tsamp - Integral/TsSignalSpecification'
 * '<S69>'  : 'flightNav/Flight Controller/Attitude/PID Controller/Tsamp - Ngain/Passthrough'
 * '<S70>'  : 'flightNav/Flight Controller/Attitude/PID Controller/postSat Signal/Forward_Path'
 * '<S71>'  : 'flightNav/Flight Controller/Attitude/PID Controller/preInt Signal/Internal PreInt'
 * '<S72>'  : 'flightNav/Flight Controller/Attitude/PID Controller/preSat Signal/Forward_Path'
 * '<S73>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller'
 * '<S74>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1'
 * '<S75>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Anti-windup'
 * '<S76>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/D Gain'
 * '<S77>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/External Derivative'
 * '<S78>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Filter'
 * '<S79>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Filter ICs'
 * '<S80>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/I Gain'
 * '<S81>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Ideal P Gain'
 * '<S82>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Ideal P Gain Fdbk'
 * '<S83>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Integrator'
 * '<S84>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Integrator ICs'
 * '<S85>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/N Copy'
 * '<S86>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/N Gain'
 * '<S87>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/P Copy'
 * '<S88>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Parallel P Gain'
 * '<S89>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Reset Signal'
 * '<S90>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Saturation'
 * '<S91>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Saturation Fdbk'
 * '<S92>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Sum'
 * '<S93>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Sum Fdbk'
 * '<S94>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Tracking Mode'
 * '<S95>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Tracking Mode Sum'
 * '<S96>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Tsamp - Integral'
 * '<S97>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Tsamp - Ngain'
 * '<S98>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/postSat Signal'
 * '<S99>'  : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/preInt Signal'
 * '<S100>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/preSat Signal'
 * '<S101>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Anti-windup/Disabled'
 * '<S102>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/D Gain/Disabled'
 * '<S103>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/External Derivative/Disabled'
 * '<S104>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Filter/Disabled'
 * '<S105>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Filter ICs/Disabled'
 * '<S106>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/I Gain/Disabled'
 * '<S107>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Ideal P Gain/Passthrough'
 * '<S108>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Ideal P Gain Fdbk/Disabled'
 * '<S109>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Integrator/Disabled'
 * '<S110>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Integrator ICs/Disabled'
 * '<S111>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/N Copy/Disabled wSignal Specification'
 * '<S112>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/N Gain/Disabled'
 * '<S113>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/P Copy/Disabled'
 * '<S114>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Parallel P Gain/Internal Parameters'
 * '<S115>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Reset Signal/Disabled'
 * '<S116>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Saturation/Passthrough'
 * '<S117>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Saturation Fdbk/Disabled'
 * '<S118>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Sum/Passthrough_P'
 * '<S119>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Sum Fdbk/Disabled'
 * '<S120>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Tracking Mode/Disabled'
 * '<S121>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Tracking Mode Sum/Passthrough'
 * '<S122>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Tsamp - Integral/TsSignalSpecification'
 * '<S123>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/Tsamp - Ngain/Passthrough'
 * '<S124>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/postSat Signal/Forward_Path'
 * '<S125>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/preInt Signal/Internal PreInt'
 * '<S126>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller/preSat Signal/Forward_Path'
 * '<S127>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Anti-windup'
 * '<S128>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/D Gain'
 * '<S129>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/External Derivative'
 * '<S130>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Filter'
 * '<S131>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Filter ICs'
 * '<S132>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/I Gain'
 * '<S133>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Ideal P Gain'
 * '<S134>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Ideal P Gain Fdbk'
 * '<S135>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Integrator'
 * '<S136>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Integrator ICs'
 * '<S137>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/N Copy'
 * '<S138>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/N Gain'
 * '<S139>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/P Copy'
 * '<S140>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Parallel P Gain'
 * '<S141>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Reset Signal'
 * '<S142>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Saturation'
 * '<S143>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Saturation Fdbk'
 * '<S144>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Sum'
 * '<S145>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Sum Fdbk'
 * '<S146>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Tracking Mode'
 * '<S147>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Tracking Mode Sum'
 * '<S148>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Tsamp - Integral'
 * '<S149>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Tsamp - Ngain'
 * '<S150>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/postSat Signal'
 * '<S151>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/preInt Signal'
 * '<S152>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/preSat Signal'
 * '<S153>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Anti-windup/Disc. Clamping Parallel'
 * '<S154>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Anti-windup/Disc. Clamping Parallel/Dead Zone'
 * '<S155>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Anti-windup/Disc. Clamping Parallel/Dead Zone/Enabled'
 * '<S156>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/D Gain/Internal Parameters'
 * '<S157>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/External Derivative/Error'
 * '<S158>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Filter/Disc. Forward Euler Filter'
 * '<S159>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Filter ICs/Internal IC - Filter'
 * '<S160>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/I Gain/Internal Parameters'
 * '<S161>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Ideal P Gain/Passthrough'
 * '<S162>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Ideal P Gain Fdbk/Disabled'
 * '<S163>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Integrator/Discrete'
 * '<S164>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Integrator ICs/Internal IC'
 * '<S165>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/N Copy/Disabled'
 * '<S166>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/N Gain/Internal Parameters'
 * '<S167>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/P Copy/Disabled'
 * '<S168>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Parallel P Gain/Internal Parameters'
 * '<S169>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Reset Signal/Disabled'
 * '<S170>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Saturation/Enabled'
 * '<S171>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Saturation Fdbk/Disabled'
 * '<S172>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Sum/Sum_PID'
 * '<S173>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Sum Fdbk/Disabled'
 * '<S174>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Tracking Mode/Disabled'
 * '<S175>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Tracking Mode Sum/Passthrough'
 * '<S176>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Tsamp - Integral/TsSignalSpecification'
 * '<S177>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/Tsamp - Ngain/Passthrough'
 * '<S178>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/postSat Signal/Forward_Path'
 * '<S179>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/preInt Signal/Internal PreInt'
 * '<S180>' : 'flightNav/Flight Controller/XY-to-reference-orientation/PID Controller1/preSat Signal/Forward_Path'
 * '<S181>' : 'flightNav/Flight Controller/Yaw/Wrap Angle'
 */
#endif                                 /* flightNav_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
