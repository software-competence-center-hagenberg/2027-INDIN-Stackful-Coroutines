#include <string.h>
#include "case14_redundant_pump.h"
#include <stddef.h>


/**
 * @file case14_redundant_pump.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #14 Redundant Pump Control (Duty/Standby)
 */
void case14_redundant_pump_init(RedundantPump_t *pump) {
    if (pump == NULL) return;
    memset(pump, 0, sizeof(*pump));
    pump->In.Press = 0.0f;
    pump->In.P1_Fault = false;
    pump->In.P2_Fault = false;
    pump->Out.P1 = false;
    pump->Out.P2 = false;
    pump->Param.Threshold = 5.0f;
    pump->S.LeadPump = 1;
    pump->S.NeedPumpPrev = false;
    cr_setup(&pump->cr, NULL, NULL, pump);
}

void case14_redundant_pump_cyclic(RedundantPump_t *pump) {
    if (pump == NULL) return;

    // 1. Determine Demand
    plc_bool_t need_pump = (pump->In.Press < pump->Param.Threshold);

    // 2. Execution Logic (Duty/Standby)
    if (need_pump) {
        if (pump->S.LeadPump == 1) {
            // Pump 1 is Lead
            pump->Out.P1 = !pump->In.P1_Fault;
            // Pump 2 runs only if P1 is faulted and P2 is healthy
            pump->Out.P2 = (pump->In.P1_Fault && !pump->In.P2_Fault);
        } else {
            // Pump 2 is Lead
            pump->Out.P2 = !pump->In.P2_Fault;
            // Pump 1 runs only if P2 is faulted and P1 is healthy
            pump->Out.P1 = (pump->In.P2_Fault && !pump->In.P1_Fault);
        }
    } else {
        // No demand: both pumps off
        pump->Out.P1 = false;
        pump->Out.P2 = false;
    }

    // 3. Lead-Lag Rotation (Toggle on falling edge of demand)
    if (pump->S.NeedPumpPrev == true && need_pump == false) {
        // Rotate lead pump
        pump->S.LeadPump = (pump->S.LeadPump == 1) ? 2 : 1;
    }

    // Update previous state for edge detection
    pump->S.NeedPumpPrev = need_pump;
}
