/**
 * @file case05_automated_gate_cr.c
 * @brief Automated Gate Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #5
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case05_automated_gate.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_automated_gate(cr_t *cr)
{
    (void)cr;
    /* No safety inputs for this case — always continue. */
    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_automated_gate(cr_t *cr)
{
    AutomatedGate_t *inst = (AutomatedGate_t *)cr_inst(cr);

    inst->S.State = S_IDLE;
    inst->Out.MotorOpen = false;
    inst->Out.MotorClose = false;
    inst->S.T_MotorDwell = 0;

    while (true) {
        /* ── Reversal trigger: closing and photo-cell breaks ── */
        if (inst->Out.MotorClose && !inst->In.PhotoCell) {
            inst->Out.MotorClose = false;
            inst->Out.MotorOpen = false;
            inst->S.T_MotorDwell = get_current_time();

            /* Reversal dwell: wait TReversal, then open */
            cr_wait_ms(cr, inst->Param.TReversal);
            inst->S.T_MotorDwell = 0;

            /* Keep opening until LimitOpen */
            inst->Out.MotorOpen = true;
            inst->Out.MotorClose = false;
            cr_wait_until(cr, inst->In.LimitOpen);
            inst->Out.MotorOpen = false;
            continue;
        }

        /* ── Open logic: (VehicleSen OR OpenBtn) AND !LimitOpen ── */
        if ((inst->In.VehicleSen || inst->In.OpenBtn) && !inst->In.LimitOpen) {
            inst->Out.MotorOpen = true;
            inst->Out.MotorClose = false;
            cr_wait_until(cr, inst->In.LimitOpen);
            inst->Out.MotorOpen = false;
            continue;
        }

        /* ── Close logic: CloseBtn AND !LimitClose AND PhotoCell ── */
        if (inst->In.CloseBtn && !inst->In.LimitClose && inst->In.PhotoCell) {
            inst->Out.MotorClose = true;
            inst->Out.MotorOpen = false;
            /* Wait until photo-cell breaks (reversal) or LimitClose reached */
            cr_wait_until(cr, !inst->In.PhotoCell || inst->In.LimitClose);
            /* Preserve the closing latch for the reversal check at loop top.
             * A closed-limit stop clears it here; an obstruction clears it
             * in the reversal branch before the dwell begins. */
            if (inst->In.LimitClose) inst->Out.MotorClose = false;
            continue;
        }

        /* ── Default: no motion ── */
        inst->Out.MotorOpen = false;
        inst->Out.MotorClose = false;
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case05_automated_gate_init(AutomatedGate_t *inst)
{
    if (!inst) return;

    inst->In.VehicleSen = false;
    inst->In.PhotoCell = true;
    inst->In.OpenBtn = false;
    inst->In.CloseBtn = false;
    inst->In.LimitOpen = false;
    inst->In.LimitClose = true;

    inst->Out.MotorOpen = false;
    inst->Out.MotorClose = false;

    inst->Param.TReversal = 2000;

    inst->S.State = S_IDLE;
    inst->S.T_MotorDwell = 0;

    cr_setup(&inst->cr, task_automated_gate, scan_automated_gate, inst);
}

void case05_automated_gate_cyclic(AutomatedGate_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
