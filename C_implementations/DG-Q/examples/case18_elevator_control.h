/**
 * @file case18_elevator_control.h
 * @brief Elevator Control — Floor scheduling and door management
 * @requirement mapping: Case_Requirements.md -> Section #18
 */

#ifndef CASE18_ELEVATOR_CONTROL_H
#define CASE18_ELEVATOR_CONTROL_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** Number of floors */
#define FLOOR_COUNT 5

/** FSM states for elevator control */
typedef enum {
    S_IDLE = 0,
    S_MOVING,
    S_STOPPING
} ElevatorControlState_t;

/** Instance structure for Case 18: Elevator Control */
typedef struct {
    struct {
        plc_bool_t Call[FLOOR_COUNT];
        plc_bool_t Floor[FLOOR_COUNT];
        plc_bool_t Door;  /* NC: true = closed */
    } In;

    struct {
        plc_bool_t Up;
        plc_bool_t Down;
        plc_bool_t DoorOpen;
    } Out;

    struct {
        plc_real_t Reserved;  /* placeholder — no tunable parameters */
    } Param;

    struct {
        ElevatorControlState_t State;
        plc_int_t CurrentFloor;
        plc_int_t TargetFloor;
    } S;

    cr_t cr;  /* MUST be last */
} ElevatorControl_t;

/**
 * @brief Initialize the elevator controller.
 */
void case18_elevator_control_init(ElevatorControl_t *inst);

/**
 * @brief Execute one cyclic scan of the elevator controller.
 */
void case18_elevator_control_cyclic(ElevatorControl_t *inst);

#endif /* CASE18_ELEVATOR_CONTROL_H */
