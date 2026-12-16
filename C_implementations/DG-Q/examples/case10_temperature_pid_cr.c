/**
 * @file case10_temperature_pid_cr.c
 * @brief Temperature PID Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #10
 *
 * Natural coroutine style: linear code with while(true) + sp_co_yield.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case10_temperature_pid.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_temperature_pid(cr_t *cr)
{
    TemperaturePid_t *inst = (TemperaturePid_t *)cr_inst(cr);

    /* No safety interlock for this case */
    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_temperature_pid(cr_t *cr)
{
    TemperaturePid_t *inst = (TemperaturePid_t *)cr_inst(cr);

    while (true) {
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

        /* Yield one scan */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case10_temperature_pid_init(TemperaturePid_t *inst)
{
    if (!inst) return;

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

    cr_setup(&inst->cr, task_temperature_pid, scan_temperature_pid, inst);
}

void case10_temperature_pid_cyclic(TemperaturePid_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
