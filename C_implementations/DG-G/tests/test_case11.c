/** @file test_case11.c
 *  @brief Filled bottle and timed reject path.
 *  @requirement mapping: Case_Requirements.md -> Section #11
 */
#include "../examples/case11_bottle_filling.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    BottleFilling_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->Param.TFillMax = 400; s->Param.TRejectWidth = 200; s->In.BottlePres = true; g_test_step = 1; break;
        case 1: if (s->Out.FillValve && s->S.State == S_FILLING) { ASSERT_BOOL(s->Out.Conv, false, "conveyor stops for fill"); s->In.LevelSen = true; g_test_step = 2; } break;
        case 2: if (s->S.State == S_VERIFY) { ASSERT_BOOL(s->Out.FillValve || s->Out.Conv, false, "verify closes valve and conveyor"); g_test_step = 3; } break;
        case 3: if (s->S.State == S_RELEASE) { ASSERT_BOOL(s->Out.Reject, false, "good bottle accepted"); s->In.BottlePres = false; s->In.LevelSen = false; g_test_step = 4; } break;
        case 4: if (s->S.State == S_WAIT) { s->In.BottlePres = true; g_test_step = 5; } break;
        case 5: if (s->S.State == S_FILLING) { g_test_step = 6; } break;
        case 6: if (s->Out.Reject) { ASSERT_BOOL(s->Out.FillValve, false, "reject closes fill valve"); g_test_step = 7; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(11, case11_bottle_filling, BottleFilling_t, 7, inst.Out.Reject && !inst.Out.FillValve)
