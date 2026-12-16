/**
 * @file case21_agv_docking.c
 * @brief AGV Docking Control — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #21
 */

#include "case21_agv_docking.h"
#include "../common/plc_utils.h"

void case21_agv_docking_init(AgvDocking_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.Approach = false;
    inst->In.Docked = false;
    inst->In.Contact = false;

    inst->Out.Clamp = false;
    inst->Out.Charge = false;
    inst->Out.SlowDown = false;

    inst->S.State = S_IDLE;
    inst->S.ApproachActive = false;
}

void case21_agv_docking_cyclic(AgvDocking_t *inst) {
    if (!inst) return;

    /* Safety interlock: not docked → reset to IDLE */
    if (!inst->In.Docked) {
        inst->Out.Clamp = false;
        inst->Out.Charge = false;
        inst->Out.SlowDown = false;
        inst->S.State = S_IDLE;
        return;
    }

    switch (inst->S.State) {
        case S_IDLE:
            inst->Out.Clamp = false;
            inst->Out.Charge = false;
            inst->Out.SlowDown = false;

            if (inst->In.Approach) {
                inst->Out.SlowDown = true;
                inst->S.State = S_APPROACH;
            }
            break;

        case S_APPROACH:
            inst->Out.SlowDown = true;
            inst->Out.Clamp = false;
            inst->Out.Charge = false;

            if (inst->In.Docked) {
                inst->Out.SlowDown = false;
                inst->Out.Clamp = true;
                inst->S.State = S_LOCKING;
            }
            break;

        case S_LOCKING:
            inst->Out.Clamp = true;
            inst->Out.SlowDown = false;
            inst->Out.Charge = false;

            if (inst->In.Contact) {
                inst->Out.Charge = true;
                inst->S.State = S_CHARGING;
            }
            break;

        case S_CHARGING:
            inst->Out.Clamp = true;
            inst->Out.Charge = true;
            inst->Out.SlowDown = false;
            break;

        default:
            inst->Out.Clamp = false;
            inst->Out.Charge = false;
            inst->Out.SlowDown = false;
            inst->S.State = S_IDLE;
            break;
    }
}
