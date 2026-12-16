#include <string.h>
#include "case19_hvac_ahu.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case19_hvac_ahu.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #19 HVAC Air Handling Unit (AHU)
 */
void case19_hvac_ahu_init(HVAC_AHU_t *ahu) {
    if (ahu == NULL) return;
    memset(ahu, 0, sizeof(*ahu));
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
    cr_setup(&ahu->cr, NULL, NULL, ahu);
}

void case19_hvac_ahu_cyclic(HVAC_AHU_t *ahu) {
    if (ahu == NULL) return;

    // 1. Temperature Control Loop
    // Calculate heater power using PID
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

    // Clamp heat output to 0-100%
    if (computed_heat > 100.0f) computed_heat = 100.0f;
    if (computed_heat < 0.0f) computed_heat = 0.0f;
    ahu->Out.Heat = computed_heat;

    // 2. Airflow Control Loop
    // Calculate fan speed using PID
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

    // Clamp fan output to 0-100%
    if (computed_fan > 100.0f) computed_fan = 100.0f;
    if (computed_fan < 0.0f) computed_fan = 0.0f;
    ahu->Out.Fan = computed_fan;

    // 3. Damper Logic (Simple Proportional to Flow Error for this example)
    // In a full system, this might be another PID loop or a scheduled value
    plc_real_t flow_error = ahu->Param.FSet - ahu->In.Flow;
    ahu->Out.Damp = (flow_error > 0) ? 100.0f : 0.0f; // Fully open if below setpoint

    // 4. Safety Interlock
    // If airflow drops below critical limit, disable heating immediately to prevent overheating
    if (ahu->In.Flow < ahu->Param.CritFlow) {
        ahu->Out.Heat = 0.0f;
    }
}
