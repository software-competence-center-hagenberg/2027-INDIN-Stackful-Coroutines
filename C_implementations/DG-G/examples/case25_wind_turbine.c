#include <string.h>
#include "case25_wind_turbine.h"
#include "../common/plc_utils.h"
#include <stddef.h>
#include <math.h>


/**
 * @file case25_wind_turbine.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #25 Wind Turbine Yaw & Pitch Control
 */
void case25_wind_turbine_init(WindTurbine_t *turbine) {
    if (turbine == NULL) return;
    memset(turbine, 0, sizeof(*turbine));
    turbine->In.WindSpd = 0.0f;
    turbine->In.WindDir = 0.0f;
    turbine->In.YawPos = 0.0f;
    turbine->Out.Yaw = 0.0f;
    turbine->Out.Pitch = 0.0f;
    turbine->Out.Brake = false;
    turbine->Param.StormLimit = 25.0f;
    turbine->Param.RatedSpd = 12.0f;
    turbine->Param.Kp_Yaw = 0.1f;
    cr_setup(&turbine->cr, NULL, NULL, turbine);
}

void case25_wind_turbine_cyclic(WindTurbine_t *turbine) {
    if (turbine == NULL) return;

    // 1. Yaw Control
    // Adjust yaw speed proportionally to the difference between wind direction and current position.
    // Uses shortest-path angle wrapping: at boundaries (0°/360°), the turbine turns the
    // short way (e.g., 350°→10° is +20°, not -340°).
    plc_real_t angle_diff = turbine->In.WindDir - turbine->In.YawPos;
    // Wrap to [-180, +180] range for shortest path
    angle_diff = fmod(angle_diff + 360.0f, 360.0f);
    if (angle_diff > 180.0f) angle_diff -= 360.0f;
    if (angle_diff < -180.0f) angle_diff += 360.0f;
    turbine->Out.Yaw = angle_diff * turbine->Param.Kp_Yaw;

    // 2. Pitch Control
    if (turbine->In.WindSpd < turbine->Param.RatedSpd) {
        // Below rated speed: No pitch required (optimizing for energy capture)
        turbine->Out.Pitch = 0.0f;
    } else {
        // Above rated speed: Linearly increase pitch to limit power capture
        // Example mapping: from RatedSpd to StormLimit, pitch goes from 0 to 90 degrees
        plc_real_t range = turbine->Param.StormLimit - turbine->Param.RatedSpd;
        if (range > 0.0f) {
            plc_real_t factor = (turbine->In.WindSpd - turbine->Param.RatedSpd) / range;
            if (factor > 1.0f) factor = 1.0f;
            if (factor < 0.0f) factor = 0.0f;
            turbine->Out.Pitch = factor * 90.0f;
        } else {
            turbine->Out.Pitch = 90.0f;
        }
    }

    // 3. Storm Safety Override (High Priority)
    // If wind speed exceeds storm limit, force full pitch and apply brake
    if (turbine->In.WindSpd > turbine->Param.StormLimit) {
        turbine->Out.Pitch = 90.0f;
        turbine->Out.Brake = true;
        turbine->Out.Yaw = 0.0f;
    } else {
        turbine->Out.Brake = false;
    }
}
