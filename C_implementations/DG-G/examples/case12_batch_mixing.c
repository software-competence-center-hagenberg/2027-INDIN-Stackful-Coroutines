#include <string.h>
#include "case12_batch_mixing.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case12_batch_mixing.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #12 Batch Mixing Process
 */

void case12_batch_mixing_init(BatchMixing_t *mixer) {
    if (mixer == NULL) return;
    memset(mixer, 0, sizeof(*mixer));
    mixer->In.Lev1 = false;
    mixer->In.Lev2 = false;
    mixer->In.Start = false;
    mixer->Out.V1 = false;
    mixer->Out.V2 = false;
    mixer->Out.Mixer = false;
    mixer->Param.TMix = 60000;  // Default mixing duration per spec (#12)
    mixer->S.State = S4_IDLE;
    mixer->S.MixTimerStart = 0;
    cr_setup(&mixer->cr, NULL, NULL, mixer);
}

void case12_batch_mixing_cyclic(BatchMixing_t *mixer) {
    if (mixer == NULL) return;

    // 1. Interlock: Mixer must be FALSE if any filling valve is TRUE
    if (mixer->Out.V1 || mixer->Out.V2) {
        mixer->Out.Mixer = false;
    }

    // 2. State Machine (Step Chain)
    switch (mixer->S.State) {
        case S1_FILL1:
            mixer->Out.V1 = true;
            mixer->Out.V2 = false;
            mixer->Out.Mixer = false;

            if (mixer->In.Lev1) {
                mixer->S.State = S2_FILL2;
                mixer->Out.V1 = false;
                mixer->Out.V2 = true;
                mixer->Out.Mixer = false;
            }
            break;

        case S2_FILL2:
            mixer->Out.V1 = false;
            mixer->Out.V2 = true;
            mixer->Out.Mixer = false;

            if (mixer->In.Lev2) {
                mixer->S.State = S3_MIX;
                mixer->S.MixTimerStart = get_current_time();
                mixer->Out.V1 = false;
                mixer->Out.V2 = false;
                mixer->Out.Mixer = true;
            }
            break;

        case S3_MIX:
            mixer->Out.V1 = false;
            mixer->Out.V2 = false;
            mixer->Out.Mixer = true;

            if (plc_timer_expired(mixer->S.MixTimerStart, mixer->Param.TMix)) {
                mixer->S.State = S4_IDLE;
                mixer->Out.V1 = false;
                mixer->Out.V2 = false;
                mixer->Out.Mixer = false;
            }
            break;

        case S4_IDLE:
            mixer->Out.V1 = false;
            mixer->Out.V2 = false;
            mixer->Out.Mixer = false;

            // Restart: pressing In_Start begins a new batch cycle
            if (mixer->In.Start) {
                mixer->S.State = S1_FILL1;
                mixer->Out.V1 = true;
                mixer->Out.V2 = false;
                mixer->Out.Mixer = false;
            }
            break;

        default:
            mixer->S.State = S4_IDLE;
            break;
    }
}
