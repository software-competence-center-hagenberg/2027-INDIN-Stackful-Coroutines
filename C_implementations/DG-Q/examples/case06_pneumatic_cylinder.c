/**
 * @file case06_pneumatic_cylinder.c
 * @brief Pneumatic Cylinder Control — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #6
 */

#include "case06_pneumatic_cylinder.h"
#include "../common/plc_utils.h"

void case06_pneumatic_cylinder_init(PneumaticCylinder_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.LimRet = true;
    inst->In.LimMid = false;
    inst->In.LimExt = false;
    inst->In.CmdExt = false;
    inst->In.CmdRet = false;

    inst->Out.SolExt = false;
    inst->Out.SolRet = false;

    inst->Param.TTimeout = 10000;

    inst->S.State = S_IDLE;
    inst->S.T_Move = 0;
}

void case06_pneumatic_cylinder_cyclic(PneumaticCylinder_t *inst) {
    if (!inst) return;

    switch (inst->S.State) {
        case S_IDLE:
            inst->Out.SolExt = false;
            inst->Out.SolRet = false;
            inst->S.T_Move = 0;

            /* IDLE + CmdExt → EXTENDING (only if not already at extended limit) */
            if (inst->In.CmdExt && !inst->In.LimExt) {
                inst->Out.SolExt = true;
                inst->S.State = S_EXTENDING;
                inst->S.T_Move = get_current_time();
                break;
            }

            /* IDLE + CmdRet → RETRACTING (only if not already at retracted limit) */
            if (inst->In.CmdRet && !inst->In.LimRet) {
                inst->Out.SolRet = true;
                inst->S.State = S_RETRACTING;
                inst->S.T_Move = get_current_time();
            }
            break;

        case S_EXTENDING:
            inst->Out.SolExt = true;
            inst->Out.SolRet = false;

            /* EXTENDING + LimExt → IDLE */
            if (inst->In.LimExt) {
                inst->Out.SolExt = false;
                inst->S.State = S_IDLE;
                inst->S.T_Move = 0;
                break;
            }

            /* Timeout fault */
            if (plc_timer_expired(inst->S.T_Move, inst->Param.TTimeout)) {
                inst->Out.SolExt = false;
                inst->Out.SolRet = false;
                inst->S.State = S_FAULT;
                inst->S.T_Move = 0;
            }
            break;

        case S_RETRACTING:
            inst->Out.SolExt = false;
            inst->Out.SolRet = true;

            /* RETRACTING + LimRet → IDLE */
            if (inst->In.LimRet) {
                inst->Out.SolRet = false;
                inst->S.State = S_IDLE;
                inst->S.T_Move = 0;
                break;
            }

            /* Timeout fault */
            if (plc_timer_expired(inst->S.T_Move, inst->Param.TTimeout)) {
                inst->Out.SolExt = false;
                inst->Out.SolRet = false;
                inst->S.State = S_FAULT;
                inst->S.T_Move = 0;
            }
            break;

        case S_FAULT:
            inst->Out.SolExt = false;
            inst->Out.SolRet = false;
            inst->S.T_Move = 0;

            /* Reset: return to IDLE when no command active */
            if (!inst->In.CmdExt && !inst->In.CmdRet) {
                inst->S.State = S_IDLE;
            }
            break;

        default:
            inst->Out.SolExt = false;
            inst->Out.SolRet = false;
            inst->S.State = S_IDLE;
            inst->S.T_Move = 0;
            break;
    }
}
