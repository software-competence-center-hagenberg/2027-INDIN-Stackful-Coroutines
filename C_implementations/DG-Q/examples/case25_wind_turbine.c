/**
 * @file case25_wind_turbine.c
 * @brief Wind Turbine Control — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #25
 */

#include "case25_wind_turbine.h"
#include "../common/plc_utils.h"

void case25_wind_turbine_init(WindTurbine_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.WindSpd = 0.0f;
    inst->In.WindDir = 0.0f;
    inst->In.YawPos = 0.0f;

    inst->Out.Yaw = 0.0f;
    inst->Out.Pitch = 0.0f;
    inst->Out.Brake = false;

    inst->Param.StormLimit = 25.0f;
    inst->Param.RatedSpd = 12.0f;
    inst->Param.Kp_Yaw = 0.5f;

    inst->S.State = S_IDLE;
}

void case25_wind_turbine_cyclic(WindTurbine_t *inst) {
    if (!inst) return;

    /* No safety interlock */

    /* Storm protection takes priority */
    if (inst->In.WindSpd > inst->Param.StormLimit) {
        inst->Out.Pitch = 90.0f;
        inst->Out.Brake = true;
        inst->Out.Yaw = 0.0f;
        return;
    }

    /* Yaw control */
    inst->Out.Yaw = (inst->In.WindDir - inst->In.YawPos) * inst->Param.Kp_Yaw;
    inst->Out.Brake = false;

    /* Pitch control */
    if (inst->In.WindSpd < inst->Param.RatedSpd) {
        inst->Out.Pitch = 0.0f;
    } else {
        /* Map RatedSpd..StormLimit to 0..90 */
        plc_real_t range = inst->Param.StormLimit - inst->Param.RatedSpd;
        if (range > 0.0f) {
            plc_real_t frac = (inst->In.WindSpd - inst->Param.RatedSpd) / range;
            if (frac < 0.0f) frac = 0.0f;
            if (frac > 1.0f) frac = 1.0f;
            inst->Out.Pitch = frac * 90.0f;
        } else {
            inst->Out.Pitch = 90.0f;
        }
    }
}
