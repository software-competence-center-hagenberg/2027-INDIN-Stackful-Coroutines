/** @file test_case06.c
 *  @brief Cylinder completion and movement timeout.
 *  @requirement mapping: Case_Requirements.md -> Section #6
 */
#include "../examples/case06_pneumatic_cylinder.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    PneumaticCylinder_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->Param.TTimeout = 400; s->In.CmdExt = true; g_test_step = 1; break;
        case 1: if (s->S.State == S_EXTENDING) { ASSERT_BOOL(s->Out.SolExt && !s->Out.SolRet, true, "extend solenoid"); s->In.CmdExt = false; s->In.LimExt = true; g_test_step = 2; } break;
        case 2: if (s->S.State == S_IDLE && !s->Out.SolExt) { s->In.CmdRet = true; g_test_step = 3; } break;
        case 3: if (s->S.State == S_RETRACTING) { ASSERT_BOOL(s->Out.SolRet && !s->Out.SolExt, true, "retract solenoid"); s->In.CmdRet = false; g_test_step = 4; } break;
        case 4: if (s->S.State == S_FAULT) { ASSERT_BOOL(s->Out.SolRet || s->Out.SolExt, false, "timeout deenergizes solenoids"); g_test_step = 5; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(06, case06_pneumatic_cylinder, PneumaticCylinder_t, 5, inst.S.State == S_FAULT && !inst.Out.SolExt && !inst.Out.SolRet)
