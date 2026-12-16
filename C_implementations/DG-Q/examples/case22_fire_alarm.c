/**
 * @file case22_fire_alarm.c
 * @brief Fire Alarm Control — Step-chain (FSM) implementation
 * @requirement mapping: Case_Requirements.md -> Section #22
 */

#include "case22_fire_alarm.h"
#include "../common/plc_utils.h"

void case22_fire_alarm_init(FireAlarm_t *inst) {
    if (!inst) return;
    cr_setup(&inst->cr, NULL, NULL, inst);

    for (int z = 0; z < ZONE_COUNT; z++) {
        inst->In.Smoke[z] = false;
        inst->In.Heat[z] = false;
        inst->S.FireConfirmed[z] = false;
    }
    inst->In.Reset = false;

    inst->Out.Siren = false;
    inst->Out.Doors = false;
    inst->Out.HVAC_Off = false;

    inst->S.State = S_IDLE;
}

void case22_fire_alarm_cyclic(FireAlarm_t *inst) {
    if (!inst) return;

    /* No safety interlock — fire alarm must always respond */

    /* Per-zone fire confirmation: Smoke AND Heat */
    bool any_confirmed = false;
    for (int z = 0; z < ZONE_COUNT; z++) {
        inst->S.FireConfirmed[z] = inst->In.Smoke[z] && inst->In.Heat[z];
        if (inst->S.FireConfirmed[z]) {
            any_confirmed = true;
        }
    }

    if (any_confirmed) {
        /* Fire confirmed in at least one zone */
        inst->Out.Siren = true;
        inst->Out.Doors = true;
        inst->Out.HVAC_Off = true;
    } else {
        /* No fire confirmed — clear siren if reset requested */
        if (inst->In.Reset) {
            inst->Out.Siren = false;
        }
        inst->Out.Doors = false;
        inst->Out.HVAC_Off = false;
    }
}
