/**
 * @file case11_bottle_filling_cr.c
 * @brief Bottle Filling Station — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: Case_Requirements.md -> Section #11 Bottle Filling Station
 */

#include "case11_bottle_filling.h"
#include "../common/cr.h"

static void filling_coroutine(cr_t *cr)
{
    BottleFilling_t *f = cr_inst(cr);

    while (true) {
        /* WAIT -> FILLING */
        f->S.State = S_WAIT;
        f->Out.Conv = true;
        f->Out.FillValve = f->Out.Reject = false;
        cr_wait_until(cr, f->In.BottlePres);
        f->S.State = S_FILLING;
        f->S.FillTimerStart = get_current_time();
        f->Out.Conv = false;
        f->Out.FillValve = true;
        cr_wait_next(cr, f->In.LevelSen ||
                          plc_timer_expired(f->S.FillTimerStart, f->Param.TFillMax));

        /* VERIFY is observable for a full scan before RELEASE. */
        f->S.State = S_VERIFY;
        f->Out.FillValve = false;
        sp_co_yield(cr->pool);
        if (!f->In.LevelSen) ++f->S.RejectQueue;
        f->S.State = S_RELEASE;
        f->Out.Conv = true;
        f->Out.Reject = f->S.RejectQueue > 0;
        sp_co_yield(cr->pool);

        /* RELEASE: pulse the reject without blocking bottle-clear detection. */
        bool timing = false;
        while (f->In.BottlePres) {
            if (f->S.RejectQueue > 0) {
                if (!timing) {
                    f->S.RejectTimerStart = get_current_time();
                    timing = true;
                } else if (plc_timer_expired(f->S.RejectTimerStart,
                           f->Param.TRejectWidth > 0 ? f->Param.TRejectWidth : 1)) {
                    --f->S.RejectQueue;
                    f->Out.Reject = false;
                    f->S.RejectTimerStart = 0;
                    timing = false;
                }
            }
            sp_co_yield(cr->pool);
        }
        f->S.State = S_WAIT;
        f->Out.Reject = false;
        sp_co_yield(cr->pool);
    }
}

void case11_bottle_filling_init(BottleFilling_t *filling)
{
    if (filling == NULL) return;

    filling->In.BottlePres = false;
    filling->In.LevelSen   = false;
    filling->Out.FillValve = false;
    filling->Out.Reject    = false;
    filling->Out.Conv      = false;
    filling->Param.TFillMax     = 5000;
    filling->Param.TRejectWidth = 1000;
    filling->S.RejectQueue = 0;
    filling->S.State = S_WAIT;
    filling->S.FillTimerStart = 0;
    filling->S.RejectTimerStart = 0;

    cr_setup(&filling->cr, filling_coroutine, filling);
}

void case11_bottle_filling_cyclic(BottleFilling_t *filling)
{
    if (filling == NULL) return;
    if ((unsigned)filling->S.State > S_RELEASE) {
        filling->S.State = S_WAIT;
        filling->Out.FillValve = filling->Out.Reject = false;
        cr_reset(&filling->cr);
        return;
    }
    CR_RUN(&filling->cr);
}
