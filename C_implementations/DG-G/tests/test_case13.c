/** @file test_case13.c
 *  @brief Tool change position sequence and unlock loss.
 *  @requirement mapping: Case_Requirements.md -> Section #13
 */
#include "../examples/case13_cnc_tool_change.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    CNCToolChange_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->In.Home = true; s->In.Unlock = true; g_test_step = 1; break;
        case 1: if (s->S.State == S_MOVING_TO_GRIP && s->Out.Arm) { s->In.Home = false; s->In.Grip = true; g_test_step = 2; } break;
        case 2: if (s->S.State == S_GRABBING && s->Out.Grip) { ASSERT_BOOL(s->Out.Arm, false, "arm stops for grip"); s->In.GripConf = true; g_test_step = 3; } break;
        case 3: if (s->S.State == S_RETURNING && s->Out.Arm) { s->In.Unlock = false; g_test_step = 4; } break;
        case 4: return false;
    }
    return true;
}
DEFINE_CASE_TEST(13, case13_cnc_tool_change, CNCToolChange_t, 4, !inst.Out.Arm && !inst.Out.Grip && inst.S.State == S_IDLE)
