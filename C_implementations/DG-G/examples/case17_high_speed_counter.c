#include <string.h>
#include "case17_high_speed_counter.h"
#include <stddef.h>


/**
 * @file case17_high_speed_counter.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #17 High-Speed Counter Application
 */
void case17_high_speed_counter_init(HighSpeedCounter_t *hsc) {
    if (hsc == NULL) return;
    memset(hsc, 0, sizeof(*hsc));
    hsc->In.Pulses = 0;
    hsc->In.Reset = false;
    hsc->Out.Length = 0.0f;
    hsc->Out.Stopper = false;
    hsc->Param.Scale = 1.0f;
    hsc->Param.Target = 1000.0f;
    cr_setup(&hsc->cr, NULL, NULL, hsc);
}

void case17_high_speed_counter_cyclic(HighSpeedCounter_t *hsc) {
    if (hsc == NULL) return;
    if (hsc->In.Reset) hsc->In.Pulses = 0;

    // 1. Math: Scaling
    // Calculate length based on raw pulses and scale factor
    hsc->Out.Length = (plc_real_t)hsc->In.Pulses * hsc->Param.Scale;

    // 2. Actuation
    // Trigger stopper if target length is reached or exceeded
    if (hsc->Out.Length >= hsc->Param.Target) {
        hsc->Out.Stopper = true;
    } else {
        hsc->Out.Stopper = false;
    }

    // 3. Reset Logic
    // Note: In a real PLC, the Reset command would trigger a hardware reset of the HSC.
    // In this C emulation, we assume the 'In.Pulses' is provided by the system,
    // and the Reset command is an output signal or a request to the system.
    // Since 'In.Pulses' is an input, we cannot modify it directly here.
}
