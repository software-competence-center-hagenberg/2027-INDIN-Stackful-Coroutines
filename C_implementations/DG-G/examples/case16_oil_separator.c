#include <string.h>
#include "case16_oil_separator.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case16_oil_separator.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #16 Oil Separator / Centrifuge Control
 */
void case16_oil_separator_init(OilSeparator_t *separator) {
    if (separator == NULL) return;
    memset(separator, 0, sizeof(*separator));
    separator->In.Speed = 0.0f;
    separator->In.Vib = 0.0f;
    separator->In.Start = false;
    separator->Out.Freq = 0.0f;
    separator->Out.Valve = false;
    separator->Param.Target = 3000.0f;
    separator->Param.VibLimit = 10.0f;
    separator->Param.RampDuration = 60000;
    separator->S.RampTimerStart = 0;
    separator->S.IsTripped = false;
    cr_setup(&separator->cr, NULL, NULL, separator);
}

void case16_oil_separator_cyclic(OilSeparator_t *separator) {
    if (separator == NULL) return;

    // 1. Trip Logic (High Priority)
    // If vibration exceeds limit, trip the system immediately
    if (separator->In.Vib > separator->Param.VibLimit) {
        separator->S.IsTripped = true;
    } else if (!separator->In.Start) {
        // Reset trip if start is released (manual reset)
        separator->S.IsTripped = false;
    } else if (separator->In.Start && separator->In.Vib <= separator->Param.VibLimit) {
        // Also auto-clear trip when vibration is below limit and start is pressed
        separator->S.IsTripped = false;
    }

    if (separator->S.IsTripped) {
        separator->Out.Freq = 0.0f;
        separator->Out.Valve = false;
        return;
    }

    // 2. Ramp Logic
    if (separator->In.Start) {
        if (separator->S.RampTimerStart == 0) {
            // Use max(1, get_current_time()) to avoid collision when mock_time = 0
            // (0 is used as "uninitialized" sentinel, but 0 is also a valid time)
            plc_time_t now = get_current_time();
            separator->S.RampTimerStart = (now == 0) ? 1 : now;
            separator->Out.Freq = 0.01f; // Minimum output on first cycle
        } else {
            plc_time_t elapsed = get_current_time() - separator->S.RampTimerStart;

            if (elapsed < separator->Param.RampDuration) {
                // Linear ramp from 0 to 100%
                separator->Out.Freq = ((plc_real_t)elapsed / (plc_real_t)separator->Param.RampDuration) * 100.0f;
                // Ensure minimum non-zero output on first cycle
                if (separator->Out.Freq < 0.01f) {
                    separator->Out.Freq = 0.01f;
                }
            } else {
                separator->Out.Freq = 100.0f;
            }
        }
    } else {
        separator->Out.Freq = 0.0f;
        separator->S.RampTimerStart = 0;
    }

    // 3. Valve Control
    // Valve opens if speed is within 50 RPM of the target
    if (separator->In.Speed >= (separator->Param.Target - 50.0f)) {
        separator->Out.Valve = true;
    } else {
        separator->Out.Valve = false;
    }
}
