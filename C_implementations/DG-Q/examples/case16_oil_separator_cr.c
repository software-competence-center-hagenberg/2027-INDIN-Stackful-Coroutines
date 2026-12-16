/**
 * @file case16_oil_separator_cr.c
 * @brief Oil Separator — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #16
 *
 * Natural coroutine style: linear code with while(true) + sp_co_yield.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case16_oil_separator.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_oil_separator(cr_t *cr)
{
    OilSeparator_t *inst = (OilSeparator_t *)cr_inst(cr);

    /* No safety interlock for this case */
    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_oil_separator(cr_t *cr)
{
    OilSeparator_t *inst = (OilSeparator_t *)cr_inst(cr);

    while (true) {
        /* Trip: If Vib > VibLimit → Freq=0, Valve=F */
        if (inst->In.Vib > inst->Param.VibLimit) {
            inst->Out.Freq = 0.0f;
            inst->Out.Valve = false;
            inst->S.T_Ramp = UINT32_MAX;  /* reset ramp */
            sp_co_yield(cr->pool);
            continue;
        }

        /* Ramp: If Start → Freq increases linearly from 0 to 100% over 60s */
        if (inst->In.Start) {
            if (inst->S.T_Ramp == UINT32_MAX) {
                /* Start just became true (or ramp was reset) — begin the ramp */
                inst->S.T_Ramp = get_current_time();
            }
            plc_time_t elapsed = get_current_time() - inst->S.T_Ramp;
            plc_real_t pct = (plc_real_t)elapsed / 60000.0f * 100.0f;
            if (pct > 100.0f) pct = 100.0f;
            inst->Out.Freq = pct;
        } else {
            inst->Out.Freq = 0.0f;
            inst->S.T_Ramp = UINT32_MAX;  /* reset ramp */
        }

        /* Valve: Valve=T if Speed >= (Target - 50) */
        inst->Out.Valve = (inst->In.Speed >= (inst->Param.Target - 50.0f));

        /* Yield one scan */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case16_oil_separator_init(OilSeparator_t *inst)
{
    if (!inst) return;

    inst->In.Speed = 0.0f;
    inst->In.Vib = 0.0f;
    inst->In.Start = false;

    inst->Out.Freq = 0.0f;
    inst->Out.Valve = false;

    inst->Param.Target = 3000.0f;
    inst->Param.VibLimit = 10.0f;

    inst->S.State = S_IDLE;
    inst->S.T_Ramp = UINT32_MAX;  /* sentinel: ramp not started */

    cr_setup(&inst->cr, task_oil_separator, scan_oil_separator, inst);
}

void case16_oil_separator_cyclic(OilSeparator_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
