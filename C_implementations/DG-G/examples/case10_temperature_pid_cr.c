#include <string.h>
/**
 * @file case10_temperature_pid_cr.c
 * @brief Temperature PID Control — Coroutine Variant (sp_coroutine library)
 *
 * Pure linear flow coroutine style: the task runs sequentially inside
 * a while(true) loop, using cr_wait_ms for sample-time gating.
 * No early returns, no switch, no explicit state variable management
 * inside the coroutine.
 *
 * @requirement mapping: Case_Requirements.md -> Section #10 Temperature PID Control
 */

#include "case10_temperature_pid.h"
#include "../common/cr.h"

static void temperature_pid_coroutine(cr_t *cr)
{
    TemperaturePID_t *pid = cr_inst(cr);

    while (true) {
        /* Compute PID output */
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

        /* Saturation / clamping to hardware limits (0-100%) */
        if (computed_pwm > 100.0f) computed_pwm = 100.0f;
        if (computed_pwm < 0.0f) computed_pwm = 0.0f;
        pid->Out.HeaterPWM = computed_pwm;

        /* Hardware safety override — force heater off above MaxTemp */
        if (pid->In.Temp >= pid->Param.MaxTemp) {
            pid->Out.HeaterPWM = 0.0f;
        }

        /* Wait for the next sample period before re-computing */
        cr_wait_ms(cr, (plc_time_t)(pid->Param.SampleTime * 1000.0f));
    }
}

void case10_temperature_pid_init(TemperaturePID_t *pid)
{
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

    cr_setup(&pid->cr, temperature_pid_coroutine, NULL, pid);
}

void case10_temperature_pid_cyclic(TemperaturePID_t *pid) {
    if (pid == NULL) return;
    cr_run_scheduler(&pid->cr, (void (*)(void *))case10_temperature_pid_cyclic);
}
