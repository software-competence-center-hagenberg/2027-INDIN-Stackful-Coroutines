#include <string.h>
#include "case08_boiler_level.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case08_boiler_level.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #8 Boiler Water Level Management
 */
void case08_boiler_level_init(BoilerLevel_t *boiler) {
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
    cr_setup(&boiler->cr, NULL, NULL, boiler);
}

void case08_boiler_level_cyclic(BoilerLevel_t *boiler) {
    if (boiler == NULL) return;

    // 1. PID Control Calculation
    // Use the utility function to compute the pump speed based on setpoint and current level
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

    // 2. Saturation / Clamping
    // Ensure the output is within the physical limits of the pump (0-100%)
    if (computed_speed > 100.0f) {
        computed_speed = 100.0f;
    } else if (computed_speed < 0.0f) {
        computed_speed = 0.0f;
    }

    boiler->Out.PumpSpeed = computed_speed;

    // 3. Safety Override (High Priority)
    // If water level drops below critical threshold, force pump to maximum and trigger alarm
    if (boiler->In.Level <= boiler->Param.CritLow) {
        boiler->Out.LowAlarm = true;
        boiler->Out.PumpSpeed = 100.0f;
    } else {
        boiler->Out.LowAlarm = false;
    }
}
