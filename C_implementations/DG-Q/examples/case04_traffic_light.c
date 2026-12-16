/**
 * @file case04_traffic_light.c
 * @brief Traffic Light Control — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #4
 */

#include "case04_traffic_light.h"
#include "../common/plc_utils.h"

void case04_traffic_light_init(TrafficLight_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.PedBtn = false;

    inst->Out.LightRed = false;
    inst->Out.LightYellow = false;
    inst->Out.LightGreen = true;
    inst->Out.PedWalk = false;

    inst->Param.TGreen = 30000;
    inst->Param.TYellow = 3000;
    inst->Param.TRed = 10000;

    inst->S.State = S_GREEN;
    inst->S.T_State = 0;
}

void case04_traffic_light_cyclic(TrafficLight_t *inst) {
    if (!inst) return;

    plc_time_t now = get_current_time();

    /* If time went backwards (test reset), reset to initial GREEN state */
    if (now < inst->S.T_State) {
        inst->S.State = S_GREEN;
        inst->S.T_State = now;
        inst->Out.LightGreen = true;
        inst->Out.LightYellow = false;
        inst->Out.LightRed = false;
        inst->Out.PedWalk = false;
        return;
    }

    switch (inst->S.State) {
        case S_GREEN:
            inst->Out.LightGreen = true;
            inst->Out.LightYellow = false;
            inst->Out.LightRed = false;
            inst->Out.PedWalk = false;

            /* → YELLOW: T_State >= TGreen OR (PedBtn && T_State >= 15000) */
            if (plc_timer_expired(inst->S.T_State, inst->Param.TGreen) ||
                (inst->In.PedBtn && plc_timer_expired(inst->S.T_State, 15000))) {
                inst->Out.LightGreen = false;
                inst->Out.LightYellow = true;
                inst->S.State = S_YELLOW;
                inst->S.T_State = now;
            }
            break;

        case S_YELLOW:
            inst->Out.LightGreen = false;
            inst->Out.LightYellow = true;
            inst->Out.LightRed = false;
            inst->Out.PedWalk = false;

            /* → RED: T_State >= TYellow */
            if (plc_timer_expired(inst->S.T_State, inst->Param.TYellow)) {
                inst->Out.LightYellow = false;
                inst->Out.LightRed = true;
                inst->Out.PedWalk = true;
                inst->S.State = S_RED;
                inst->S.T_State = now;
            }
            break;

        case S_RED:
            inst->Out.LightGreen = false;
            inst->Out.LightYellow = false;
            inst->Out.LightRed = true;
            inst->Out.PedWalk = true;

            /* → GREEN: T_State >= TRed */
            if (plc_timer_expired(inst->S.T_State, inst->Param.TRed)) {
                inst->Out.LightRed = false;
                inst->Out.PedWalk = false;
                inst->Out.LightGreen = true;
                inst->S.State = S_GREEN;
                inst->S.T_State = now;
            }
            break;

        default:
            inst->Out.LightGreen = true;
            inst->Out.LightYellow = false;
            inst->Out.LightRed = false;
            inst->Out.PedWalk = false;
            inst->S.State = S_GREEN;
            inst->S.T_State = now;
            break;
    }
}
