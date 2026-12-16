#include "case06_pneumatic_cylinder.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case06_pneumatic_cylinder.c
 * @requirement mapping: Case_Requirements.md -> Section #6 Pneumatic Cylinder Control
 */
void case06_pneumatic_cylinder_init(PneumaticCylinder_t *cyl) {
    if (cyl == NULL) return;
    cyl->In.LimRet = false;
    cyl->In.LimMid = false;
    cyl->In.LimExt = false;
    cyl->In.CmdExt = false;
    cyl->In.CmdRet = false;
    cyl->Out.SolExt = false;
    cyl->Out.SolRet = false;
    cyl->Param.TTimeout = 10000;
    cyl->S.State = S_IDLE;
    cyl->S.MoveTimerStart = 0;
}

void case06_pneumatic_cylinder_cyclic(PneumaticCylinder_t *cyl) {
    if (cyl == NULL) return;

    switch (cyl->S.State) {
        case S_IDLE:
            cyl->Out.SolExt = false;
            cyl->Out.SolRet = false;

            // Transition to EXTENDING
            if (cyl->In.CmdExt) {
                cyl->Out.SolExt = true;
                cyl->S.State = S_EXTENDING;
                cyl->S.MoveTimerStart = get_current_time();
            }
            // Transition to RETRACTING
            else if (cyl->In.CmdRet) {
                cyl->Out.SolRet = true;
                cyl->S.State = S_RETRACTING;
                cyl->S.MoveTimerStart = get_current_time();
            }
            break;

        case S_EXTENDING:
            cyl->Out.SolExt = true;
            cyl->Out.SolRet = false;

            // Completion
            if (cyl->In.LimExt) {
                cyl->Out.SolExt = false;
                cyl->S.State = S_IDLE;
            }
            // Timeout
            else if (plc_timer_expired(cyl->S.MoveTimerStart, cyl->Param.TTimeout)) {
                cyl->Out.SolExt = false;
                cyl->Out.SolRet = false;
                cyl->S.State = S_FAULT;
            }
            break;

        case S_RETRACTING:
            cyl->Out.SolExt = false;
            cyl->Out.SolRet = true;

            // Completion
            if (cyl->In.LimRet) {
                cyl->Out.SolRet = false;
                cyl->S.State = S_IDLE;
            }
            // Timeout
            else if (plc_timer_expired(cyl->S.MoveTimerStart, cyl->Param.TTimeout)) {
                cyl->Out.SolExt = false;
                cyl->Out.SolRet = false;
                cyl->S.State = S_FAULT;
            }
            break;

        case S_FAULT:
            cyl->Out.SolExt = false;
            cyl->Out.SolRet = false;

            // Reset fault on command change or manual reset (assuming CmdExt/Ret toggle can reset)
            if (!cyl->In.CmdExt && !cyl->In.CmdRet) {
                cyl->S.State = S_IDLE;
            }
            break;

        default:
            cyl->S.State = S_IDLE;
            break;
    }
}