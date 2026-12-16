/**
 * @file case13_cnc_tool_change.h
 * @brief CNC Machine Tool Change — Positional sequencing
 * @requirement mapping: Case_Requirements.md -> Section #13
 */

#ifndef CASE13_CNC_TOOL_CHANGE_H
#define CASE13_CNC_TOOL_CHANGE_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for CNC tool change */
typedef enum {
    S_IDLE = 0,
    S_MOVING_TO_GRIP,
    S_GRABBING,
    S_RETURNING,
    S_FAULT
} CncToolChangeState_t;

/** Instance structure for Case 13: CNC Machine Tool Change */
typedef struct {
    struct {
        plc_bool_t Home;
        plc_bool_t Grip;
        plc_bool_t Unlock;
        plc_bool_t GripConf;
    } In;

    struct {
        plc_bool_t Arm;
        plc_bool_t Grip;
    } Out;

    struct {
        plc_real_t Reserved;  /* placeholder — no tunable parameters */
    } Param;

    struct {
        CncToolChangeState_t State;
    } S;

    cr_t cr;  /* MUST be last */
} CncToolChange_t;

/**
 * @brief Initialize the CNC tool change controller.
 */
void case13_cnc_tool_change_init(CncToolChange_t *inst);

/**
 * @brief Execute one cyclic scan of the CNC tool change controller.
 */
void case13_cnc_tool_change_cyclic(CncToolChange_t *inst);

#endif /* CASE13_CNC_TOOL_CHANGE_H */
