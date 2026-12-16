/** @file test_case20.c
 *  @brief Car wash phases and curtain stop.
 *  @requirement mapping: Case_Requirements.md -> Section #20
 */
#include "../examples/case20_car_wash.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    CarWash_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->Param.TWash = 300; s->Param.TDry = 200; s->In.Veh = true; g_test_step = 1; break;
        case 1: if (s->S.State == S_ENTRY && s->Out.Conv) { s->In.Veh = false; g_test_step = 2; } break;
        case 2: if (s->S.State == S_WASH && s->Out.Spray) { ASSERT_BOOL(s->Out.Dry || s->Out.Conv, false, "wash output exclusivity"); g_test_step = 3; } break;
        case 3: if (s->S.State == S_DRY && s->Out.Dry) { ASSERT_BOOL(s->Out.Spray, false, "dryer after spray"); g_test_step = 4; } break;
        case 4: if (s->S.State == S_EXIT && s->Out.Conv) { s->In.Curtain = false; g_test_step = 5; } break;
        case 5: return false;
    }
    return true;
}
DEFINE_CASE_TEST(20, case20_car_wash, CarWash_t, 5, inst.S.State == S_IDLE && !inst.Out.Spray && !inst.Out.Dry && !inst.Out.Conv)
