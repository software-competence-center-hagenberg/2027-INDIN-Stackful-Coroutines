/**
 * @file case10_temperature_pid.c
 * @brief Temperature PID Control — Step-chain (PID) implementation
 * @requirement mapping: Case_Requirements.md -> Section #10
 */

#include "case10_temperature_pid.h"
#include "../common/plc_utils.h"

void case10_temperature_pid_init(TemperaturePid_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.Temp = 20.0f;

    inst->Out.HeaterPWM = 0.0f;

    inst->Param.SetPoint = 80.0f;
    inst->Param.Kp = 5.0f;
    inst->Param.Ki = 0.5f;
    inst->Param.Kd = 0.0f;
    inst->Param.MaxTemp = 120.0f;

    inst->S.State = S_IDLE;
    inst->S.Integral = 0.0f;
    inst->S.PrevError = 0.0f;
    inst->S.FirstCall = true;
}

void case10_temperature_pid_cyclic(TemperaturePid_t *inst) {
    if (!inst) return;

    /* PID control */
    inst->Out.HeaterPWM = plc_pid_compute(
        inst->Param.SetPoint,
        inst->In.Temp,
        inst->Param.Kp,
        inst->Param.Ki,
        inst->Param.Kd,
        &inst->S.Integral,
        &inst->S.PrevError,
        &inst->S.FirstCall,
        0.0f, 100.0f, 0.01f);

    /* Safety: over-temperature */
    if (inst->In.Temp >= inst->Param.MaxTemp) {
        inst->Out.HeaterPWM = 0.0f;
    }

    /* Clamp */
    if (inst->Out.HeaterPWM < 0.0f) inst->Out.HeaterPWM = 0.0f;
    if (inst->Out.HeaterPWM > 100.0f) inst->Out.HeaterPWM = 100.0f;
}
