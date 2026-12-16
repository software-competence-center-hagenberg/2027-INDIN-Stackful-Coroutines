/**
 * @file case12_batch_mixing_cr.c
 * @brief Batch Mixing Process — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #12
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case12_batch_mixing.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_batch_mixing(cr_t *cr)
{
    BatchMixing_t *inst = (BatchMixing_t *)cr_inst(cr);

    /* Interlock: mixer off while any valve is open */
    if (inst->Out.V1 || inst->Out.V2) {
        inst->Out.Mixer = false;
    }

    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_batch_mixing(cr_t *cr)
{
    BatchMixing_t *inst = (BatchMixing_t *)cr_inst(cr);

    while (true) {
        /* ── FILL1: open valve 1, wait for level 1 ── */
        inst->S.State = S_FILL1;
        inst->Out.V1 = true;
        inst->Out.V2 = false;
        inst->Out.Mixer = false;

        cr_wait_until(cr, inst->In.Lev1);

        /* ── FILL2: close valve 1, open valve 2, wait for level 2 ── */
        inst->S.State = S_FILL2;
        inst->Out.V1 = false;
        inst->Out.V2 = true;
        inst->Out.Mixer = false;

        cr_wait_until(cr, inst->In.Lev2);

        /* ── MIX: close valve 2, start mixer, wait for mix time ── */
        inst->S.State = S_MIX;
        inst->Out.V1 = false;
        inst->Out.V2 = false;
        inst->Out.Mixer = true;
        inst->S.T_Mix = get_current_time();

        cr_wait_until(cr, plc_timer_expired(inst->S.T_Mix, inst->Param.MixTime));

        /* ── IDLE: stop mixer, restart batch ── */
        inst->S.State = S_IDLE;
        inst->Out.V1 = false;
        inst->Out.V2 = false;
        inst->Out.Mixer = false;

        /* Yield one scan in IDLE, then loop back to FILL1 */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case12_batch_mixing_init(BatchMixing_t *inst)
{
    if (!inst) return;

    inst->In.Lev1 = false;
    inst->In.Lev2 = false;

    inst->Out.V1 = false;
    inst->Out.V2 = false;
    inst->Out.Mixer = false;

    inst->Param.MixTime = 60000;

    inst->S.State = S_FILL1;
    inst->S.T_Mix = 0;

    cr_setup(&inst->cr, task_batch_mixing, scan_batch_mixing, inst);
}

void case12_batch_mixing_cyclic(BatchMixing_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
