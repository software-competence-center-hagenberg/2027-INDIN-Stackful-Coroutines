/**
 * @file case17_high_speed_counter_cr.c
 * @brief High-Speed Counter — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #17
 *
 * Natural coroutine style: linear code with while(true) + sp_co_yield.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case17_high_speed_counter.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_high_speed_counter(cr_t *cr)
{
    HighSpeedCounter_t *inst = (HighSpeedCounter_t *)cr_inst(cr);

    /* No safety interlock for this case */
    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_high_speed_counter(cr_t *cr)
{
    HighSpeedCounter_t *inst = (HighSpeedCounter_t *)cr_inst(cr);

    while (true) {
        /* Reset: If Reset == T → Pulses = 0 */
        if (inst->In.Reset) {
            inst->In.Pulses = 0;
        }

        /* Length = (float)Pulses * Scale */
        inst->Out.Length = (plc_real_t)inst->In.Pulses * inst->Param.Scale;

        /* If Length >= Target → Stopper = T */
        inst->Out.Stopper = (inst->Out.Length >= inst->Param.Target);

        /* Yield one scan */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case17_high_speed_counter_init(HighSpeedCounter_t *inst)
{
    if (!inst) return;

    inst->In.Pulses = 0;
    inst->In.Reset = false;

    inst->Out.Length = 0.0f;
    inst->Out.Stopper = false;

    inst->Param.Scale = 0.1f;
    inst->Param.Target = 100.0f;

    inst->S.State = S_IDLE;

    cr_setup(&inst->cr, task_high_speed_counter, scan_high_speed_counter, inst);
}

void case17_high_speed_counter_cyclic(HighSpeedCounter_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
