/**
 * @file case16_oil_separator.c
 * @brief Oil Separator — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #16
 */

#include "case16_oil_separator.h"
#include "../common/plc_utils.h"

void case16_oil_separator_init(OilSeparator_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.Speed = 0.0f;
    inst->In.Vib = 0.0f;
    inst->In.Start = false;

    inst->Out.Freq = 0.0f;
    inst->Out.Valve = false;

    inst->Param.Target = 3000.0f;
    inst->Param.VibLimit = 10.0f;

    inst->S.State = S_IDLE;
    inst->S.T_Ramp = UINT32_MAX;  /* sentinel: ramp not started */
}

void case16_oil_separator_cyclic(OilSeparator_t *inst) {
    if (!inst) return;

    /* No safety interlock for this case */

    switch (inst->S.State) {
        case S_IDLE: {
            /* Trip: If Vib > VibLimit → Freq=0, Valve=F */
            if (inst->In.Vib > inst->Param.VibLimit) {
                inst->Out.Freq = 0.0f;
                inst->Out.Valve = false;
                inst->S.T_Ramp = UINT32_MAX;  /* reset ramp */
                break;
            }

            /* Ramp: If Start → Freq increases linearly from 0 to 100% over 60s */
            if (inst->In.Start) {
                if (inst->S.T_Ramp == UINT32_MAX) {
                    /* Start just became true (or ramp was reset) — begin the ramp */
                    inst->S.T_Ramp = get_current_time();
                }
                plc_time_t elapsed = get_current_time() - inst->S.T_Ramp;
                plc_real_t pct = (plc_real_t)elapsed / 60000.0f * 100.0f;
                if (pct > 100.0f) pct = 100.0f;
                inst->Out.Freq = pct;
            } else {
                inst->Out.Freq = 0.0f;
                inst->S.T_Ramp = UINT32_MAX;  /* reset ramp */
            }

            /* Valve: Valve=T if Speed >= (Target - 50) */
            inst->Out.Valve = (inst->In.Speed >= (inst->Param.Target - 50.0f));
            break;
        }

        default:
            inst->Out.Freq = 0.0f;
            inst->Out.Valve = false;
            inst->S.T_Ramp = UINT32_MAX;
            inst->S.State = S_IDLE;
            break;
    }
}
