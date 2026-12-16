/**
 * @file case01_conveyor_belt.h
 * @brief Conveyor Belt Control — Latching control with jam watchdog
 * @requirement mapping: Case_Requirements.md -> Section #1
 */

#ifndef CASE01_CONVEYOR_BELT_H
#define CASE01_CONVEYOR_BELT_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for conveyor belt */
typedef enum {
    S_IDLE = 0,
    S_RUNNING,
    S_FAULT
} ConveyorBeltState_t;

/** Instance structure for Case 01: Conveyor Belt Control */
typedef struct {
    struct {
        plc_bool_t StartBtn;
        plc_bool_t StopBtn;
        plc_bool_t JamSensor;
        plc_bool_t EStop;
    } In;

    struct {
        plc_bool_t ConveyorMotor;
        plc_bool_t FaultLamp;
    } Out;

    struct {
        plc_time_t JamTimeout;
    } Param;

    struct {
        ConveyorBeltState_t State;
        plc_time_t T_Jam;
    } S;

    cr_t cr;  /* MUST be last */
} ConveyorBelt_t;

/**
 * @brief Initialize the conveyor belt controller.
 */
void case01_conveyor_belt_init(ConveyorBelt_t *inst);

/**
 * @brief Execute one cyclic scan of the conveyor belt controller.
 */
void case01_conveyor_belt_cyclic(ConveyorBelt_t *inst);

#endif /* CASE01_CONVEYOR_BELT_H */
