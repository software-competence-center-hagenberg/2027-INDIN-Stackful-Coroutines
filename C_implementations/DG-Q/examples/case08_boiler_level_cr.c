/**
 * @file case08_boiler_level_cr.c
 * @brief Boiler Water Level Management — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #8
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case08_boiler_level.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_boiler_level(cr_t *cr)
{
    (void)cr;
    /* No safety inputs for this case — always continue. */
    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_boiler_level(cr_t *cr)
{
    BoilerLevel_t *inst = (BoilerLevel_t *)cr_inst(cr);

    inst->S.State = S_IDLE;

    while (true) {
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

        /* Yield one scan */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case08_boiler_level_init(BoilerLevel_t *inst)
{
    if (!inst) return;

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

    cr_setup(&inst->cr, task_boiler_level, scan_boiler_level, inst);
}

void case08_boiler_level_cyclic(BoilerLevel_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
