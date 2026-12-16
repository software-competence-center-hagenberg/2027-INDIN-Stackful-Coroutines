/**
 * @file case02_tank_level_cr.c
 * @brief Tank Level Control — Coroutine Variant (sp_coroutine library)
 *
 * Pure linear flow coroutine style: the task runs sequentially inside
 * a while(true) loop, using cr_wait_until for condition gating.  No
 * early returns or switch-like guard patterns inside the coroutine.
 *
 * @requirement mapping: Case_Requirements.md -> Section #2 Tank Level Control System
 */

#include "case02_tank_level.h"
#include "../common/cr.h"

static void tank_level_coroutine(cr_t *cr)
{
    TankLevel_t *tank = cr_inst(cr);

    while (true) {
        /* Reactive limits are checked every scan, including during hysteresis. */
        plc_real_t level = tank->In.LevelSensor;
        tank->Out.OverflowAlarm = level < 0.0f || level > 100.0f ||
                                  level >= tank->Param.CritHigh;
        if (tank->Out.OverflowAlarm) {
            tank->Out.Pump = false;
        } else {
            if (level <= tank->Param.LowSet) tank->Out.Pump = true;
            if (level >= tank->Param.HighSet) tank->Out.Pump = false;
        }
        sp_co_yield(cr->pool);
    }
}

void case02_tank_level_init(TankLevel_t *tank)
{
    if (tank == NULL) return;
    tank->In.LevelSensor = 0.0f;
    tank->Out.Pump = false;
    tank->Out.OverflowAlarm = false;
    tank->Param.LowSet = 20.0f;
    tank->Param.HighSet = 80.0f;
    tank->Param.CritHigh = 95.0f;

    cr_setup(&tank->cr, tank_level_coroutine, tank);
}

void case02_tank_level_cyclic(TankLevel_t *tank)
{
    if (tank == NULL) return;
    CR_RUN(&tank->cr);
}
