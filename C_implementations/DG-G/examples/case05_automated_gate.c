#include <string.h>
#include "case05_automated_gate.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case05_automated_gate.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #5 Automated Gate Control
 */
void case05_automated_gate_init(AutomatedGate_t *gate) {
    if (gate == NULL) return;
    memset(gate, 0, sizeof(*gate));
    gate->In.VehicleSen = false;
    gate->In.PhotoCell = true;
    gate->In.OpenBtn = false;
    gate->In.CloseBtn = false;
    gate->In.LimitOpen = false;
    gate->In.LimitClose = false;
    gate->Out.MotorOpen = false;
    gate->Out.MotorClose = false;
    gate->Param.TReversal = 1000;
    gate->S.State = S_NORMAL;
    gate->S.MotorDwellStart = 0;
    cr_setup(&gate->cr, NULL, NULL, gate);
}

void case05_automated_gate_cyclic(AutomatedGate_t *gate) {
    if (gate == NULL) return;

    switch (gate->S.State) {
        case S_NORMAL:
            // 1. Open Logic (Latching)
            // Motor opens if triggered by vehicle or button, provided it's not already open and not closing
            if ((gate->In.VehicleSen || gate->In.OpenBtn) && !gate->In.LimitOpen) {
                if (!gate->Out.MotorClose) {
                    gate->Out.MotorOpen = true;
                }
            }
            // Stop opening if limit reached OR button released
            if (gate->In.LimitOpen) {
                gate->Out.MotorOpen = false;
            }
            // Release button should also stop the motor (only if VehicleSen is also clear)
            if (!gate->In.OpenBtn && !gate->In.VehicleSen) {
                gate->Out.MotorOpen = false;
            }

            // 2. Close Logic (Latching)
            // Motor closes if triggered by button, provided it's not already closed, not opening, and path is clear
            if (gate->In.CloseBtn && !gate->In.LimitClose && gate->In.PhotoCell) {
                if (!gate->Out.MotorOpen) {
                    gate->Out.MotorClose = true;
                }
            }
            // Stop closing if limit reached
            if (gate->In.LimitClose) {
                gate->Out.MotorClose = false;
            }

            // 3. Safety Reversal Trigger
            // If closing and safety beam is blocked, trigger immediate stop and reversal sequence
            if (gate->Out.MotorClose && !gate->In.PhotoCell) {
                gate->Out.MotorClose = false;
                gate->Out.MotorOpen = false;
                gate->S.MotorDwellStart = get_current_time();
                gate->S.State = S_REVERSAL_DWELL;
            }
            break;

        case S_REVERSAL_DWELL:
            // Ensure both motors are off during the dwell period to prevent mechanical shock
            gate->Out.MotorClose = false;
            gate->Out.MotorOpen = false;

            // Once dwell time expires, trigger opening movement
            if (plc_timer_expired(gate->S.MotorDwellStart, gate->Param.TReversal)) {
                gate->S.State = S_NORMAL;
                gate->Out.MotorOpen = true;
                gate->Out.MotorClose = false;
            }
            break;

        default:
            gate->S.State = S_NORMAL;
            break;
    }
}
