/** @file test_case21.c
 *  @brief AGV approach, clamp, charge and dock loss.
 *  @requirement mapping: Case_Requirements.md -> Section #21
 */
#include "../examples/case21_agv_docking.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    AGVDocking_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->In.Approach = true; g_test_step = 1; break;
        case 1: if (s->S.State == S_APPROACH && s->Out.SlowDown) { s->In.Docked = true; g_test_step = 2; } break;
        case 2: if (s->S.State == S_LOCKING && s->Out.Clamp) { ASSERT_BOOL(s->Out.Charge, false, "charger waits for contact"); s->In.Contact = true; g_test_step = 3; } break;
        case 3: if (s->S.State == S_CHARGING && s->Out.Charge) { s->In.Docked = false; g_test_step = 4; } break;
        case 4: return false;
    }
    return true;
}
DEFINE_CASE_TEST(21, case21_agv_docking, AGVDocking_t, 4, inst.S.State == S_IDLE && !inst.Out.Clamp && !inst.Out.Charge)
