#include <string.h>
/**
 * @file case25_wind_turbine_cr.c
 * @brief Wind Turbine Yaw & Pitch Control — Coroutine Variant (sp_coroutine library)
 *
 * Pure linear flow coroutine style: the task runs sequentially inside
 * a while(true) loop, computing yaw, pitch, and storm-safety outputs
 * every cycle.  No FSM states, no timers, no sequencing.
 *
 * @requirement mapping: Case_Requirements.md -> Section #25 Wind Turbine Yaw & Pitch Control
 */

#include "case25_wind_turbine.h"
#include "../common/cr.h"
#include <stddef.h>
#include <math.h>

static void wind_turbine_coroutine(cr_t *cr)
{
    WindTurbine_t *turbine = cr_inst(cr);

    while (true) {
        /* 1. Yaw Control */
        plc_real_t angle_diff = turbine->In.WindDir - turbine->In.YawPos;
        angle_diff = fmod(angle_diff + 360.0f, 360.0f);
        if (angle_diff > 180.0f)  angle_diff -= 360.0f;
        if (angle_diff < -180.0f) angle_diff += 360.0f;
        turbine->Out.Yaw = angle_diff * turbine->Param.Kp_Yaw;

        /* 2. Pitch Control */
        if (turbine->In.WindSpd < turbine->Param.RatedSpd) {
            turbine->Out.Pitch = 0.0f;
        } else {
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

        /* 3. Storm Safety Override */
        if (turbine->In.WindSpd > turbine->Param.StormLimit) {
            turbine->Out.Pitch = 90.0f;
            turbine->Out.Brake = true;
            turbine->Out.Yaw   = 0.0f;
        } else {
            turbine->Out.Brake = false;
        }

        cr_wait_until(cr, true);
    }
}

void case25_wind_turbine_init(WindTurbine_t *turbine)
{
    if (turbine == NULL) return;
    memset(turbine, 0, sizeof(*turbine));
    turbine->In.WindSpd = 0.0f;
    turbine->In.WindDir = 0.0f;
    turbine->In.YawPos  = 0.0f;
    turbine->Out.Yaw    = 0.0f;
    turbine->Out.Pitch  = 0.0f;
    turbine->Out.Brake  = false;
    turbine->Param.StormLimit = 25.0f;
    turbine->Param.RatedSpd   = 12.0f;
    turbine->Param.Kp_Yaw     = 0.1f;

    cr_setup(&turbine->cr, wind_turbine_coroutine, NULL, turbine);
}

void case25_wind_turbine_cyclic(WindTurbine_t *turbine) {
    if (turbine == NULL) return;
    cr_run_scheduler(&turbine->cr, (void (*)(void *))case25_wind_turbine_cyclic);
}
