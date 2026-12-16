#include <string.h>
#include "case04_traffic_light.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case04_traffic_light.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #4 Traffic Light Controller
 */
void case04_traffic_light_init(TrafficLight_t *tl) {
    if (tl == NULL) return;
    memset(tl, 0, sizeof(*tl));
    tl->In.PedBtn = false;
    tl->Out.LightRed = false;
    tl->Out.LightYellow = false;
    tl->Out.LightGreen = true;
    tl->Out.PedWalk = false;
    tl->Param.TGreen = 30000;
    tl->Param.TYellow = 5000;
    tl->Param.TRed = 30000;
    tl->S.State = S_GREEN;
    tl->S.StateTimerStart = get_current_time();
    cr_setup(&tl->cr, NULL, NULL, tl);
}

void case04_traffic_light_cyclic(TrafficLight_t *tl) {
    if (tl == NULL) return;

    // 1. State Machine (Step Chain)
    switch (tl->S.State) {
        case S_GREEN:
            tl->Out.LightGreen = true;
            tl->Out.LightYellow = false;
            tl->Out.LightRed = false;
            tl->Out.PedWalk = false;

            // Transition to YELLOW if:
            // - Nominal Green time elapsed OR 
            // - Pedestrian button pressed AND minimum Green time (15s) elapsed
            if (plc_timer_expired(tl->S.StateTimerStart, tl->Param.TGreen) ||
               (tl->In.PedBtn && plc_timer_expired(tl->S.StateTimerStart, 15000))) {
                tl->S.State = S_YELLOW;
                tl->S.StateTimerStart = get_current_time();
                tl->Out.LightGreen = false;
                tl->Out.LightYellow = true;
                tl->Out.LightRed = false;
                tl->Out.PedWalk = false;
            }
            break;

        case S_YELLOW:
            tl->Out.LightGreen = false;
            tl->Out.LightYellow = true;
            tl->Out.LightRed = false;
            tl->Out.PedWalk = false;

            // Transition to RED after Yellow time
            if (plc_timer_expired(tl->S.StateTimerStart, tl->Param.TYellow)) {
                tl->S.State = S_RED;
                tl->S.StateTimerStart = get_current_time();
                tl->Out.LightGreen = false;
                tl->Out.LightYellow = false;
                tl->Out.LightRed = true;
                tl->Out.PedWalk = true;
            }
            break;

        case S_RED:
            tl->Out.LightGreen = false;
            tl->Out.LightYellow = false;
            tl->Out.LightRed = true;
            tl->Out.PedWalk = true;

            // Transition to GREEN after Red time
            if (plc_timer_expired(tl->S.StateTimerStart, tl->Param.TRed)) {
                tl->S.State = S_GREEN;
                tl->S.StateTimerStart = get_current_time();
                tl->Out.LightGreen = true;
                tl->Out.LightYellow = false;
                tl->Out.LightRed = false;
                tl->Out.PedWalk = false;
            }
            break;

        default:
            tl->S.State = S_GREEN;
            tl->S.StateTimerStart = get_current_time();
            break;
    }
}
