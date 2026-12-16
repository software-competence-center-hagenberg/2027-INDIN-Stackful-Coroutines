/** @file test_case23.c
 *  @brief Crane axis ordering and grip at target.
 *  @requirement mapping: Case_Requirements.md -> Section #23
 */
#include "../examples/case23_asrs_crane.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    ASRSCrane_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->Param.TargetX = 1.0f; s->Param.TargetY = 2.0f; s->Param.TargetZ = 3.0f; g_test_step = 1; break;
        case 1: if (s->Out.XM > 0.0f) { ASSERT_BOOL(s->Out.YM == 0.0f && s->Out.ZM == 0.0f, true, "X axis first"); s->In.X = 1.0f; g_test_step = 2; } break;
        case 2: if (s->Out.YM > 0.0f) { ASSERT_REAL(s->Out.XM, 0.0f, 0.01f, "X stops for Y"); s->In.Y = 2.0f; g_test_step = 3; } break;
        case 3: if (s->Out.ZM > 0.0f) { ASSERT_REAL(s->Out.YM, 0.0f, 0.01f, "Y stops for Z"); s->In.Z = 3.0f; g_test_step = 4; } break;
        case 4: if (s->Out.Grip) { ASSERT_BOOL(s->Out.XM == 0.0f && s->Out.YM == 0.0f && s->Out.ZM == 0.0f, true, "all axes stopped at grip"); g_test_step = 5; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(23, case23_asrs_crane, ASRSCrane_t, 5, inst.Out.Grip)
