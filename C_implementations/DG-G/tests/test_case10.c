/** @file test_case10.c
 *  @brief Temperature PID range and overtemperature shutdown.
 *  @requirement mapping: Case_Requirements.md -> Section #10
 */
#include "../examples/case10_temperature_pid.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    TemperaturePID_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->In.Temp = 20.0f; g_test_step = 1; break;
        case 1: if (s->Out.HeaterPWM > 0.0f) { ASSERT_BOOL(s->Out.HeaterPWM <= 100.0f, true, "heater clamp"); ASSERT_REAL(s->S.Integral, 0.0f, 0.01f, "anti-windup freezes integral at saturation"); s->In.Temp = s->Param.MaxTemp; g_test_step = 2; } break;
        case 2: if (s->Out.HeaterPWM == 0.0f) { g_test_step = 3; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(10, case10_temperature_pid, TemperaturePID_t, 3, inst.Out.HeaterPWM == 0.0f)
