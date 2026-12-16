/**
 * @file case25_wind_turbine_cr.c
 * @brief Wind Turbine Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #25
 *
 * No FSM — the task runs a per-scan evaluation loop. Each scan it
 * recomputes yaw, pitch, and storm protection. There is no safety
 * interlock that stops the scan loop, so the scan callback always
 * returns true.
 */

#include "case25_wind_turbine.h"
#include "../common/plc_utils.h"

/* ── Scan callback: no safety interlock ────────────────────────────────── */

static bool scan_wind_turbine(cr_t *cr)
{
    (void)cr;
    return true;
}

/* ── Coroutine task: per-scan evaluation ───────────────────────────────── */

static void task_wind_turbine(cr_t *cr)
{
    WindTurbine_t *inst = (WindTurbine_t *)cr_inst(cr);

    while (true) {
        /* Storm protection takes priority */
        if (inst->In.WindSpd > inst->Param.StormLimit) {
            inst->Out.Pitch = 90.0f;
            inst->Out.Brake = true;
            inst->Out.Yaw = 0.0f;
            sp_co_yield(cr->pool);
            continue;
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

        /* Yield one scan */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case25_wind_turbine_init(WindTurbine_t *inst)
{
    if (!inst) return;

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

    cr_setup(&inst->cr, task_wind_turbine, scan_wind_turbine, inst);
}

void case25_wind_turbine_cyclic(WindTurbine_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
