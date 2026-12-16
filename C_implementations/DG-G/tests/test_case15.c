/** @file test_case15.c
 *  @brief Brake release delay and emergency stop.
 *  @requirement mapping: Case_Requirements.md -> Section #15
 */
#include "../examples/case15_escalator_control.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    EscalatorControl_t *s = cr_inst(cr);
    advance_mock_time(50);
    switch (g_test_step) {
        case 0: s->In.Dir = true; g_test_step = 1; break;
        case 1: if (s->Out.Brake) { ASSERT_BOOL(s->Out.Motor, false, "motor waits for brake"); g_test_step = 2; } break;
        case 2: if (s->Out.Motor) { s->In.EStop = false; g_test_step = 3; } break;
        case 3: return false;
    }
    return true;
}
DEFINE_CASE_TEST(15, case15_escalator_control, EscalatorControl_t, 3, !inst.Out.Motor && !inst.Out.Brake)
