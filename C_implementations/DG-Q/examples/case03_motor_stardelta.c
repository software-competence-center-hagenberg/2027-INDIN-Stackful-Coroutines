/**
 * @file case03_motor_stardelta.c
 * @brief Motor Star-Delta Starter — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #3
 */

#include "case03_motor_stardelta.h"
#include "../common/plc_utils.h"

void case03_motor_stardelta_init(MotorStarDelta_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.StartBtn = false;
    inst->In.StopBtn = false;
    inst->In.Overload = false;
    inst->In.EStop = true;

    inst->Out.MainCont = false;
    inst->Out.StarCont = false;
    inst->Out.DeltaCont = false;

    inst->Param.TStar = 5000;
    inst->Param.TDwell = 500;

    inst->S.State = S_OFF;
    inst->S.T_Phase = 0;
}

void case03_motor_stardelta_cyclic(MotorStarDelta_t *inst) {
    if (!inst) return;

    /* Safety interlock: E-Stop, Overload, or Stop button */
    if (!inst->In.EStop || inst->In.Overload || inst->In.StopBtn) {
        inst->Out.MainCont = false;
        inst->Out.StarCont = false;
        inst->Out.DeltaCont = false;
        inst->S.State = S_OFF;
        inst->S.T_Phase = 0;
        return;
    }

    switch (inst->S.State) {
        case S_OFF:
            inst->Out.MainCont = false;
            inst->Out.StarCont = false;
            inst->Out.DeltaCont = false;

            /* Start: StartBtn && EStop && !Overload */
            if (inst->In.StartBtn && inst->In.EStop && !inst->In.Overload) {
                inst->Out.MainCont = true;
                inst->Out.StarCont = true;
                inst->Out.DeltaCont = false;
                inst->S.State = S_STAR;
                inst->S.T_Phase = get_current_time();
            }
            break;

        case S_STAR:
            inst->Out.MainCont = true;
            inst->Out.StarCont = true;
            inst->Out.DeltaCont = false;

            /* STAR → DWELL: T_Phase >= TStar */
            if (plc_timer_expired(inst->S.T_Phase, inst->Param.TStar)) {
                inst->Out.StarCont = false;
                inst->S.State = S_DWELL;
                inst->S.T_Phase = get_current_time();
            }
            break;

        case S_DWELL:
            inst->Out.MainCont = true;
            inst->Out.StarCont = false;
            inst->Out.DeltaCont = false;

            /* DWELL → DELTA: T_Phase >= TDwell */
            if (plc_timer_expired(inst->S.T_Phase, inst->Param.TDwell)) {
                inst->Out.DeltaCont = true;
                inst->S.State = S_DELTA;
                inst->S.T_Phase = get_current_time();
            }
            break;

        case S_DELTA:
            inst->Out.MainCont = true;
            inst->Out.StarCont = false;
            inst->Out.DeltaCont = true;
            break;

        default:
            inst->Out.MainCont = false;
            inst->Out.StarCont = false;
            inst->Out.DeltaCont = false;
            inst->S.State = S_OFF;
            inst->S.T_Phase = 0;
            break;
    }
}
