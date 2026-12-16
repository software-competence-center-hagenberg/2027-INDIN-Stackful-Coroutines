#include <string.h>
#include "case15_escalator_control.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case15_escalator_control.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #15 Escalator Control Logic
 */
void case15_escalator_control_init(EscalatorControl_t *esc) {
    if (esc == NULL) return;
    memset(esc, 0, sizeof(*esc));
    esc->In.Load = false;
    esc->In.EStop = true;
    esc->In.Dir = false;
    esc->Out.Motor = false;
    esc->Out.Brake = false;
    esc->S.BrakeDelay = 0;
    cr_setup(&esc->cr, NULL, NULL, esc);
}

void case15_escalator_control_cyclic(EscalatorControl_t *esc) {
    if (esc == NULL) return;

    // 1. Safety Stop Logic
    // If E-Stop is pressed (NC=FALSE) or Overload is detected, force immediate stop
    if (!esc->In.EStop || esc->In.Load) {
        esc->Out.Motor = false;
        esc->Out.Brake = false;
        esc->S.BrakeDelay = 0;
        return;
    }

    // 2. Run Logic
    if (esc->In.Dir) {
        // Release Brake first
        esc->Out.Brake = true;

        // Start Brake-to-Motor delay timer if not already running
        if (esc->S.BrakeDelay == 0) {
            plc_time_t now = get_current_time();
            esc->S.BrakeDelay = (now == 0) ? 1 : now;
        } else if (plc_timer_expired(esc->S.BrakeDelay, 100)) {
            esc->Out.Motor = true;
        } else {
            // Brake released but delay not yet elapsed — ensure motor stays off
            esc->Out.Motor = false;
        }
    } else {
        // No direction selected: everything off
        esc->Out.Motor = false;
        esc->Out.Brake = false;
        esc->S.BrakeDelay = 0;
    }
}
