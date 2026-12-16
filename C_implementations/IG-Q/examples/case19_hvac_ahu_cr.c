/**
 * @file case19_hvac_ahu_cr.c
 * @brief HVAC Air Handling Unit — Coroutine Variant (sp_coroutine library)
 *
 * @requirement mapping: Case_Requirements.md -> Section #19 HVAC Air Handling Unit (AHU)
 */

#include "case19_hvac_ahu.h"
#include "../common/cr.h"

static void hvac_ahu_coroutine(cr_t *cr)
{
    HVAC_AHU_t *ahu = cr_inst(cr);

    while (true) {
        /* Temperature PID */
        plc_real_t computed_heat = plc_pid_compute(
            ahu->Param.TSet,
            ahu->In.Temp,
            ahu->Param.Kp_T,
            ahu->Param.Ki_T,
            ahu->Param.Kd_T,
            &ahu->S.IntegralT,
            &ahu->S.PrevErrorT,
            &ahu->S.FirstCallT,
            ahu->Param.SampleTime,
            0.0f,
            100.0f
        );
        if (computed_heat > 100.0f) computed_heat = 100.0f;
        if (computed_heat < 0.0f) computed_heat = 0.0f;
        ahu->Out.Heat = computed_heat;

        /* Flow PID */
        plc_real_t computed_fan = plc_pid_compute(
            ahu->Param.FSet,
            ahu->In.Flow,
            ahu->Param.Kp_F,
            ahu->Param.Ki_F,
            ahu->Param.Kd_F,
            &ahu->S.IntegralF,
            &ahu->S.PrevErrorF,
            &ahu->S.FirstCallF,
            ahu->Param.SampleTime,
            0.0f,
            100.0f
        );
        if (computed_fan > 100.0f) computed_fan = 100.0f;
        if (computed_fan < 0.0f) computed_fan = 0.0f;
        ahu->Out.Fan = computed_fan;

        /* Damper */
        plc_real_t flow_error = ahu->Param.FSet - ahu->In.Flow;
        ahu->Out.Damp = (flow_error > 0) ? 100.0f : 0.0f;

        /* Safety interlock */
        if (ahu->In.Flow < ahu->Param.CritFlow) {
            ahu->Out.Heat = 0.0f;
        }

        sp_co_yield(cr->pool);
    }
}

void case19_hvac_ahu_init(HVAC_AHU_t *ahu)
{
    if (ahu == NULL) return;
    ahu->In.Temp = 0.0f;
    ahu->In.Flow = 0.0f;
    ahu->Out.Heat = 0.0f;
    ahu->Out.Fan = 0.0f;
    ahu->Out.Damp = 0.0f;
    ahu->Param.TSet = 22.0f;
    ahu->Param.FSet = 5000.0f;
    ahu->Param.CritFlow = 1000.0f;
    ahu->Param.Kp_T = 2.0f;
    ahu->Param.Ki_T = 0.1f;
    ahu->Param.Kd_T = 0.5f;
    ahu->Param.Kp_F = 0.01f;
    ahu->Param.Ki_F = 0.1f;
    ahu->Param.Kd_F = 0.0f;
    ahu->Param.SampleTime = 0.1f;
    ahu->S.IntegralT = 0.0f;
    ahu->S.IntegralF = 0.0f;
    ahu->S.PrevErrorT = 0.0f;
    ahu->S.PrevErrorF = 0.0f;
    ahu->S.FirstCallT = true;
    ahu->S.FirstCallF = true;

    cr_setup(&ahu->cr, hvac_ahu_coroutine, ahu);
}

void case19_hvac_ahu_cyclic(HVAC_AHU_t *ahu)
{
    if (ahu == NULL) return;
    CR_RUN(&ahu->cr);
}
