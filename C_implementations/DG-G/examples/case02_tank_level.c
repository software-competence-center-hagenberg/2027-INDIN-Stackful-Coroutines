#include <string.h>
#include "case02_tank_level.h"
#include <stddef.h>

/**
 * @file case02_tank_level.c
 * @brief Implementation of Tank Level Control System
 * @requirement mapping: Case_Requirements.md -> Section #2 Tank Level Control System
 */

void case02_tank_level_init(TankLevel_t *tank) {
    if (tank == NULL) return;
    memset(tank, 0, sizeof(*tank));
    tank->In.LevelSensor = 0.0f;
    tank->Out.Pump = false;
    tank->Out.OverflowAlarm = false;
    tank->Param.LowSet = 20.0f;
    tank->Param.HighSet = 80.0f;
    tank->Param.CritHigh = 95.0f;
    cr_setup(&tank->cr, NULL, NULL, tank);
}

void case02_tank_level_cyclic(TankLevel_t *tank) {
    if (tank == NULL) return;

    // Logic 3: Sensor Validity Check (Error)
    if (tank->In.LevelSensor < 0.0f || tank->In.LevelSensor > 100.0f) {
        tank->Out.Pump = false;
        tank->Out.OverflowAlarm = true;
        return;
    }

    // Logic 2: Overflow Protection (High Priority)
    if (tank->In.LevelSensor >= tank->Param.CritHigh) {
        tank->Out.OverflowAlarm = true;
        tank->Out.Pump = false;
        return; // Override normal control
    } else {
        tank->Out.OverflowAlarm = false;
    }

    // Logic 1: Normal Bang-Bang Control with Hysteresis
    if (tank->In.LevelSensor <= tank->Param.LowSet) {
        tank->Out.Pump = true;
    } else if (tank->In.LevelSensor >= tank->Param.HighSet) {
        tank->Out.Pump = false;
    }
    // If the level is between LowSet and HighSet, the pump maintains its previous state (hysteresis)
}