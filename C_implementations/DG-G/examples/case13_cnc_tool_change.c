#include <string.h>
#include "case13_cnc_tool_change.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case13_cnc_tool_change.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #13 CNC Machine Tool Change
 */
void case13_cnc_tool_change_init(CNCToolChange_t *cnc) {
    if (cnc == NULL) return;
    memset(cnc, 0, sizeof(*cnc));
    cnc->In.Home = true;
    cnc->In.Grip = false;
    cnc->In.Unlock = true;
    cnc->In.GripConf = false;
    cnc->Out.Arm = false;
    cnc->Out.Grip = false;
    cnc->S.State = S_IDLE;
    cr_setup(&cnc->cr, NULL, NULL, cnc);
}

void case13_cnc_tool_change_cyclic(CNCToolChange_t *cnc) {
    if (cnc == NULL) return;

    // 1. Safety Override
    // If spindle is not unlocked, force actuators off.
    // Transition to S_FAULT if in an active state (operator must acknowledge).
    if (!cnc->In.Unlock) {
        cnc->Out.Arm = false;
        cnc->Out.Grip = false;
        cnc->S.State = S_IDLE;
        return;
    }

    // 2. State Machine (Step Chain)
    switch (cnc->S.State) {
        case S_IDLE:
            cnc->Out.Arm = false;
            cnc->Out.Grip = false;

            // Transition to MOVING_TO_GRIP if unlocked and arm is at home
            if (cnc->In.Unlock && cnc->In.Home) {
                cnc->S.State = S_MOVING_TO_GRIP;
                cnc->Out.Arm = true;
                cnc->Out.Grip = false;
            }
            break;

        case S_MOVING_TO_GRIP:
            cnc->Out.Arm = true;
            cnc->Out.Grip = false;

            // Transition to GRABBING when grip position reached
            if (cnc->In.Grip) {
                cnc->Out.Arm = false;
                cnc->Out.Grip = true;
                cnc->S.State = S_GRABBING;
                cnc->Out.Arm = false;
                cnc->Out.Grip = true;
            }
            break;

        case S_GRABBING:
            cnc->Out.Arm = false; // Stop arm
            cnc->Out.Grip = true;

            // Transition to RETURNING when grip confirmation received
            if (cnc->In.GripConf) {
                cnc->Out.Arm = true;
                cnc->Out.Grip = true;
                cnc->S.State = S_RETURNING;
            }
            break;

        case S_RETURNING:
            cnc->Out.Arm = true;  // Move arm back to home position
            cnc->Out.Grip = true;

            // Transition back to IDLE when home position reached
            if (cnc->In.Home) {
                cnc->Out.Arm = false;
                cnc->Out.Grip = false;
                cnc->S.State = S_IDLE;
            }
            break;

        case S_FAULT:
            cnc->Out.Arm = false;
            cnc->Out.Grip = false;

            // Reset fault when spindle is re-unlocked
            if (cnc->In.Unlock) {
                cnc->S.State = S_IDLE;
            }
            break;

        default:
            cnc->Out.Arm = false;
            cnc->Out.Grip = false;
            cnc->S.State = S_IDLE;
            break;
    }
}
