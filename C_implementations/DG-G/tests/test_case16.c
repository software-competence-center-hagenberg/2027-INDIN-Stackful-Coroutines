/** @file test_case16.c
 *  @brief Ramp, speed valve, and vibration trip.
 *  @requirement mapping: Case_Requirements.md -> Section #16
 */
#include "../examples/case16_oil_separator.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    OilSeparator_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->Param.RampDuration = 500; s->In.Start = true; g_test_step = 1; break;
        case 1: if (s->Out.Freq > 0.0f) { s->In.Speed = s->Param.Target; g_test_step = 2; } break;
        case 2: if (s->Out.Valve && s->Out.Freq >= 20.0f) { s->In.Vib = s->Param.VibLimit + 1.0f; g_test_step = 3; } break;
        case 3: if (s->Out.Freq == 0.0f && !s->Out.Valve) { s->In.Start = false; s->In.Vib = 0.0f; s->In.Speed = 0.0f; g_test_step = 4; } break;
        case 4: if (!s->S.IsTripped && s->Out.Freq == 0.0f) { s->In.Start = true; g_test_step = 5; } break;
        case 5: if (s->Out.Freq > 0.0f && !s->Out.Valve) { g_test_step = 6; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(16, case16_oil_separator, OilSeparator_t, 6, inst.Out.Freq > 0.0f && !inst.Out.Valve && !inst.S.IsTripped)
