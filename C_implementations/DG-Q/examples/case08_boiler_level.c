/**
 * @file case08_boiler_level.c
 * @brief Boiler Water Level Management — Step-chain (PID) implementation
 * @requirement mapping: Case_Requirements.md -> Section #8
 */

#include "case08_boiler_level.h"
#include "../common/plc_utils.h"

void case08_boiler_level_init(BoilerLevel_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.Level = 0.0f;

    inst->Out.PumpSpeed = 0.0f;
    inst->Out.LowAlarm = false;

    inst->Param.SetPoint = 1.0f;
    inst->Param.Kp = 10.0f;
    inst->Param.Ki = 1.0f;
    inst->Param.Kd = 0.0f;
    inst->Param.CritLow = 0.2f;

    inst->S.State = S_IDLE;
    inst->S.Integral = 0.0f;
    inst->S.PrevError = 0.0f;
    inst->S.FirstCall = true;
}

void case08_boiler_level_cyclic(BoilerLevel_t *inst) {
    if (!inst) return;

    /* PID control — output scaled by 10 to map to percentage range */
    inst->Out.PumpSpeed = plc_pid_compute(
        inst->Param.SetPoint,
        inst->In.Level,
        inst->Param.Kp,
        inst->Param.Ki,
        inst->Param.Kd,
        &inst->S.Integral,
        &inst->S.PrevError,
        &inst->S.FirstCall,
        0.0f, 100.0f, 0.01f) * 10.0f;

    /* Safety: critical low level */
    if (inst->In.Level <= inst->Param.CritLow) {
        inst->Out.LowAlarm = true;
        inst->Out.PumpSpeed = 100.0f;
    } else {
        inst->Out.LowAlarm = false;
    }

    /* Clamp */
    if (inst->Out.PumpSpeed < 0.0f) inst->Out.PumpSpeed = 0.0f;
    if (inst->Out.PumpSpeed > 100.0f) inst->Out.PumpSpeed = 100.0f;
}
