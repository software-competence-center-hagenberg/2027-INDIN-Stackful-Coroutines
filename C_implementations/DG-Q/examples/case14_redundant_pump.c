/**
 * @file case14_redundant_pump.c
 * @brief Redundant Pump Control — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #14
 */

#include "case14_redundant_pump.h"
#include "../common/plc_utils.h"

void case14_redundant_pump_init(RedundantPump_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.Press = 0.0f;
    inst->In.P1_Fault = false;
    inst->In.P2_Fault = false;

    inst->Out.P1 = false;
    inst->Out.P2 = false;

    inst->Param.Threshold = 2.0f;

    inst->S.State = S_IDLE;
    inst->S.LeadPump = 1;
    inst->S.PrevNeedPump = false;
}

void case14_redundant_pump_cyclic(RedundantPump_t *inst) {
    if (!inst) return;

    /* No safety interlock for this case */

    switch (inst->S.State) {
        case S_IDLE: {
            plc_bool_t need_pump = (inst->In.Press < inst->Param.Threshold);

            if (need_pump) {
                if (inst->S.LeadPump == 1) {
                    inst->Out.P1 = !inst->In.P1_Fault;
                    inst->Out.P2 = (inst->In.P1_Fault && !inst->In.P2_Fault);
                } else {
                    inst->Out.P2 = !inst->In.P2_Fault;
                    inst->Out.P1 = (inst->In.P2_Fault && !inst->In.P1_Fault);
                }
            } else {
                inst->Out.P1 = false;
                inst->Out.P2 = false;
            }

            /* Rotation: toggle LeadPump on NeedPump falling edge */
            if (inst->S.PrevNeedPump && !need_pump) {
                inst->S.LeadPump = (inst->S.LeadPump == 1) ? 2 : 1;
            }
            inst->S.PrevNeedPump = need_pump;
            break;
        }

        default:
            inst->Out.P1 = false;
            inst->Out.P2 = false;
            inst->S.State = S_IDLE;
            break;
    }
}
