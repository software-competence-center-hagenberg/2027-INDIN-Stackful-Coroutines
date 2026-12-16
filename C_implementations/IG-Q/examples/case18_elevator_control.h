#ifndef CASE18_ELEVATOR_CONTROL_H
#define CASE18_ELEVATOR_CONTROL_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the Elevator Control FSM
 */

/**
 * @file case18_elevator_control.h
 * @requirement mapping: Case_Requirements.md -> Section #18 Elevator Control
 */
typedef enum {
    S_IDLE,
    S_MOVING,
    S_STOPPING
} ElevatorState_t;

/**
 * @brief I/O and Parameter structure for Case #18: Elevator Control
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t Call[5];    // Call buttons for 5 floors
        plc_bool_t Floor[5];   // Floor sensors for 5 floors
        plc_bool_t Door;       // Door closed (NC: TRUE = Closed/Healthy)
    } In;

    // Outputs
    struct {
        plc_bool_t Up;         // Motor Up
        plc_bool_t Down;       // Motor Down
        plc_bool_t DoorOpen;   // Door actuator
    } Out;

    // Parameters
    struct {
        plc_time_t DoorTimeout;  // Max time in STOPPING before returning to IDLE (ms)
    } Param;

    // Internal State
    struct {
        plc_int_t CurrentFloor;  // Current floor index (0-4)
        plc_int_t TargetFloor;   // Target floor index (0-4)
        ElevatorState_t State;
        plc_time_t DoorTimerStart; // Timer for door-closed wait
        plc_bool_t CallPending[5]; // Captured call buttons (internal, preserves read-only In)
    } S;

    cr_t cr;
} ElevatorControl_t;

/**
 * @brief Cyclic execution function for the Elevator Control
 * @param elevator Pointer to the elevator control instance data
 */
void case18_elevator_control_cyclic(ElevatorControl_t *elevator);

/**
 * @brief Initialize Elevator Control instance with default parameters
 * @param elevator Pointer to the elevator control instance data
 */
void case18_elevator_control_init(ElevatorControl_t *elevator);

#endif // CASE18_ELEVATOR_CONTROL_H