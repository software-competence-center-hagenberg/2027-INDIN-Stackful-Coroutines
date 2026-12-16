/** @file test_case05.c
 *  @brief Gate opening, closing, beam reversal and dwell.
 *  @requirement mapping: Case_Requirements.md -> Section #5
 */
#include "../examples/case05_automated_gate.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    AutomatedGate_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->Param.TReversal = 300; s->In.OpenBtn = true; g_test_step = 1; break;
        case 1: if (s->Out.MotorOpen) { ASSERT_BOOL(s->Out.MotorClose, false, "no opposing motors"); s->In.OpenBtn = false; s->In.LimitOpen = true; g_test_step = 2; } break;
        case 2: if (!s->Out.MotorOpen) { s->In.CloseBtn = true; g_test_step = 3; } break;
        case 3: if (s->Out.MotorClose) { s->In.PhotoCell = false; g_test_step = 4; } break;
        case 4: if (s->S.State == S_REVERSAL_DWELL) { ASSERT_BOOL(s->Out.MotorClose || s->Out.MotorOpen, false, "motors off in dwell"); s->In.LimitOpen = false; g_test_step = 5; } break;
        case 5:
            if (g_mock_time_ms - s->S.MotorDwellStart < s->Param.TReversal)
                ASSERT_BOOL(s->Out.MotorClose || s->Out.MotorOpen, false, "reverse dwell duration");
            if (s->Out.MotorOpen) { ASSERT_BOOL(s->Out.MotorClose, false, "reverse direction interlock"); g_test_step = 6; return false; }
            break;
    }
    return true;
}
DEFINE_CASE_TEST(05, case05_automated_gate, AutomatedGate_t, 6, inst.Out.MotorOpen && !inst.Out.MotorClose)
