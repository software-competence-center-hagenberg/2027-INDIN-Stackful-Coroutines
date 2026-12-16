/**
 * @file case12_batch_mixing.c
 * @brief Batch Mixing Process — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #12
 */

#include "case12_batch_mixing.h"
#include "../common/plc_utils.h"

void case12_batch_mixing_init(BatchMixing_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.Lev1 = false;
    inst->In.Lev2 = false;

    inst->Out.V1 = false;
    inst->Out.V2 = false;
    inst->Out.Mixer = false;

    inst->Param.MixTime = 60000;

    inst->S.State = S_FILL1;
    inst->S.T_Mix = 0;
}

void case12_batch_mixing_cyclic(BatchMixing_t *inst) {
    if (!inst) return;

    switch (inst->S.State) {
        case S_FILL1:
            inst->Out.V1 = true;
            inst->Out.V2 = false;
            inst->Out.Mixer = false;

            if (inst->In.Lev1) {
                inst->Out.V1 = false;
                inst->Out.V2 = true;
                inst->S.State = S_FILL2;
            }
            break;

        case S_FILL2:
            inst->Out.V1 = false;
            inst->Out.V2 = true;
            inst->Out.Mixer = false;

            if (inst->In.Lev2) {
                inst->Out.V2 = false;
                inst->Out.Mixer = true;
                inst->S.T_Mix = get_current_time();
                inst->S.State = S_MIX;
            }
            break;

        case S_MIX:
            inst->Out.V1 = false;
            inst->Out.V2 = false;
            inst->Out.Mixer = true;

            if (plc_timer_expired(inst->S.T_Mix, inst->Param.MixTime)) {
                inst->Out.Mixer = false;
                inst->S.State = S_IDLE;
            }
            break;

        case S_IDLE:
            inst->Out.V1 = false;
            inst->Out.V2 = false;
            inst->Out.Mixer = false;

            /* Restart batch: valve 1 comes on */
            inst->Out.V1 = true;
            inst->S.State = S_FILL1;
            break;

        default:
            inst->Out.V1 = false;
            inst->Out.V2 = false;
            inst->Out.Mixer = false;
            inst->S.State = S_FILL1;
            inst->S.T_Mix = 0;
            break;
    }

    /* Interlock: mixer off while any valve is open */
    if (inst->Out.V1 || inst->Out.V2) {
        inst->Out.Mixer = false;
    }
}
