/**
 * @file case07_silo_weighing_cr.c
 * @brief Silo Weighing Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #7
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case07_silo_weighing.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_silo_weighing(cr_t *cr)
{
    (void)cr;
    /* No safety inputs for this case — always continue. */
    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_silo_weighing(cr_t *cr)
{
    SiloWeighing_t *inst = (SiloWeighing_t *)cr_inst(cr);

    inst->S.State = S_IDLE;
    inst->S.NetWeight = 0.0f;

    while (true) {
        /* Compute net weight */
        inst->S.NetWeight = inst->In.LoadCell - inst->Param.Tare;

        /* Fill alarm: net weight >= target */
        if (inst->S.NetWeight >= inst->Param.Target) {
            inst->Out.FillAlarm = true;
        } else {
            inst->Out.FillAlarm = false;
        }

        /* Discharge control */
        if (inst->In.CmdDischarge) {
            /* Discharge until net weight <= 0.1 kg */
            if (inst->S.NetWeight > 0.1f) {
                inst->Out.Discharge = true;
            } else {
                inst->Out.Discharge = false;
            }
        } else {
            inst->Out.Discharge = false;
        }

        /* Yield one scan */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case07_silo_weighing_init(SiloWeighing_t *inst)
{
    if (!inst) return;

    inst->In.LoadCell = 0.0f;
    inst->In.CmdDischarge = false;

    inst->Out.Discharge = false;
    inst->Out.FillAlarm = false;

    inst->Param.Tare = 100.0f;
    inst->Param.Target = 500.0f;

    inst->S.State = S_IDLE;
    inst->S.NetWeight = 0.0f;

    cr_setup(&inst->cr, task_silo_weighing, scan_silo_weighing, inst);
}

void case07_silo_weighing_cyclic(SiloWeighing_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
