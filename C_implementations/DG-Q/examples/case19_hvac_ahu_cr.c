/**
 * @file case19_hvac_ahu_cr.c
 * @brief HVAC AHU — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #19
 *
 * Continuous dual-PID control with a flow interlock. No FSM and no safety
 * interlock that stops the scan loop, so the scan callback always returns
 * true. The task recomputes both PID outputs once per scan.
 */

#include "case19_hvac_ahu.h"
#include "../common/plc_utils.h"

/* ── Scan callback: no safety interlock for this case ──────────────────── */

static bool scan_hvac_ahu(cr_t *cr)
{
    (void)cr;
    return true;
}

/* ── Coroutine task: per-scan PID control ──────────────────────────────── */

static void task_hvac_ahu(cr_t *cr)
{
    HvacAhu_t *inst = (HvacAhu_t *)cr_inst(cr);

    while (true) {
        /* Temp PID: Heat = plc_pid_compute(...) */
        inst->Out.Heat = plc_pid_compute(
            inst->Param.TSet, inst->In.Temp,
            inst->Param.Kp_T, inst->Param.Ki_T, inst->Param.Kd_T,
            &inst->S.Integral_T, &inst->S.PrevError_T, &inst->S.FirstCall_T,
            0.0f, 100.0f, 0.01f);

        /* Flow PID: Fan = plc_pid_compute(...) */
        inst->Out.Fan = plc_pid_compute(
            inst->Param.FSet, inst->In.Flow,
            inst->Param.Kp_F, inst->Param.Ki_F, inst->Param.Kd_F,
            &inst->S.Integral_F, &inst->S.PrevError_F, &inst->S.FirstCall_F,
            0.0f, 100.0f, 0.01f);

        /* Interlock: If Flow < CritFlow → Heat = 0.0 */
        if (inst->In.Flow < inst->Param.CritFlow) {
            inst->Out.Heat = 0.0f;
        }

        /* Damp: simple proportional to flow error (or just set to 50% default) */
        inst->Out.Damp = 50.0f;

        /* Yield one scan */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case19_hvac_ahu_init(HvacAhu_t *inst)
{
    if (!inst) return;

    inst->In.Temp = 20.0f;
    inst->In.Flow = 500.0f;

    inst->Out.Heat = 0.0f;
    inst->Out.Fan = 0.0f;
    inst->Out.Damp = 50.0f;

    inst->Param.TSet = 22.0f;
    inst->Param.FSet = 500.0f;
    inst->Param.CritFlow = 100.0f;
    inst->Param.Kp_T = 1.0f;
    inst->Param.Ki_T = 0.1f;
    inst->Param.Kd_T = 0.0f;
    inst->Param.Kp_F = 0.5f;
    inst->Param.Ki_F = 0.05f;
    inst->Param.Kd_F = 0.0f;

    inst->S.State = S_IDLE;
    inst->S.Integral_T = 0.0f;
    inst->S.PrevError_T = 0.0f;
    inst->S.FirstCall_T = true;
    inst->S.Integral_F = 0.0f;
    inst->S.PrevError_F = 0.0f;
    inst->S.FirstCall_F = true;

    cr_setup(&inst->cr, task_hvac_ahu, scan_hvac_ahu, inst);
}

void case19_hvac_ahu_cyclic(HvacAhu_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
