#include <string.h>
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

        /* WAIT: conveyor runs, wait for bottle */
        f->S.State = S_WAIT;
        f->Out.Conv      = true;
        f->Out.FillValve = false;
        f->Out.Reject    = false;

        cr_wait_until(cr, f->In.BottlePres);

        /* FILLING: stop conveyor, open valve */
        f->S.State = S_FILLING;
        f->S.FillTimerStart = get_current_time();
        f->Out.Conv      = false;
        f->Out.FillValve = true;
        f->Out.Reject    = false;

        /* Wait for level or max-fill timeout */
        {
            plc_time_t start = get_current_time();
            while (!f->In.LevelSen && !plc_timer_expired(start, f->Param.TFillMax)) {
                cr_wait_until(cr, true);
            }
        }

        f->Out.FillValve = false;
        f->S.State = S_VERIFY;
        cr_wait_until(cr, true);

        /* RELEASE: advance bottle */
        f->S.State = S_RELEASE;
        f->Out.Conv = true;

        /* REJECT: pulse reject if level too low */
        if (!f->In.LevelSen) {
            ++f->S.RejectQueue;
            f->Out.Reject = true;

            /* Hold reject pulse for TRejectWidth */
            {
                plc_time_t t = get_current_time();
                plc_time_t s = (t == 0) ? 1 : t;
                plc_time_t w = f->Param.TRejectWidth > 0 ? f->Param.TRejectWidth : 1;
                while (!plc_timer_expired(s, w)) {
                    cr_wait_until(cr, true);
                }
            }

            f->Out.Reject = false;
            --f->S.RejectQueue;
        }

        /* Wait for bottle to clear nozzle */
        cr_wait_until(cr, !f->In.BottlePres);
    }
}

void case11_bottle_filling_init(BottleFilling_t *filling)
{
    if (filling == NULL) return;
    memset(filling, 0, sizeof(*filling));

    filling->In.BottlePres = false;
    filling->In.LevelSen   = false;
    filling->Out.FillValve = false;
    filling->Out.Reject    = false;
    filling->Out.Conv      = false;
    filling->Param.TFillMax     = 5000;
    filling->Param.TRejectWidth = 1000;
    filling->S.RejectQueue = 0;

    cr_setup(&filling->cr, filling_coroutine, NULL, filling);
}

void case11_bottle_filling_cyclic(BottleFilling_t *filling) {
    if (filling == NULL) return;
    cr_run_scheduler(&filling->cr, (void (*)(void *))case11_bottle_filling_cyclic);
}
