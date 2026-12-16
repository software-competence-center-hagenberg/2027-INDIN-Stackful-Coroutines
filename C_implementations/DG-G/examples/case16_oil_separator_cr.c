#include <string.h>
/**
 * @file case16_oil_separator_cr.c
 * @brief Oil Separator / Centrifuge Control — Coroutine Variant (sp_coroutine library)
 *
 * Pure linear flow coroutine style: the program counter IS the state machine.
 * No switch, no manual state variables, no polling timers.
 *
 * @requirement mapping: Case_Requirements.md -> Section #16 Oil Separator / Centrifuge Control
 */

#include "case16_oil_separator.h"
#include "../common/cr.h"

static void oil_separator_coroutine(cr_t *cr)
{
    OilSeparator_t *separator = cr_inst(cr);
    while (true) {
        if (separator->In.Vib > separator->Param.VibLimit) {
            separator->S.IsTripped = true;
        } else if (!separator->In.Start) {
            separator->S.IsTripped = false;
        } else {
            separator->S.IsTripped = false;
        }

        if (separator->S.IsTripped) {
            separator->Out.Freq = 0.0f;
            separator->Out.Valve = false;
        } else if (separator->In.Start) {
            if (separator->S.RampTimerStart == 0u) {
                plc_time_t now = get_current_time();
                separator->S.RampTimerStart = now == 0u ? 1u : now;
                separator->Out.Freq = 0.01f;
            } else {
                plc_time_t elapsed = get_current_time() - separator->S.RampTimerStart;
                if (elapsed < separator->Param.RampDuration && separator->Param.RampDuration > 0u) {
                    separator->Out.Freq = (plc_real_t)elapsed * 100.0f /
                                          (plc_real_t)separator->Param.RampDuration;
                    if (separator->Out.Freq < 0.01f) separator->Out.Freq = 0.01f;
                } else {
                    separator->Out.Freq = 100.0f;
                }
            }
            separator->Out.Valve = separator->In.Speed >= separator->Param.Target - 50.0f;
        } else {
            separator->Out.Freq = 0.0f;
            separator->S.RampTimerStart = 0u;
            separator->Out.Valve = separator->In.Speed >= separator->Param.Target - 50.0f;
        }
        cr_wait_until(cr, true);
    }
}

void case16_oil_separator_init(OilSeparator_t *separator)
{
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

    cr_setup(&separator->cr, oil_separator_coroutine, NULL, separator);
}

void case16_oil_separator_cyclic(OilSeparator_t *separator) {
    if (separator == NULL) return;
    cr_run_scheduler(&separator->cr, (void (*)(void *))case16_oil_separator_cyclic);
}
