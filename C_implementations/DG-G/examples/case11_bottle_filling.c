#include <string.h>
#include "case11_bottle_filling.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case11_bottle_filling.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #11 Bottle Filling Station
 */
void case11_bottle_filling_init(BottleFilling_t *filling) {
    if (filling == NULL) return;
    memset(filling, 0, sizeof(*filling));
    filling->In.BottlePres = false;
    filling->In.LevelSen = false;
    filling->Out.FillValve = false;
    filling->Out.Reject = false;
    filling->Out.Conv = false;
    filling->Param.TFillMax = 5000;
    filling->Param.TRejectWidth = 1000;
    filling->S.State = S_WAIT;
    filling->S.RejectQueue = 0;
    filling->S.FillTimerStart = 0;
    filling->S.RejectTimerStart = 0;
    cr_setup(&filling->cr, NULL, NULL, filling);
}

void case11_bottle_filling_cyclic(BottleFilling_t *filling) {
    if (filling == NULL) return;

    switch (filling->S.State) {
        case S_WAIT:
            filling->Out.Conv = true;
            filling->Out.FillValve = false;
            filling->Out.Reject = false;

            // Transition to FILLING when bottle is detected at nozzle
            if (filling->In.BottlePres) {
                filling->S.State = S_FILLING;
                filling->S.FillTimerStart = get_current_time();
                filling->Out.Conv = false;
                filling->Out.FillValve = true;
                filling->Out.Reject = false;
            }
            break;

        case S_FILLING:
            filling->Out.Conv = false;
            filling->Out.FillValve = true;
            filling->Out.Reject = false;

            // Transition to VERIFY if level reached
            if (filling->In.LevelSen) {
                filling->S.State = S_VERIFY;
                filling->Out.FillValve = false;
            } 
            // Timeout check: Mark as BAD if level not reached within TFillMax
            else if (plc_timer_expired(filling->S.FillTimerStart, filling->Param.TFillMax)) {
                filling->S.State = S_VERIFY;
                filling->Out.FillValve = false;
            }
            break;

        case S_VERIFY:
            filling->Out.FillValve = false;
            
            // Determine bottle quality
            if (!filling->In.LevelSen) {
                filling->S.RejectQueue++; // Mark for rejection
            }

            filling->S.State = S_RELEASE;
            filling->Out.Conv = true;
            filling->Out.FillValve = false;
            // Set RELEASE outputs before transition (outputs-before-transitions pattern)
            if (filling->S.RejectQueue > 0) {
                filling->Out.Reject = true;
            }
            break;

        case S_RELEASE:
            filling->Out.Conv = true;
            
            // Handle Rejection logic
            if (filling->S.RejectQueue > 0) {
                filling->Out.Reject = true;
                if (filling->S.RejectTimerStart == 0) {
                    plc_time_t now = get_current_time();
                    filling->S.RejectTimerStart = (now == 0) ? 1 : now;
                    // Timer just initialized — reject stays active, skip expiry check
                } else if (plc_timer_expired(filling->S.RejectTimerStart,
                    filling->Param.TRejectWidth > 0 ? filling->Param.TRejectWidth : 1)) {
                    filling->Out.Reject = false;
                    filling->S.RejectQueue--;
                    filling->S.RejectTimerStart = 0;
                }
            } else {
                filling->Out.Reject = false;
            }

            // Transition back to WAIT once bottle has passed the nozzle
            if (!filling->In.BottlePres) {
                filling->S.State = S_WAIT;
                filling->Out.Conv = true;
                filling->Out.FillValve = false;
                filling->Out.Reject = false;
            }
            break;

        default:
            filling->S.State = S_WAIT;
            break;
    }
}
