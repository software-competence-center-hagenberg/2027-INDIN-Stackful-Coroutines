/**
 * @file case02_tank_level_cr.c
 * @brief Tank Level Control — Coroutine implementation (Option 1/3)
 * @requirement mapping: Case_Requirements.md -> Section #2
 *
 * Natural coroutine style: linear code with while(true) + cr_wait_until.
 * The scan loop runs inside sp_co_start (driver calls sp_co_go in a loop).
 */

#include "case02_tank_level.h"
#include "../common/plc_utils.h"

/* ── Scan callback: safety checks ──────────────────────────────────────── */

static bool scan_tank_level(cr_t *cr)
{
    (void)cr;
    /* No safety inputs for this case — always continue. */
    return true;
}

/* ── Coroutine task: natural linear style ──────────────────────────────── */

static void task_tank_level(cr_t *cr)
{
    TankLevel_t *inst = (TankLevel_t *)cr_inst(cr);

    inst->S.State = S_IDLE;

    while (true) {
        plc_real_t level = inst->In.LevelSensor;

        /* Sensor fault: out of range */
        if (level < 0.0f || level > 100.0f) {
            inst->Out.Pump = false;
            inst->Out.OverflowAlarm = true;
        }
        /* Critical high: overflow protection */
        else if (level >= inst->Param.CritHigh) {
            inst->Out.Pump = false;
            inst->Out.OverflowAlarm = true;
        }
        /* High: stop pump */
        else if (level >= inst->Param.HighSet) {
            inst->Out.Pump = false;
            inst->Out.OverflowAlarm = false;
        }
        /* Low: start pump */
        else if (level <= inst->Param.LowSet) {
            inst->Out.Pump = true;
            inst->Out.OverflowAlarm = false;
        }
        /* Mid-range: hold pump state (hysteresis band) */
        else {
            inst->Out.OverflowAlarm = false;
        }

        /* Yield one scan */
        sp_co_yield(cr->pool);
    }
}

/* ── Public API ────────────────────────────────────────────────────────── */

void case02_tank_level_init(TankLevel_t *inst)
{
    if (!inst) return;

    inst->In.LevelSensor = 0.0f;

    inst->Out.Pump = false;
    inst->Out.OverflowAlarm = false;

    inst->Param.LowSet = 20.0f;
    inst->Param.HighSet = 80.0f;
    inst->Param.CritHigh = 95.0f;

    inst->S.State = S_IDLE;

    cr_setup(&inst->cr, task_tank_level, scan_tank_level, inst);
}

void case02_tank_level_cyclic(TankLevel_t *inst)
{
    if (!inst) return;
    cr_start(&inst->cr);
}
