/*
 * Academic License - for use in teaching, academic research, and meeting
 * course requirements at degree granting institutions only.  Not for
 * government, commercial, or other organizational use.
 *
 * File: flightLive.h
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

#ifndef flightLive_h_
#define flightLive_h_
#ifndef flightLive_COMMON_INCLUDES_
#define flightLive_COMMON_INCLUDES_
#include <stdbool.h>
#include <stdint.h>
#include "complex_types.h"
#endif                                 /* flightLive_COMMON_INCLUDES_ */

#include <string.h>

/* Macros for accessing real-time model data structure */
#ifndef rtmGetErrorStatus
#define rtmGetErrorStatus(rtm)         ((rtm)->errorStatus)
#endif

#ifndef rtmSetErrorStatus
#define rtmSetErrorStatus(rtm, val)    ((rtm)->errorStatus = (val))
#endif

/* Forward declaration for rtModel */
typedef struct tag_RTM_flightLive_T RT_MODEL_flightLive_T;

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
  float Integrator_DSTATE[2];          /* '<S219>/Integrator' */
  float Filter_DSTATE[2];              /* '<S214>/Filter' */
  float DiscreteTransferFcn_states[2]; /* '<S17>/Discrete Transfer Fcn' */
  float Integrator_DSTATE_n[2];        /* '<S111>/Integrator' */
  float Filter_DSTATE_o[2];            /* '<S106>/Filter' */
  float Memory_PreviousInput[3];       /* '<S2>/Memory' */
  float DiscreteTimeIntegrator_DSTATE; /* '<S19>/Discrete-Time Integrator' */
  float DiscreteTimeIntegrator_DSTATE_k;/* '<S18>/Discrete-Time Integrator' */
  bool z_not_empty;                    /* '<Root>/Linear KF' */
} DW_flightLive_T;

/* Invariant block signals (default storage) */
typedef struct {
  const float DataTypeConversion;      /* '<S2>/Data Type Conversion' */
  const float Gain1;                   /* '<S10>/Gain1' */
} ConstB_flightLive_T;

/* Constant parameters (default storage) */
typedef struct {
  /* Pooled Parameter (Expression: Micro)
   * Referenced by:
   *   '<Root>/Commands and monitor'
   *   '<Root>/Decode'
   *   '<Root>/Linear KF'
   */
  struct_IM2V5zh0z3rgbdlTKCKXtF pooled1;

  /* Computed Parameter: TorqueTotalThrustToThrustPerMot
   * Referenced by: '<S16>/TorqueTotalThrustToThrustPerMotor'
   */
  float TorqueTotalThrustToThrustPerMot[16];
} ConstP_flightLive_T;

/* Real-time Model Data Structure */
struct tag_RTM_flightLive_T {
  const char * volatile errorStatus;
  DW_flightLive_T *dwork;
};

extern const ConstB_flightLive_T flightLive_ConstB;/* constant block i/o */

/* Constant parameters (default storage) */
extern const ConstP_flightLive_T flightLive_ConstP;

/* Model entry point functions */
extern void flightLive_initialize(RT_MODEL_flightLive_T *const flightLive_M,
  double flightLive_U_input[20], double flightLive_Y_output[27]);
extern void flightLive_step(RT_MODEL_flightLive_T *const flightLive_M, double
  flightLive_U_input[20], double flightLive_Y_output[27]);
extern void flightLive_terminate(RT_MODEL_flightLive_T *const flightLive_M);

/*-
 * These blocks were eliminated from the model due to optimizations:
 *
 * Block '<S2>/Data Type Conversion1' : Unused code path elimination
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
 * '<Root>' : 'flightLive'
 * '<S1>'   : 'flightLive/Commands and monitor'
 * '<S2>'   : 'flightLive/Complementary attitude'
 * '<S3>'   : 'flightLive/Decode'
 * '<S4>'   : 'flightLive/Encode'
 * '<S5>'   : 'flightLive/Flight Controller'
 * '<S6>'   : 'flightLive/Linear KF'
 * '<S7>'   : 'flightLive/Complementary attitude/Compare To Constant'
 * '<S8>'   : 'flightLive/Complementary attitude/Compare To Constant1'
 * '<S9>'   : 'flightLive/Complementary attitude/If Action Subsystem'
 * '<S10>'  : 'flightLive/Complementary attitude/If Action Subsystem1'
 * '<S11>'  : 'flightLive/Complementary attitude/If Action Subsystem2'
 * '<S12>'  : 'flightLive/Complementary attitude/If Action Subsystem3'
 * '<S13>'  : 'flightLive/Complementary attitude/Wbe'
 * '<S14>'  : 'flightLive/Complementary attitude/Wbe/Create 3x3 Matrix'
 * '<S15>'  : 'flightLive/Flight Controller/Attitude'
 * '<S16>'  : 'flightLive/Flight Controller/ControlMixer'
 * '<S17>'  : 'flightLive/Flight Controller/XY-to-reference-orientation'
 * '<S18>'  : 'flightLive/Flight Controller/Yaw'
 * '<S19>'  : 'flightLive/Flight Controller/gravity feedforward//equilibrium thrust'
 * '<S20>'  : 'flightLive/Flight Controller/thrustsToMotorCommands'
 * '<S21>'  : 'flightLive/Flight Controller/Attitude/PID Controller'
 * '<S22>'  : 'flightLive/Flight Controller/Attitude/PID Controller1'
 * '<S23>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Anti-windup'
 * '<S24>'  : 'flightLive/Flight Controller/Attitude/PID Controller/D Gain'
 * '<S25>'  : 'flightLive/Flight Controller/Attitude/PID Controller/External Derivative'
 * '<S26>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Filter'
 * '<S27>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Filter ICs'
 * '<S28>'  : 'flightLive/Flight Controller/Attitude/PID Controller/I Gain'
 * '<S29>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Ideal P Gain'
 * '<S30>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Ideal P Gain Fdbk'
 * '<S31>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Integrator'
 * '<S32>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Integrator ICs'
 * '<S33>'  : 'flightLive/Flight Controller/Attitude/PID Controller/N Copy'
 * '<S34>'  : 'flightLive/Flight Controller/Attitude/PID Controller/N Gain'
 * '<S35>'  : 'flightLive/Flight Controller/Attitude/PID Controller/P Copy'
 * '<S36>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Parallel P Gain'
 * '<S37>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Reset Signal'
 * '<S38>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Saturation'
 * '<S39>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Saturation Fdbk'
 * '<S40>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Sum'
 * '<S41>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Sum Fdbk'
 * '<S42>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Tracking Mode'
 * '<S43>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Tracking Mode Sum'
 * '<S44>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Tsamp - Integral'
 * '<S45>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Tsamp - Ngain'
 * '<S46>'  : 'flightLive/Flight Controller/Attitude/PID Controller/postSat Signal'
 * '<S47>'  : 'flightLive/Flight Controller/Attitude/PID Controller/preInt Signal'
 * '<S48>'  : 'flightLive/Flight Controller/Attitude/PID Controller/preSat Signal'
 * '<S49>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Anti-windup/Disabled'
 * '<S50>'  : 'flightLive/Flight Controller/Attitude/PID Controller/D Gain/Disabled'
 * '<S51>'  : 'flightLive/Flight Controller/Attitude/PID Controller/External Derivative/Disabled'
 * '<S52>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Filter/Disabled'
 * '<S53>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Filter ICs/Disabled'
 * '<S54>'  : 'flightLive/Flight Controller/Attitude/PID Controller/I Gain/Disabled'
 * '<S55>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Ideal P Gain/Passthrough'
 * '<S56>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Ideal P Gain Fdbk/Disabled'
 * '<S57>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Integrator/Disabled'
 * '<S58>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Integrator ICs/Disabled'
 * '<S59>'  : 'flightLive/Flight Controller/Attitude/PID Controller/N Copy/Disabled wSignal Specification'
 * '<S60>'  : 'flightLive/Flight Controller/Attitude/PID Controller/N Gain/Disabled'
 * '<S61>'  : 'flightLive/Flight Controller/Attitude/PID Controller/P Copy/Disabled'
 * '<S62>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Parallel P Gain/Internal Parameters'
 * '<S63>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Reset Signal/Disabled'
 * '<S64>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Saturation/Passthrough'
 * '<S65>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Saturation Fdbk/Disabled'
 * '<S66>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Sum/Passthrough_P'
 * '<S67>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Sum Fdbk/Disabled'
 * '<S68>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Tracking Mode/Disabled'
 * '<S69>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Tracking Mode Sum/Passthrough'
 * '<S70>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Tsamp - Integral/TsSignalSpecification'
 * '<S71>'  : 'flightLive/Flight Controller/Attitude/PID Controller/Tsamp - Ngain/Passthrough'
 * '<S72>'  : 'flightLive/Flight Controller/Attitude/PID Controller/postSat Signal/Forward_Path'
 * '<S73>'  : 'flightLive/Flight Controller/Attitude/PID Controller/preInt Signal/Internal PreInt'
 * '<S74>'  : 'flightLive/Flight Controller/Attitude/PID Controller/preSat Signal/Forward_Path'
 * '<S75>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Anti-windup'
 * '<S76>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/D Gain'
 * '<S77>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/External Derivative'
 * '<S78>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Filter'
 * '<S79>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Filter ICs'
 * '<S80>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/I Gain'
 * '<S81>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Ideal P Gain'
 * '<S82>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Ideal P Gain Fdbk'
 * '<S83>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Integrator'
 * '<S84>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Integrator ICs'
 * '<S85>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/N Copy'
 * '<S86>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/N Gain'
 * '<S87>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/P Copy'
 * '<S88>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Parallel P Gain'
 * '<S89>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Reset Signal'
 * '<S90>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Saturation'
 * '<S91>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Saturation Fdbk'
 * '<S92>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Sum'
 * '<S93>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Sum Fdbk'
 * '<S94>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Tracking Mode'
 * '<S95>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Tracking Mode Sum'
 * '<S96>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Tsamp - Integral'
 * '<S97>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/Tsamp - Ngain'
 * '<S98>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/postSat Signal'
 * '<S99>'  : 'flightLive/Flight Controller/Attitude/PID Controller1/preInt Signal'
 * '<S100>' : 'flightLive/Flight Controller/Attitude/PID Controller1/preSat Signal'
 * '<S101>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Anti-windup/Disc. Clamping Parallel'
 * '<S102>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Anti-windup/Disc. Clamping Parallel/Dead Zone'
 * '<S103>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Anti-windup/Disc. Clamping Parallel/Dead Zone/Enabled'
 * '<S104>' : 'flightLive/Flight Controller/Attitude/PID Controller1/D Gain/Internal Parameters'
 * '<S105>' : 'flightLive/Flight Controller/Attitude/PID Controller1/External Derivative/Error'
 * '<S106>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Filter/Disc. Forward Euler Filter'
 * '<S107>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Filter ICs/Internal IC - Filter'
 * '<S108>' : 'flightLive/Flight Controller/Attitude/PID Controller1/I Gain/Internal Parameters'
 * '<S109>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Ideal P Gain/Passthrough'
 * '<S110>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Ideal P Gain Fdbk/Disabled'
 * '<S111>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Integrator/Discrete'
 * '<S112>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Integrator ICs/Internal IC'
 * '<S113>' : 'flightLive/Flight Controller/Attitude/PID Controller1/N Copy/Disabled'
 * '<S114>' : 'flightLive/Flight Controller/Attitude/PID Controller1/N Gain/Internal Parameters'
 * '<S115>' : 'flightLive/Flight Controller/Attitude/PID Controller1/P Copy/Disabled'
 * '<S116>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Parallel P Gain/Internal Parameters'
 * '<S117>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Reset Signal/Disabled'
 * '<S118>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Saturation/Enabled'
 * '<S119>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Saturation Fdbk/Disabled'
 * '<S120>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Sum/Sum_PID'
 * '<S121>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Sum Fdbk/Disabled'
 * '<S122>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Tracking Mode/Disabled'
 * '<S123>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Tracking Mode Sum/Passthrough'
 * '<S124>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Tsamp - Integral/TsSignalSpecification'
 * '<S125>' : 'flightLive/Flight Controller/Attitude/PID Controller1/Tsamp - Ngain/Passthrough'
 * '<S126>' : 'flightLive/Flight Controller/Attitude/PID Controller1/postSat Signal/Forward_Path'
 * '<S127>' : 'flightLive/Flight Controller/Attitude/PID Controller1/preInt Signal/Internal PreInt'
 * '<S128>' : 'flightLive/Flight Controller/Attitude/PID Controller1/preSat Signal/Forward_Path'
 * '<S129>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller'
 * '<S130>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1'
 * '<S131>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Anti-windup'
 * '<S132>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/D Gain'
 * '<S133>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/External Derivative'
 * '<S134>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Filter'
 * '<S135>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Filter ICs'
 * '<S136>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/I Gain'
 * '<S137>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Ideal P Gain'
 * '<S138>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Ideal P Gain Fdbk'
 * '<S139>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Integrator'
 * '<S140>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Integrator ICs'
 * '<S141>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/N Copy'
 * '<S142>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/N Gain'
 * '<S143>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/P Copy'
 * '<S144>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Parallel P Gain'
 * '<S145>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Reset Signal'
 * '<S146>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Saturation'
 * '<S147>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Saturation Fdbk'
 * '<S148>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Sum'
 * '<S149>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Sum Fdbk'
 * '<S150>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Tracking Mode'
 * '<S151>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Tracking Mode Sum'
 * '<S152>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Tsamp - Integral'
 * '<S153>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Tsamp - Ngain'
 * '<S154>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/postSat Signal'
 * '<S155>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/preInt Signal'
 * '<S156>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/preSat Signal'
 * '<S157>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Anti-windup/Disabled'
 * '<S158>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/D Gain/Disabled'
 * '<S159>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/External Derivative/Disabled'
 * '<S160>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Filter/Disabled'
 * '<S161>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Filter ICs/Disabled'
 * '<S162>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/I Gain/Disabled'
 * '<S163>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Ideal P Gain/Passthrough'
 * '<S164>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Ideal P Gain Fdbk/Disabled'
 * '<S165>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Integrator/Disabled'
 * '<S166>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Integrator ICs/Disabled'
 * '<S167>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/N Copy/Disabled wSignal Specification'
 * '<S168>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/N Gain/Disabled'
 * '<S169>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/P Copy/Disabled'
 * '<S170>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Parallel P Gain/Internal Parameters'
 * '<S171>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Reset Signal/Disabled'
 * '<S172>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Saturation/Passthrough'
 * '<S173>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Saturation Fdbk/Disabled'
 * '<S174>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Sum/Passthrough_P'
 * '<S175>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Sum Fdbk/Disabled'
 * '<S176>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Tracking Mode/Disabled'
 * '<S177>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Tracking Mode Sum/Passthrough'
 * '<S178>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Tsamp - Integral/TsSignalSpecification'
 * '<S179>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/Tsamp - Ngain/Passthrough'
 * '<S180>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/postSat Signal/Forward_Path'
 * '<S181>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/preInt Signal/Internal PreInt'
 * '<S182>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller/preSat Signal/Forward_Path'
 * '<S183>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Anti-windup'
 * '<S184>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/D Gain'
 * '<S185>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/External Derivative'
 * '<S186>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Filter'
 * '<S187>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Filter ICs'
 * '<S188>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/I Gain'
 * '<S189>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Ideal P Gain'
 * '<S190>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Ideal P Gain Fdbk'
 * '<S191>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Integrator'
 * '<S192>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Integrator ICs'
 * '<S193>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/N Copy'
 * '<S194>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/N Gain'
 * '<S195>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/P Copy'
 * '<S196>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Parallel P Gain'
 * '<S197>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Reset Signal'
 * '<S198>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Saturation'
 * '<S199>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Saturation Fdbk'
 * '<S200>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Sum'
 * '<S201>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Sum Fdbk'
 * '<S202>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Tracking Mode'
 * '<S203>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Tracking Mode Sum'
 * '<S204>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Tsamp - Integral'
 * '<S205>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Tsamp - Ngain'
 * '<S206>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/postSat Signal'
 * '<S207>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/preInt Signal'
 * '<S208>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/preSat Signal'
 * '<S209>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Anti-windup/Disc. Clamping Parallel'
 * '<S210>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Anti-windup/Disc. Clamping Parallel/Dead Zone'
 * '<S211>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Anti-windup/Disc. Clamping Parallel/Dead Zone/Enabled'
 * '<S212>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/D Gain/Internal Parameters'
 * '<S213>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/External Derivative/Error'
 * '<S214>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Filter/Disc. Forward Euler Filter'
 * '<S215>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Filter ICs/Internal IC - Filter'
 * '<S216>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/I Gain/Internal Parameters'
 * '<S217>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Ideal P Gain/Passthrough'
 * '<S218>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Ideal P Gain Fdbk/Disabled'
 * '<S219>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Integrator/Discrete'
 * '<S220>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Integrator ICs/Internal IC'
 * '<S221>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/N Copy/Disabled'
 * '<S222>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/N Gain/Internal Parameters'
 * '<S223>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/P Copy/Disabled'
 * '<S224>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Parallel P Gain/Internal Parameters'
 * '<S225>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Reset Signal/Disabled'
 * '<S226>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Saturation/Enabled'
 * '<S227>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Saturation Fdbk/Disabled'
 * '<S228>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Sum/Sum_PID'
 * '<S229>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Sum Fdbk/Disabled'
 * '<S230>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Tracking Mode/Disabled'
 * '<S231>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Tracking Mode Sum/Passthrough'
 * '<S232>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Tsamp - Integral/TsSignalSpecification'
 * '<S233>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/Tsamp - Ngain/Passthrough'
 * '<S234>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/postSat Signal/Forward_Path'
 * '<S235>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/preInt Signal/Internal PreInt'
 * '<S236>' : 'flightLive/Flight Controller/XY-to-reference-orientation/PID Controller1/preSat Signal/Forward_Path'
 * '<S237>' : 'flightLive/Flight Controller/Yaw/Wrap Angle'
 */
#endif                                 /* flightLive_h_ */

/*
 * File trailer for generated code.
 *
 * [EOF]
 */
