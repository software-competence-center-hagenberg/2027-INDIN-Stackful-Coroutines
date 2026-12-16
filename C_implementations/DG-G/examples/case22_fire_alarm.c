#include <string.h>
#include "case22_fire_alarm.h"
#include <stddef.h>
#include <stdbool.h>


/**
 * @file case22_fire_alarm.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #22 Fire Alarm System with Zone Control
 */
void case22_fire_alarm_init(FireAlarm_t *fa) {
    if (fa == NULL) return;
    memset(fa, 0, sizeof(*fa));
    for (int i = 0; i < 5; i++) {
        fa->In.Smoke[i] = false;
        fa->In.Heat[i] = false;
        fa->S.FireConfirmed[i] = false;
    }
    fa->In.Reset = false;
    fa->Out.Siren = false;
    fa->Out.Doors = false;
    fa->Out.HVAC_Off = false;
    cr_setup(&fa->cr, NULL, NULL, fa);
}

void case22_fire_alarm_cyclic(FireAlarm_t *fa) {
    if (fa == NULL) return;

    bool any_fire = false;
    bool all_clear = true;

    // 1. Detection: Zone-based confirmation
    // A fire is confirmed in a zone if both smoke AND heat sensors are active
    for (int z = 0; z < 5; z++) {
        fa->S.FireConfirmed[z] = (fa->In.Smoke[z] && fa->In.Heat[z]);
        
        if (fa->S.FireConfirmed[z]) {
            any_fire = true;
        }
        if (fa->S.FireConfirmed[z] || fa->In.Smoke[z] || fa->In.Heat[z]) {
            all_clear = false;
        }
    }

    // 2. Action: Global Alarm
    // If any zone has confirmed fire, trigger all safety outputs
    if (any_fire) {
        fa->Out.Siren = true;
        fa->Out.Doors = true;
        fa->Out.HVAC_Off = true;
    }

    // 3. Reset: Spec says ONLY Out_Siren = F on reset.
    //    Doors and HVAC_Off are safety outputs that require a SEPARATE manual procedure.
    //    Reset condition: no confirmed fire (any_fire tracks S_FireConfirmed) + Reset pressed.
    if (!any_fire && fa->In.Reset) {
        fa->Out.Siren = false;
    }
}
