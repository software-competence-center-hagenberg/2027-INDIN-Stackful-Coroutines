#include <string.h>
#include "case10_temperature_pid.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case10_temperature_pid.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #10 Temperature PID Control
 */
void case10_temperature_pid_init(TemperaturePID_t *pid) {
    if (pid == NULL) return;
    memset(pid, 0, sizeof(*pid));
    pid->In.Temp = 0.0f;
    pid->Out.HeaterPWM = 0.0f;
    pid->Param.SetPoint = 100.0f;
    pid->Param.Kp = 2.0f;
    pid->Param.Ki = 0.1f;
    pid->Param.Kd = 0.01f;
    pid->Param.MaxTemp = 150.0f;
    pid->Param.SampleTime = 0.1f;
    pid->S.Integral = 0.0f;
    pid->S.PrevError = 0.0f;
    pid->S.FirstCall = true;
    cr_setup(&pid->cr, NULL, NULL, pid);
}

void case10_temperature_pid_cyclic(TemperaturePID_t *pid) {
    if (pid == NULL) return;

    // 1. PID Control Calculation
    // Compute the PWM output based on temperature error and PID gains
    plc_real_t computed_pwm = plc_pid_compute(
        pid->Param.SetPoint,
        pid->In.Temp,
        pid->Param.Kp,
        pid->Param.Ki,
        pid->Param.Kd,
        &pid->S.Integral,
        &pid->S.PrevError,
        &pid->S.FirstCall,
        pid->Param.SampleTime,
        0.0f,
        100.0f
    );

    // 2. Saturation / Clamping
    // Ensure PWM output remains within physical hardware limits (0-100%)
    if (computed_pwm > 100.0f) {
        computed_pwm = 100.0f;
    } else if (computed_pwm < 0.0f) {
        computed_pwm = 0.0f;
    }

    pid->Out.HeaterPWM = computed_pwm;

    // 3. Hardware Safety Override (High Priority)
    // If temperature exceeds hardware safety limit, force heater off immediately
    if (pid->In.Temp >= pid->Param.MaxTemp) {
        pid->Out.HeaterPWM = 0.0f;
    }
}
