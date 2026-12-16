#ifndef CASE03_MOTOR_STARDELTA_H
#define CASE03_MOTOR_STARDELTA_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the Star-Delta Motor Starter FSM
 */

/**
 * @file case03_motor_stardelta.h
 * @requirement mapping: Case_Requirements.md -> Section #3 3-Phase Motor Start/Stop (Star-Delta)
 */
typedef enum {
    S_OFF,
    S_STAR,
    S_DWELL,
    S_DELTA
} MotorState_t;

/**
 * @brief I/O and Parameter structure for Case #3: 3-Phase Motor Start/Stop
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t StartBtn;
        plc_bool_t StopBtn;
        plc_bool_t Overload;
        plc_bool_t EStop; // NC: TRUE = Healthy
    } In;

    // Outputs
    struct {
        plc_bool_t MainCont;
        plc_bool_t StarCont;
        plc_bool_t DeltaCont;
    } Out;

    // Parameters
    struct {
        plc_time_t TStar;    // Duration in Star mode (ms)
        plc_time_t TDwell;   // Transition dwell time (ms)
    } Param;

    // Internal State
    struct {
        MotorState_t State;
        plc_time_t PhaseTimerStart;
    } S;

    cr_t cr;
} MotorStarDelta_t;

/**
 * @brief Cyclic execution function for the Motor Star-Delta Control
 * @param motor Pointer to the motor control instance data
 */
void case03_motor_stardelta_cyclic(MotorStarDelta_t *motor);
void case03_motor_stardelta_init(MotorStarDelta_t *motor);

#endif // CASE03_MOTOR_STARDELTA_H