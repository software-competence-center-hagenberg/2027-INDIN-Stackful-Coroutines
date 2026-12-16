#include <string.h>
/**
 * @file case08_boiler_level_cr.c
 * @brief Boiler Water Level Management — Coroutine Variant (sp_coroutine library)
 *
 * Pure linear flow coroutine style: the task runs sequentially inside
 * a while(true) loop, using cr_wait_until for condition gating.  No
 * early returns or switch-like guard patterns inside the coroutine.
 *
 * @requirement mapping: Case_Requirements.md -> Section #8 Boiler Water Level Management
 */

#include "case08_boiler_level.h"
#include "../common/cr.h"

static void boiler_level_coroutine(cr_t *cr)
{
    BoilerLevel_t *boiler = cr_inst(cr);

    while (true) {
        /* Safety override — critical low level forces full pump + alarm */
        if (boiler->In.Level <= boiler->Param.CritLow) {
            boiler->Out.LowAlarm = true;
            boiler->Out.PumpSpeed = 100.0f;
        } else {
            boiler->Out.LowAlarm = false;

            /* PID control computation */
            plc_real_t computed_speed = plc_pid_compute(
                boiler->Param.SetPoint,
                boiler->In.Level,
                boiler->Param.Kp,
                boiler->Param.Ki,
                boiler->Param.Kd,
                &boiler->S.Integral,
                &boiler->S.PrevError,
                &boiler->S.FirstCall,
                boiler->Param.SampleTime,
                0.0f,
                100.0f
            );

            /* Clamp output to pump limits (0-100%) */
            if (computed_speed > 100.0f) computed_speed = 100.0f;
            if (computed_speed < 0.0f) computed_speed = 0.0f;
            boiler->Out.PumpSpeed = computed_speed;
        }

        cr_wait_until(cr, true);
    }
}

void case08_boiler_level_init(BoilerLevel_t *boiler)
{
    if (boiler == NULL) return;
    memset(boiler, 0, sizeof(*boiler));
    boiler->In.Level = 0.0f;
    boiler->Out.PumpSpeed = 0.0f;
    boiler->Out.LowAlarm = false;
    boiler->Param.SetPoint = 5.0f;
    boiler->Param.Kp = 10.0f;
    boiler->Param.Ki = 0.1f;
    boiler->Param.Kd = 1.0f;
    boiler->Param.CritLow = 1.0f;
    boiler->Param.SampleTime = 0.1f;
    boiler->S.Integral = 0.0f;
    boiler->S.PrevError = 0.0f;
    boiler->S.FirstCall = true;

    cr_setup(&boiler->cr, boiler_level_coroutine, NULL, boiler);
}

void case08_boiler_level_cyclic(BoilerLevel_t *boiler) {
    if (boiler == NULL) return;
    cr_run_scheduler(&boiler->cr, (void (*)(void *))case08_boiler_level_cyclic);
}
