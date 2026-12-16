#ifndef CASE13_CNC_TOOL_CHANGE_H
#define CASE13_CNC_TOOL_CHANGE_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the CNC Tool Change FSM
 */

/**
 * @file case13_cnc_tool_change.h
 * @requirement mapping: Case_Requirements.md -> Section #13 CNC Machine Tool Change
 */
typedef enum {
    S_IDLE,
    S_MOVING_TO_GRIP,
    S_GRABBING,
    S_RETURNING,
    S_FAULT
} ToolChangeState_t;

/**
 * @brief I/O and Parameter structure for Case #13: CNC Machine Tool Change
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t Home;      // At home position
        plc_bool_t Grip;      // At grip position
        plc_bool_t Unlock;    // Spindle unlocked
        plc_bool_t GripConf;   // Gripper confirmed closed
    } In;

    // Outputs
    struct {
        plc_bool_t Arm;       // Arm motor
        plc_bool_t Grip;      // Gripper actuator
    } Out;

    // Internal State
    struct {
        ToolChangeState_t State;
    } S;

    cr_t cr;
} CNCToolChange_t;

/**
 * @brief Cyclic execution function for the CNC Tool Change
 * @param cnc Pointer to the tool change instance data
 */
void case13_cnc_tool_change_cyclic(CNCToolChange_t *cnc);
void case13_cnc_tool_change_init(CNCToolChange_t *cnc);

#endif // CASE13_CNC_TOOL_CHANGE_H