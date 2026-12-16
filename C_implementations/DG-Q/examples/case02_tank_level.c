/**
 * @file case02_tank_level.c
 * @brief Tank Level Control — Step-chain (combinational) implementation
 * @requirement mapping: Case_Requirements.md -> Section #2
 */

#include "case02_tank_level.h"
#include "../common/plc_utils.h"

void case02_tank_level_init(TankLevel_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    inst->In.LevelSensor = 0.0f;

    inst->Out.Pump = false;
    inst->Out.OverflowAlarm = false;

    inst->Param.LowSet = 20.0f;
    inst->Param.HighSet = 80.0f;
    inst->Param.CritHigh = 95.0f;

    inst->S.State = S_IDLE;
}

void case02_tank_level_cyclic(TankLevel_t *inst) {
    if (!inst) return;

    switch (inst->S.State) {
        case S_IDLE: {
            plc_real_t level = inst->In.LevelSensor;

            /* Sensor fault: out of range */
            if (level < 0.0f || level > 100.0f) {
                inst->Out.Pump = false;
                inst->Out.OverflowAlarm = true;
                break;
            }

            /* Critical high: overflow protection */
            if (level >= inst->Param.CritHigh) {
                inst->Out.Pump = false;
                inst->Out.OverflowAlarm = true;
                break;
            }

            /* High: stop pump */
            if (level >= inst->Param.HighSet) {
                inst->Out.Pump = false;
                inst->Out.OverflowAlarm = false;
                break;
            }

            /* Low: start pump */
            if (level <= inst->Param.LowSet) {
                inst->Out.Pump = true;
                inst->Out.OverflowAlarm = false;
                break;
            }

            /* Mid-range: hold pump state (hysteresis band) */
            inst->Out.OverflowAlarm = false;
            break;
        }

        default:
            inst->Out.Pump = false;
            inst->Out.OverflowAlarm = false;
            inst->S.State = S_IDLE;
            break;
    }
}
