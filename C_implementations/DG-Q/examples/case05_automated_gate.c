/**
 * @file case05_automated_gate.c
 * @brief Automated Gate Control — Step-chain (combinational) implementation
 * @requirement mapping: Case_Requirements.md -> Section #5
 */

#include "case05_automated_gate.h"
#include "../common/plc_utils.h"

void case05_automated_gate_init(AutomatedGate_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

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
}

void case05_automated_gate_cyclic(AutomatedGate_t *inst) {
    if (!inst) return;

    switch (inst->S.State) {
        case S_IDLE: {
            /* ── Reversal dwell active: wait for TReversal, then open ── */
            if (inst->S.T_MotorDwell != 0) {
                if (plc_timer_expired(inst->S.T_MotorDwell, inst->Param.TReversal)) {
                    inst->Out.MotorOpen = true;
                    inst->Out.MotorClose = false;
                    inst->S.T_MotorDwell = 0;
                } else {
                    /* Still dwelling: no motion */
                    inst->Out.MotorOpen = false;
                    inst->Out.MotorClose = false;
                }
                break;
            }

            /* ── Reversal trigger: closing and photo-cell breaks ── */
            if (inst->Out.MotorClose && !inst->In.PhotoCell) {
                inst->Out.MotorClose = false;
                inst->Out.MotorOpen = false;
                inst->S.T_MotorDwell = get_current_time();
                break;
            }

            /* ── Post-reversal: keep opening until LimitOpen ── */
            if (inst->Out.MotorOpen && !inst->In.LimitOpen) {
                inst->Out.MotorOpen = true;
                inst->Out.MotorClose = false;
                break;
            }

            /* ── Open logic ── */
            /* Open if (VehicleSen OR OpenBtn) AND !LimitOpen AND !MotorClose */
            if ((inst->In.VehicleSen || inst->In.OpenBtn) &&
                !inst->In.LimitOpen &&
                !inst->Out.MotorClose) {
                inst->Out.MotorOpen = true;
                inst->Out.MotorClose = false;
                break;
            }

            /* ── Close logic ── */
            /* Close if CloseBtn AND !LimitClose AND PhotoCell AND !MotorOpen */
            if (inst->In.CloseBtn &&
                !inst->In.LimitClose &&
                inst->In.PhotoCell &&
                !inst->Out.MotorOpen) {
                inst->Out.MotorClose = true;
                inst->Out.MotorOpen = false;
                break;
            }

            /* ── Default: no motion ── */
            inst->Out.MotorOpen = false;
            inst->Out.MotorClose = false;
            break;
        }

        default:
            inst->Out.MotorOpen = false;
            inst->Out.MotorClose = false;
            inst->S.State = S_IDLE;
            inst->S.T_MotorDwell = 0;
            break;
    }
}
