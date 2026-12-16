/**
 * @file case17_high_speed_counter.c
 * @brief High-Speed Counter — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #17
 */

#include "case17_high_speed_counter.h"
#include "../common/plc_utils.h"

void case17_high_speed_counter_init(HighSpeedCounter_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.Pulses = 0;
    inst->In.Reset = false;

    inst->Out.Length = 0.0f;
    inst->Out.Stopper = false;

    inst->Param.Scale = 0.1f;
    inst->Param.Target = 100.0f;

    inst->S.State = S_IDLE;
}

void case17_high_speed_counter_cyclic(HighSpeedCounter_t *inst) {
    if (!inst) return;

    /* No safety interlock for this case */

    switch (inst->S.State) {
        case S_IDLE: {
            /* Reset: If Reset == T → Pulses = 0 */
            if (inst->In.Reset) {
                inst->In.Pulses = 0;
            }

            /* Length = (float)Pulses * Scale */
            inst->Out.Length = (plc_real_t)inst->In.Pulses * inst->Param.Scale;

            /* If Length >= Target → Stopper = T */
            inst->Out.Stopper = (inst->Out.Length >= inst->Param.Target);
            break;
        }

        default:
            inst->Out.Length = 0.0f;
            inst->Out.Stopper = false;
            inst->S.State = S_IDLE;
            break;
    }
}
