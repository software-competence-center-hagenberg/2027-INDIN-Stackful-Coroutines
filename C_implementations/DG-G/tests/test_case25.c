/** @file test_case25.c
 *  @brief Wind yaw, rated-speed pitch, and storm shutdown.
 *  @requirement mapping: Case_Requirements.md -> Section #25
 */
#include "../examples/case25_wind_turbine.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    WindTurbine_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->In.WindDir = 90.0f; s->In.WindSpd = s->Param.RatedSpd - 1.0f; g_test_step = 1; break;
        case 1: if (s->Out.Yaw > 0.0f) { ASSERT_REAL(s->Out.Pitch, 0.0f, 0.01f, "below rated pitch"); s->In.WindSpd = (s->Param.RatedSpd + s->Param.StormLimit) / 2.0f; g_test_step = 2; } break;
        case 2: if (s->Out.Pitch > 0.0f && s->Out.Pitch < 90.0f) { ASSERT_BOOL(s->Out.Brake, false, "no brake below storm"); s->In.WindSpd = s->Param.StormLimit + 1.0f; g_test_step = 3; } break;
        case 3: if (s->Out.Brake) { ASSERT_REAL(s->Out.Pitch, 90.0f, 0.01f, "storm feather"); ASSERT_REAL(s->Out.Yaw, 0.0f, 0.01f, "storm yaw stop"); g_test_step = 4; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(25, case25_wind_turbine, WindTurbine_t, 4, inst.Out.Brake && inst.Out.Yaw == 0.0f)
