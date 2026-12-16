/** @file test_case08.c
 *  @brief Boiler low-level override and normal PID range.
 *  @requirement mapping: Case_Requirements.md -> Section #8
 */
#include "../examples/case08_boiler_level.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    BoilerLevel_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->In.Level = s->Param.CritLow - 1.0f; g_test_step = 1; break;
        case 1: if (s->Out.LowAlarm) { ASSERT_REAL(s->Out.PumpSpeed, 100.0f, 0.01f, "critical low full speed"); s->In.Level = s->Param.SetPoint; g_test_step = 2; } break;
        case 2: if (!s->Out.LowAlarm) { ASSERT_BOOL(s->Out.PumpSpeed >= 0.0f && s->Out.PumpSpeed <= 100.0f, true, "PID clamp"); g_test_step = 3; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(08, case08_boiler_level, BoilerLevel_t, 3, !inst.Out.LowAlarm && inst.Out.PumpSpeed >= 0.0f && inst.Out.PumpSpeed <= 100.0f)
