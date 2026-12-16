/**
 * @file case05_automated_gate_cr.c
 * @brief Automated Gate Control — Coroutine Variant (sp_coroutine library)
 *
 * Pure linear flow coroutine style: the task runs sequentially inside
 * a while(true) loop, using cr_wait_until for condition gating and
 * cr_wait_ms for timed delays.  No switch, no break for state transitions,
 * no early returns inside the coroutine.
 *
 * @requirement mapping: Case_Requirements.md -> Section #5 Automated Gate Control
 */

#include "case05_automated_gate.h"
#include "../common/cr.h"

static void automated_gate_coroutine(cr_t *cr)
{
    AutomatedGate_t *gate = cr_inst(cr);

    while (true) {
        /* Normal open/close interlocks are reactive within each scan. */
        gate->S.State = S_NORMAL;
        if ((gate->In.VehicleSen || gate->In.OpenBtn) &&
            !gate->In.LimitOpen && !gate->Out.MotorClose) {
            gate->Out.MotorOpen = true;
        }
        if (gate->In.LimitOpen || (!gate->In.OpenBtn && !gate->In.VehicleSen))
            gate->Out.MotorOpen = false;
        if (gate->In.CloseBtn && !gate->In.LimitClose &&
            gate->In.PhotoCell && !gate->Out.MotorOpen) {
            gate->Out.MotorClose = true;
        }
        if (gate->In.LimitClose) gate->Out.MotorClose = false;

        /* Reversal is a linear timed phase; no motor can run during dwell. */
        if (gate->Out.MotorClose && !gate->In.PhotoCell) {
            gate->S.State = S_REVERSAL_DWELL;
            gate->S.MotorDwellStart = get_current_time();
            gate->Out.MotorClose = false;
            gate->Out.MotorOpen = false;
            cr_wait_ms(cr, gate->Param.TReversal);
            gate->S.State = S_NORMAL;
            gate->Out.MotorOpen = true;
        }
        sp_co_yield(cr->pool);
    }
}

void case05_automated_gate_init(AutomatedGate_t *gate)
{
    if (gate == NULL) return;

    gate->In.VehicleSen = false;
    gate->In.PhotoCell  = true;
    gate->In.OpenBtn    = false;
    gate->In.CloseBtn   = false;
    gate->In.LimitOpen  = false;
    gate->In.LimitClose = false;
    gate->Out.MotorOpen   = false;
    gate->Out.MotorClose  = false;
    gate->Param.TReversal = 1000;
    gate->S.State = S_NORMAL;
    gate->S.MotorDwellStart = 0;

    cr_setup(&gate->cr, automated_gate_coroutine, gate);
}

void case05_automated_gate_cyclic(AutomatedGate_t *gate)
{
    if (gate == NULL) return;
    if ((unsigned)gate->S.State > S_REVERSAL_DWELL) {
        gate->S.State = S_NORMAL;
        gate->Out.MotorOpen = gate->Out.MotorClose = false;
        cr_reset(&gate->cr);
        return;
    }
    CR_RUN(&gate->cr);
}
