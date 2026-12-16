/** @file case01_conveyor_belt.h
 *  @brief Conveyor belt interface.
 *  @requirement mapping: Case_Requirements.md -> Section #1
 */
#ifndef CASE01_CONVEYOR_BELT_H
#define CASE01_CONVEYOR_BELT_H
#include "../common/plc_types.h"
#include "../common/cr.h"
typedef enum { S_IDLE, S_RUNNING, S_FAULT } ConveyorState_t;
typedef struct {
    struct { plc_bool_t StartBtn, StopBtn, JamSensor, EStop; } In;
    struct { plc_bool_t ConveyorMotor, FaultLamp; } Out;
    struct { plc_time_t JamTimeout; } Param;
    struct {
        ConveyorState_t State;
        plc_time_t JamTimerStart;
        plc_bool_t JamTimerActive;
    } S;
    cr_t cr;
} ConveyorBelt_t;
void case01_conveyor_belt_init(ConveyorBelt_t *belt);
void case01_conveyor_belt_cyclic(ConveyorBelt_t *belt);
#endif
