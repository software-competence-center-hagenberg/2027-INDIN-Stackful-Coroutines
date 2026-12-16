#include <string.h>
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

    /* Latched motor outputs — persist across yields */
    bool openActive  = false;
    bool closeActive = false;

    /* Initialise outputs */
    gate->Out.MotorOpen  = false;
    gate->Out.MotorClose = false;

    while (true) {

        /* =================================================================
         * NORMAL MODE — reactive open/close with safety reversal detection
         * =================================================================
         *
         * Uses a yield-per-scan pattern: each iteration evaluates all
         * conditions once (like a PLC scan), then yields.  The loop exits
         * via a clean condition check (not break-to-switch) when a safety
         * reversal is triggered.
         */

        /* --- Open phase --- */
        /* Wait for open trigger */
        cr_wait_until(cr, (gate->In.VehicleSen || gate->In.OpenBtn)
                               && !gate->In.LimitOpen && !closeActive);

        openActive = true;
        gate->Out.MotorOpen  = openActive;
        gate->Out.MotorClose = false;

        /* Hold open motor until limit reached or request drops */
        cr_wait_until(cr, gate->In.LimitOpen ||
                             (!gate->In.OpenBtn && !gate->In.VehicleSen));

        openActive = false;
        gate->Out.MotorOpen = false;

        /* --- Close phase --- */
        /* Wait for close request (photo-cell must be clear) */
        cr_wait_until(cr, gate->In.CloseBtn
                             && !gate->In.LimitClose
                             && gate->In.PhotoCell
                             && !openActive);

        closeActive = true;
        gate->Out.MotorClose = closeActive;
        gate->Out.MotorOpen  = false;

        /* Hold close motor until limit or photo-cell blocked (safety) */
        cr_wait_until(cr, gate->In.LimitClose || !gate->In.PhotoCell);

        closeActive = false;
        gate->Out.MotorClose = false;

        /* --- Reversal handling --- */
        if (!gate->In.PhotoCell) {
            /* Photo-cell blocked during close → safety reversal */
            gate->Out.MotorClose = false;
            gate->Out.MotorOpen  = false;
            gate->S.State = S_REVERSAL_DWELL;
            gate->S.MotorDwellStart = get_current_time();

            /* Dwell before reversing */
            cr_wait_ms(cr, gate->Param.TReversal);

            /* Reverse: open the gate */
            gate->S.State = S_NORMAL;
            openActive = true;
            gate->Out.MotorOpen  = openActive;
            gate->Out.MotorClose = false;

            /* Hold open until limit or manual condition */
            cr_wait_until(cr, gate->In.LimitOpen ||
                                   (!gate->In.OpenBtn && !gate->In.VehicleSen));

            openActive = false;
            gate->Out.MotorOpen = false;
        }

        /* --- Return to normal mode (loop top) --- */
        /* Loop back to normal mode to handle new requests */
    }
}

void case05_automated_gate_init(AutomatedGate_t *gate)
{
    if (gate == NULL) return;
    memset(gate, 0, sizeof(*gate));

    gate->In.VehicleSen = false;
    gate->In.PhotoCell  = true;
    gate->In.OpenBtn    = false;
    gate->In.CloseBtn   = false;
    gate->In.LimitOpen  = false;
    gate->In.LimitClose = false;
    gate->Out.MotorOpen   = false;
    gate->Out.MotorClose  = false;
    gate->Param.TReversal = 1000;

    cr_setup(&gate->cr, automated_gate_coroutine, NULL, gate);
}

void case05_automated_gate_cyclic(AutomatedGate_t *gate) {
    if (gate == NULL) return;
    cr_run_scheduler(&gate->cr, (void (*)(void *))case05_automated_gate_cyclic);
}
