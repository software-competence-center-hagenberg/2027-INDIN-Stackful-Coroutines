/** @file test_case04.c
 *  @brief Traffic light phase timing and mutually exclusive lamps.
 *  @requirement mapping: Case_Requirements.md -> Section #4
 */
#include "../examples/case04_traffic_light.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    TrafficLight_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->Param.TGreen = 30000; s->Param.TYellow = 200; s->Param.TRed = 300; s->In.PedBtn = true; g_test_step = 1; break;
        case 1:
            if (g_mock_time_ms < 15000u) ASSERT_BOOL(s->Out.LightGreen, true, "pedestrian minimum green");
            if (s->Out.LightYellow) { ASSERT_BOOL(g_mock_time_ms >= 15000u && !s->Out.LightGreen && !s->Out.LightRed, true, "pedestrian priority after minimum green"); g_test_step = 2; }
            break;
        case 2: if (s->Out.LightRed) { ASSERT_BOOL(s->Out.PedWalk && !s->Out.LightYellow, true, "walk on red"); g_test_step = 3; } break;
        case 3: if (s->Out.LightGreen) { ASSERT_BOOL(s->Out.LightRed || s->Out.PedWalk, false, "green exclusive"); g_test_step = 4; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(04, case04_traffic_light, TrafficLight_t, 4, inst.Out.LightGreen && !inst.Out.LightRed)
