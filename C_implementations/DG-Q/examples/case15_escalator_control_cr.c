/**
 * @file case15_escalator_control_cr.c
 * @brief Escalator Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #15
 *
 * Natural coroutine style: linear code with while(true) + sp_co_yield.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case15_escalator_control.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_escalator_control(cr_t *cr)
{
    EscalatorControl_t *inst = (EscalatorControl_t *)cr_inst(cr);

    /* Safety interlock: E-Stop */
    if (!inst->In.EStop) {
        inst->Out.Motor = false;
        inst->Out.Brake = false;
        inst->S.T_BrakeDelay = 0;
        return false;
    }

    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_escalator_control(cr_t *cr)
{
    EscalatorControl_t *inst = (EscalatorControl_t *)cr_inst(cr);

    while (true) {
        /* Run: If EStop==T AND Dir==T → Brake=T */
        if (inst->In.EStop && inst->In.Dir) {
            if (!inst->Out.Brake) {
                /* Brake just engaged — start the delay timer */
                inst->S.T_BrakeDelay = get_current_time();
            }
            inst->Out.Brake = true;
        } else {
            inst->Out.Brake = false;
            inst->S.T_BrakeDelay = 0;
        }

        /* Motor Start: If Brake==T AND T_BrakeDelay>=100ms → Motor=T */
        if (inst->Out.Brake && plc_timer_expired(inst->S.T_BrakeDelay, inst->Param.BrakeDelay)) {
            inst->Out.Motor = true;
        } else {
            inst->Out.Motor = false;
        }

        /* Overload: If Load==T → Motor=F */
        if (inst->In.Load) {
            inst->Out.Motor = false;
        }

        /* Yield one scan */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case15_escalator_control_init(EscalatorControl_t *inst)
{
    if (!inst) return;

    inst->In.Load = false;
    inst->In.EStop = true;
    inst->In.Dir = false;

    inst->Out.Motor = false;
    inst->Out.Brake = false;

    inst->Param.BrakeDelay = 100;

    inst->S.State = S_IDLE;
    inst->S.T_BrakeDelay = 0;

    cr_setup(&inst->cr, task_escalator_control, scan_escalator_control, inst);
}

void case15_escalator_control_cyclic(EscalatorControl_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
