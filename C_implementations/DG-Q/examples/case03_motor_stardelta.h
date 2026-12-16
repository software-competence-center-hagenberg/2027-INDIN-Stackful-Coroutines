/**
 * @file case03_motor_stardelta.h
 * @brief Motor Star-Delta Starter — Reduced-voltage motor start
 * @requirement mapping: Case_Requirements.md -> Section #3
 */

#ifndef CASE03_MOTOR_STARDelta_H
#define CASE03_MOTOR_STARDelta_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for motor star-delta starter */
typedef enum {
    S_OFF = 0,
    S_STAR,
    S_DWELL,
    S_DELTA
} MotorStarDeltaState_t;

/** Instance structure for Case 03: Motor Star-Delta */
typedef struct {
    struct {
        plc_bool_t StartBtn;
        plc_bool_t StopBtn;
        plc_bool_t Overload;
        plc_bool_t EStop;
    } In;

    struct {
        plc_bool_t MainCont;
        plc_bool_t StarCont;
        plc_bool_t DeltaCont;
    } Out;

    struct {
        plc_time_t TStar;   /* Star phase duration (ms) */
        plc_time_t TDwell;  /* Dwell (transition) duration (ms) */
    } Param;

    struct {
        MotorStarDeltaState_t State;
        plc_time_t T_Phase;  /* Phase start timestamp */
    } S;

    cr_t cr;  /* MUST be last */
} MotorStarDelta_t;

/**
 * @brief Initialize the motor star-delta starter.
 */
void case03_motor_stardelta_init(MotorStarDelta_t *inst);

/**
 * @brief Execute one cyclic scan of the motor star-delta starter.
 */
void case03_motor_stardelta_cyclic(MotorStarDelta_t *inst);

#endif /* CASE03_MOTOR_STARDelta_H */
