/**
 * @file case11_bottle_filling_cr.c
 * @brief Bottle Filling Station — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #11
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case11_bottle_filling.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_bottle_filling(cr_t *cr)
{
    BottleFilling_t *inst = (BottleFilling_t *)cr_inst(cr);

    /* No safety interlock for this case */
    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_bottle_filling(cr_t *cr)
{
    BottleFilling_t *inst = (BottleFilling_t *)cr_inst(cr);

    while (true) {
        /* ── WAIT: conveyor running, wait for bottle ── */
        inst->S.State = S_WAIT;
        inst->Out.Conv = true;
        inst->Out.FillValve = false;
        inst->Out.Reject = false;

        cr_wait_until(cr, inst->In.BottlePres);

        /* ── FILLING: stop conveyor, open valve, wait for level or timeout ── */
        inst->S.State = S_FILLING;
        inst->Out.Conv = false;
        inst->Out.FillValve = true;
        inst->Out.Reject = false;
        inst->S.T_Fill = get_current_time();

        cr_wait_until(cr, inst->In.LevelSen || plc_timer_expired(inst->S.T_Fill, inst->Param.VerifyTimeout));

        /* ── VERIFY: close valve, check for reject ── */
        inst->S.State = S_VERIFY;
        inst->Out.Conv = false;
        inst->Out.FillValve = false;
        inst->Out.Reject = false;
        sp_co_yield(cr->pool);

        if (plc_timer_expired(inst->S.T_Fill, inst->Param.VerifyTimeout) &&
            !inst->In.LevelSen) {
            inst->S.RejectQueue++;
        }

        /* ── RELEASE: conveyor running, emit reject pulse if queued ── */
        inst->S.State = S_RELEASE;
        inst->Out.Conv = true;
        inst->Out.FillValve = false;
        if (inst->S.RejectQueue > 0) {
            inst->Out.Reject = true;
            inst->S.RejectQueue--;
        } else {
            inst->Out.Reject = false;
        }

        /* Yield one scan for the reject pulse, then loop back to WAIT */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case11_bottle_filling_init(BottleFilling_t *inst)
{
    if (!inst) return;

    inst->In.BottlePres = false;
    inst->In.LevelSen = false;

    inst->Out.FillValve = false;
    inst->Out.Reject = false;
    inst->Out.Conv = true;

    inst->Param.VerifyTimeout = 5000;

    inst->S.State = S_WAIT;
    inst->S.RejectQueue = 0;
    inst->S.T_Fill = 0;

    cr_setup(&inst->cr, task_bottle_filling, scan_bottle_filling, inst);
}

void case11_bottle_filling_cyclic(BottleFilling_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
