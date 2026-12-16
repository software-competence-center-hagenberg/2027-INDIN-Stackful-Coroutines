#include <string.h>
#include "case07_silo_weighing.h"
#include <stddef.h>


/**
 * @file case07_silo_weighing.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #7 Silo Weighing System
 */
void case07_silo_weighing_init(SiloWeighing_t *silo) {
    if (silo == NULL) return;
    memset(silo, 0, sizeof(*silo));
    silo->In.LoadCell = 0.0f;
    silo->In.CmdDischarge = false;
    silo->Out.Discharge = false;
    silo->Out.FillAlarm = false;
    silo->Param.Tare = 0.0f;
    silo->Param.Target = 1000.0f;
    silo->S.NetWeight = 0.0f;
    cr_setup(&silo->cr, NULL, NULL, silo);
}

void case07_silo_weighing_cyclic(SiloWeighing_t *silo) {
    if (silo == NULL) return;

    // 1. Weight Calculation
    // Net weight is raw load cell value minus the tare offset
    silo->S.NetWeight = silo->In.LoadCell - silo->Param.Tare;

    // 2. Fill Monitoring
    // Activate Fill Alarm if net weight meets or exceeds target
    if (silo->S.NetWeight >= silo->Param.Target) {
        silo->Out.FillAlarm = true;
    } else {
        silo->Out.FillAlarm = false;
    }

    // 3. Discharge Control
    // If discharge is commanded, open valve until silo is effectively empty
    if (silo->In.CmdDischarge) {
        if (silo->S.NetWeight > 0.1f) {
            silo->Out.Discharge = true;
        } else {
            silo->Out.Discharge = false;
        }
    } else {
        silo->Out.Discharge = false;
    }
}
