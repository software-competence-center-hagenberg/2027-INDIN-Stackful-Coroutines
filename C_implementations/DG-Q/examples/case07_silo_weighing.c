/**
 * @file case07_silo_weighing.c
 * @brief Silo Weighing Control — Step-chain (combinational) implementation
 * @requirement mapping: Case_Requirements.md -> Section #7
 */

#include "case07_silo_weighing.h"
#include "../common/plc_utils.h"

void case07_silo_weighing_init(SiloWeighing_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.LoadCell = 0.0f;
    inst->In.CmdDischarge = false;

    inst->Out.Discharge = false;
    inst->Out.FillAlarm = false;

    inst->Param.Tare = 100.0f;
    inst->Param.Target = 500.0f;

    inst->S.State = S_IDLE;
    inst->S.NetWeight = 0.0f;
}

void case07_silo_weighing_cyclic(SiloWeighing_t *inst) {
    if (!inst) return;

    switch (inst->S.State) {
        case S_IDLE: {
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
            break;
        }

        default:
            inst->Out.Discharge = false;
            inst->Out.FillAlarm = false;
            inst->S.State = S_IDLE;
            inst->S.NetWeight = 0.0f;
            break;
    }
}
