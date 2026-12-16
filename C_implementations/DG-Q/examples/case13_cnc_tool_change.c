/**
 * @file case13_cnc_tool_change.c
 * @brief CNC Machine Tool Change — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #13
 */

#include "case13_cnc_tool_change.h"
#include "../common/plc_utils.h"

void case13_cnc_tool_change_init(CncToolChange_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.Home = true;
    inst->In.Grip = false;
    inst->In.Unlock = true;
    inst->In.GripConf = false;

    inst->Out.Arm = false;
    inst->Out.Grip = false;

    inst->S.State = S_IDLE;
}

void case13_cnc_tool_change_cyclic(CncToolChange_t *inst) {
    if (!inst) return;

    /* Safety interlock: spindle must be unlocked */
    if (!inst->In.Unlock) {
        inst->Out.Arm = false;
        inst->Out.Grip = false;
        inst->S.State = S_IDLE;
        return;
    }

    switch (inst->S.State) {
        case S_IDLE:
            inst->Out.Arm = false;
            inst->Out.Grip = false;

            if (inst->In.Unlock) {
                inst->Out.Arm = true;
                inst->S.State = S_MOVING_TO_GRIP;
            }
            break;

        case S_MOVING_TO_GRIP:
            inst->Out.Arm = true;
            inst->Out.Grip = false;

            if (inst->In.Grip) {
                inst->Out.Grip = true;
                inst->S.State = S_GRABBING;
            }
            break;

        case S_GRABBING:
            inst->Out.Arm = true;
            inst->Out.Grip = true;

            if (inst->In.GripConf) {
                inst->Out.Arm = false;
                inst->S.State = S_RETURNING;
            }
            break;

        case S_RETURNING:
            inst->Out.Arm = false;
            inst->Out.Grip = true;

            if (inst->In.Home) {
                inst->Out.Grip = false;
                inst->S.State = S_IDLE;
            }
            break;

        case S_FAULT:
            inst->Out.Arm = false;
            inst->Out.Grip = false;

            if (inst->In.Unlock) {
                inst->S.State = S_IDLE;
            }
            break;

        default:
            inst->Out.Arm = false;
            inst->Out.Grip = false;
            inst->S.State = S_IDLE;
            break;
    }
}
