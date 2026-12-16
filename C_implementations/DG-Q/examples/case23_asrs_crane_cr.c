/**
 * @file case23_asrs_crane_cr.c
 * @brief ASRS Crane Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #23
 *
 * No FSM — the task runs a per-scan evaluation loop. Each scan it
 * recomputes the sequential axis control and updates outputs. There is
 * no safety interlock that stops the scan loop, so the scan callback
 * always returns true.
 */

#include "case23_asrs_crane.h"
#include "../common/plc_utils.h"

/* Epsilon for float position comparison.
 * Must be large enough that a position "within 0.001" of the target (e.g.
 * 0.9995 vs 1.0) is treated as at-target, accounting for float rounding. */
#define CRANE_EPS 0.002f

static bool crane_at(plc_real_t actual, plc_real_t target)
{
    plc_real_t d = actual - target;
    if (d < 0.0f) d = -d;
    return d <= CRANE_EPS;
}

/* ── Scan callback: no safety interlock ────────────────────────────────── */

static bool scan_asrs_crane(cr_t *cr)
{
    (void)cr;
    return true;
}

/* ── Coroutine task: per-scan sequential axis control ──────────────────── */

static void task_asrs_crane(cr_t *cr)
{
    AsrsCrane_t *inst = (AsrsCrane_t *)cr_inst(cr);

    while (true) {
        bool x_at = crane_at(inst->In.X, inst->Param.TargetX);
        bool y_at = crane_at(inst->In.Y, inst->Param.TargetY);
        bool z_at = crane_at(inst->In.Z, inst->Param.TargetZ);

        /* Sequential axis control: X first, then Y, then Z */
        if (!x_at) {
            inst->Out.XM = (inst->Param.TargetX - inst->In.X) * inst->Param.Kp;
            inst->Out.YM = 0.0f;
            inst->Out.ZM = 0.0f;
            inst->Out.Grip = false;
        } else if (!y_at) {
            inst->Out.XM = 0.0f;
            inst->Out.YM = (inst->Param.TargetY - inst->In.Y) * inst->Param.Kp;
            inst->Out.ZM = 0.0f;
            inst->Out.Grip = false;
        } else if (!z_at) {
            inst->Out.XM = 0.0f;
            inst->Out.YM = 0.0f;
            inst->Out.ZM = (inst->Param.TargetZ - inst->In.Z) * inst->Param.Kp;
            inst->Out.Grip = false;
        } else {
            /* All axes at target */
            inst->Out.XM = 0.0f;
            inst->Out.YM = 0.0f;
            inst->Out.ZM = 0.0f;
            inst->Out.Grip = true;
        }

        /* Yield one scan */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case23_asrs_crane_init(AsrsCrane_t *inst)
{
    if (!inst) return;

    inst->In.X = 0.0f;
    inst->In.Y = 0.0f;
    inst->In.Z = 0.0f;
    inst->In.Load = false;

    inst->Out.XM = 0.0f;
    inst->Out.YM = 0.0f;
    inst->Out.ZM = 0.0f;
    inst->Out.Grip = false;

    inst->Param.TargetX = 1.0f;
    inst->Param.TargetY = 1.0f;
    inst->Param.TargetZ = 1.0f;
    inst->Param.Kp = 1.0f;

    inst->S.State = S_IDLE;

    cr_setup(&inst->cr, task_asrs_crane, scan_asrs_crane, inst);
}

void case23_asrs_crane_cyclic(AsrsCrane_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
