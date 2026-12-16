/**
 * @file case15_escalator_control.c
 * @brief Escalator Control — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #15
 */

#include "case15_escalator_control.h"
#include "../common/plc_utils.h"

void case15_escalator_control_init(EscalatorControl_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.Load = false;
    inst->In.EStop = true;
    inst->In.Dir = false;

    inst->Out.Motor = false;
    inst->Out.Brake = false;

    inst->Param.BrakeDelay = 100;

    inst->S.State = S_IDLE;
    inst->S.T_BrakeDelay = 0;
}

void case15_escalator_control_cyclic(EscalatorControl_t *inst) {
    if (!inst) return;

    /* Safety interlock: E-Stop */
    if (!inst->In.EStop) {
        inst->Out.Motor = false;
        inst->Out.Brake = false;
        inst->S.T_BrakeDelay = 0;
        return;
    }

    switch (inst->S.State) {
        case S_IDLE: {
            /* Run: If EStop==T AND Dir==T → Brake=T */
            if (inst->In.EStop && inst->In.Dir) {
                if (!inst->Out.Brake) {
                    /* Brake just engaged — start the delay timer */
                    inst->S.T_BrakeDelay = get_current_time();
                }
                inst->Out.Brake = true;
            } else {
                inst->Out.Brake = false;
                inst->S.T_BrakeDelay = 0;
            }

            /* Motor Start: If Brake==T AND T_BrakeDelay>=100ms → Motor=T */
            if (inst->Out.Brake && plc_timer_expired(inst->S.T_BrakeDelay, inst->Param.BrakeDelay)) {
                inst->Out.Motor = true;
            } else {
                inst->Out.Motor = false;
            }

            /* Stop: If EStop==F → Motor=F, Brake=F, T_BrakeDelay=0 */
            if (!inst->In.EStop) {
                inst->Out.Motor = false;
                inst->Out.Brake = false;
                inst->S.T_BrakeDelay = 0;
            }

            /* Overload: If Load==T → Motor=F */
            if (inst->In.Load) {
                inst->Out.Motor = false;
            }
            break;
        }

        default:
            inst->Out.Motor = false;
            inst->Out.Brake = false;
            inst->S.T_BrakeDelay = 0;
            inst->S.State = S_IDLE;
            break;
    }
}
