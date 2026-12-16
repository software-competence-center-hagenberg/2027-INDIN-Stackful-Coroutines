/**
 * @file case11_bottle_filling.c
 * @brief Bottle Filling Station — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #11
 */

#include "case11_bottle_filling.h"
#include "../common/plc_utils.h"

void case11_bottle_filling_init(BottleFilling_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.BottlePres = false;
    inst->In.LevelSen = false;

    inst->Out.FillValve = false;
    inst->Out.Reject = false;
    inst->Out.Conv = true;

    inst->Param.VerifyTimeout = 5000;

    inst->S.State = S_WAIT;
    inst->S.RejectQueue = 0;
    inst->S.T_Fill = 0;
}

void case11_bottle_filling_cyclic(BottleFilling_t *inst) {
    if (!inst) return;

    switch (inst->S.State) {
        case S_WAIT:
            inst->Out.Conv = true;
            inst->Out.FillValve = false;
            inst->Out.Reject = false;

            if (inst->In.BottlePres) {
                inst->S.T_Fill = get_current_time();
                inst->S.State = S_FILLING;
                inst->Out.Conv = false;
                inst->Out.FillValve = true;
            }
            break;

        case S_FILLING:
            inst->Out.Conv = false;
            inst->Out.FillValve = true;
            inst->Out.Reject = false;

            if (inst->In.LevelSen || plc_timer_expired(inst->S.T_Fill, inst->Param.VerifyTimeout)) {
                inst->Out.FillValve = false;
                inst->S.State = S_VERIFY;
            }
            break;

        case S_VERIFY:
            inst->Out.Conv = false;
            inst->Out.FillValve = false;
            inst->Out.Reject = false;

            if (plc_timer_expired(inst->S.T_Fill, inst->Param.VerifyTimeout) &&
                !inst->In.LevelSen) {
                inst->S.RejectQueue++;
            }
            /* Transition to RELEASE: conveyor comes back on, emit reject pulse if queued */
            inst->Out.Conv = true;
            if (inst->S.RejectQueue > 0) {
                inst->Out.Reject = true;
                inst->S.RejectQueue--;
            }
            inst->S.State = S_RELEASE;
            break;

        case S_RELEASE:
            inst->Out.Conv = true;
            inst->Out.FillValve = false;
            inst->Out.Reject = false;  /* reject pulse was already emitted in VERIFY */

            /* Transition to WAIT; next scan will detect BottlePres and go to FILLING */
            inst->S.State = S_WAIT;
            break;

        default:
            inst->Out.Conv = true;
            inst->Out.FillValve = false;
            inst->Out.Reject = false;
            inst->S.State = S_WAIT;
            inst->S.T_Fill = 0;
            break;
    }
}
