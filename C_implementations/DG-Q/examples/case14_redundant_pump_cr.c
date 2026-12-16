/**
 * @file case14_redundant_pump_cr.c
 * @brief Redundant Pump Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #14
 *
 * Natural coroutine style: linear code with while(true) + sp_co_yield.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case14_redundant_pump.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_redundant_pump(cr_t *cr)
{
    RedundantPump_t *inst = (RedundantPump_t *)cr_inst(cr);

    /* No safety interlock for this case */
    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_redundant_pump(cr_t *cr)
{
    RedundantPump_t *inst = (RedundantPump_t *)cr_inst(cr);

    while (true) {
        plc_bool_t need_pump = (inst->In.Press < inst->Param.Threshold);

        if (need_pump) {
            if (inst->S.LeadPump == 1) {
                inst->Out.P1 = !inst->In.P1_Fault;
                inst->Out.P2 = (inst->In.P1_Fault && !inst->In.P2_Fault);
            } else {
                inst->Out.P2 = !inst->In.P2_Fault;
                inst->Out.P1 = (inst->In.P2_Fault && !inst->In.P1_Fault);
            }
        } else {
            inst->Out.P1 = false;
            inst->Out.P2 = false;
        }

        /* Rotation: toggle LeadPump on NeedPump falling edge */
        if (inst->S.PrevNeedPump && !need_pump) {
            inst->S.LeadPump = (inst->S.LeadPump == 1) ? 2 : 1;
        }
        inst->S.PrevNeedPump = need_pump;

        /* Yield one scan */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case14_redundant_pump_init(RedundantPump_t *inst)
{
    if (!inst) return;

    /* Initial state: adequate pressure → no pump needed.
     * Setting In.Press below Threshold here would create a spurious
     * NeedPump falling edge on the first scan (PrevNeedPump=false →
     * need_pump=true → ... → need_pump=false), which would toggle
     * LeadPump away from its initial value of 1. */
    inst->In.Press = 3.0f;
    inst->In.P1_Fault = false;
    inst->In.P2_Fault = false;

    inst->Out.P1 = false;
    inst->Out.P2 = false;

    inst->Param.Threshold = 2.0f;

    inst->S.State = S_IDLE;
    inst->S.LeadPump = 1;
    inst->S.PrevNeedPump = false;

    cr_setup(&inst->cr, task_redundant_pump, scan_redundant_pump, inst);
}

void case14_redundant_pump_cyclic(RedundantPump_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
