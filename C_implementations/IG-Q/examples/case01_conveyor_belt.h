#ifndef CASE01_CONVEYOR_BELT_H
#define CASE01_CONVEYOR_BELT_H

/**
 * @file case01_conveyor_belt.h
 * @brief Interface for Conveyor Belt Control
 * @requirement mapping: Case_Requirements.md -> Section #1 Conveyor Belt Control
 */

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the Conveyor Belt Control FSM
 */
typedef enum {
    S_IDLE,
    S_RUNNING,
    S_FAULT
} ConveyorState_t;

/**
 * @brief I/O and Parameter structure for Case #1
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t StartBtn;
        plc_bool_t StopBtn;
        plc_bool_t JamSensor;
        plc_bool_t EStop; // NC: TRUE = Healthy
    } In;

    // Outputs
    struct {
        plc_bool_t ConveyorMotor;
        plc_bool_t FaultLamp;
    } Out;

    // Parameters
    struct {
        plc_time_t JamTimeout;
    } Param;

    // Internal State
    struct {
        ConveyorState_t State;
        plc_time_t JamTimerStart;
    } S;

    cr_t cr;
} ConveyorBelt_t;

/**
 * @brief Cyclic execution function for the Conveyor Belt Control
 * @param belt Pointer to the conveyor belt instance data
 */
void case01_conveyor_belt_cyclic(ConveyorBelt_t *belt);
void case01_conveyor_belt_init(ConveyorBelt_t *belt);

#endif // CASE01_CONVEYOR_BELT_H