/**
 * @file case00_blinker.c
 * @brief Implementation of Blinking LED Control
 * @requirement mapping: docs/template/Blinker.md
 */

#include "case00_blinker.h"
#include "../common/plc_utils.h"

void case00_blinker_init(Blinker_t *blink) {
    if (blink == NULL) return;
    blink->Out.Led = false;
    blink->Param.BlinkTime = 50;
    blink->S.State = S_ENABLE;
    blink->S.StateTimer = 0;
}

void case00_blinker_cyclic(Blinker_t *blink) {
    if (blink == NULL) return;

    switch (blink->S.State) {
        case S_ENABLE:
            blink->Out.Led = true;
            blink->S.State = S_ON;
            {
                plc_time_t now = get_current_time();
                blink->S.StateTimer = (now == 0) ? 1 : now;
            }
            break;

        case S_ON:
            blink->Out.Led = true;
            if (plc_timer_expired(blink->S.StateTimer, blink->Param.BlinkTime)) {
                blink->S.State = S_DISABLE;
            }
            break;

        case S_DISABLE:
            blink->Out.Led = false;
            blink->S.State = S_OFF;
            {
                plc_time_t now = get_current_time();
                blink->S.StateTimer = (now == 0) ? 1 : now;
            }
            break;

        case S_OFF:
            blink->Out.Led = false;
            if (plc_timer_expired(blink->S.StateTimer, blink->Param.BlinkTime)) {
                blink->S.State = S_ENABLE;
            }
            break;

        default:
            blink->S.State = S_ENABLE;
            break;
    }
}
