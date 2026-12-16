/** @file test_case14.c
 *  @brief Duty pump, fault fallback and lead rotation.
 *  @requirement mapping: Case_Requirements.md -> Section #14
 */
#include "../examples/case14_redundant_pump.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    RedundantPump_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->In.Press = s->Param.Threshold - 1.0f; g_test_step = 1; break;
        case 1: if (s->Out.P1) { ASSERT_BOOL(s->Out.P2, false, "one duty pump"); s->In.P1_Fault = true; g_test_step = 2; } break;
        case 2: if (s->Out.P2) { ASSERT_BOOL(s->Out.P1, false, "fault fallback"); s->In.Press = s->Param.Threshold + 1.0f; g_test_step = 3; } break;
        case 3: if (!s->Out.P1 && !s->Out.P2) { ASSERT_INT(s->S.LeadPump, 2, "lead rotates after demand"); s->In.P1_Fault = false; s->In.Press = s->Param.Threshold - 1.0f; g_test_step = 4; } break;
        case 4: if (s->Out.P2 && !s->Out.P1) { g_test_step = 5; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(14, case14_redundant_pump, RedundantPump_t, 5, inst.Out.P2 && !inst.Out.P1)
