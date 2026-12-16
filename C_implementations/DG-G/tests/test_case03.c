/** @file test_case03.c
 *  @brief Star, dwell, delta, and overload trip.
 *  @requirement mapping: Case_Requirements.md -> Section #3
 */
#include "../examples/case03_motor_stardelta.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    MotorStarDelta_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->Param.TStar = 300; s->Param.TDwell = 200; s->In.StartBtn = true; g_test_step = 1; break;
        case 1: if (s->S.State == S_STAR) { ASSERT_BOOL(s->Out.MainCont && s->Out.StarCont && !s->Out.DeltaCont, true, "star contactors"); s->In.StartBtn = false; g_test_step = 2; } break;
        case 2: if (s->S.State == S_DWELL) { ASSERT_BOOL(s->Out.MainCont && !s->Out.StarCont && !s->Out.DeltaCont, true, "dwell interlock"); g_test_step = 3; } break;
        case 3: if (s->S.State == S_DELTA) { ASSERT_BOOL(s->Out.MainCont && !s->Out.StarCont && s->Out.DeltaCont, true, "delta contactors"); s->In.Overload = true; g_test_step = 4; } break;
        case 4: return false;
    }
    return true;
}
DEFINE_CASE_TEST(03, case03_motor_stardelta, MotorStarDelta_t, 4, inst.S.State == S_OFF && !inst.Out.MainCont && !inst.Out.StarCont && !inst.Out.DeltaCont)
