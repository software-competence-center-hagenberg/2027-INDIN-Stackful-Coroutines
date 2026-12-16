/** @file test_case24.c
 *  @brief Pick, place, and joint-limit fault.
 *  @requirement mapping: Case_Requirements.md -> Section #24
 */
#include "../examples/case24_robot_pick_place.h"
#include "scenario.h"
static int g_test_step;
static plc_real_t g_joint_before_fault[3];
static bool test_scan_hook(cr_t *cr) {
    RobotPickPlace_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->In.Obj = true; g_test_step = 1; break;
        case 1: if (s->S.State == S_PICK && s->Out.Vac) { g_test_step = 2; } break;
        case 2: if (s->S.State == S_PLACE && !s->Out.Vac) { for (int i = 0; i < 3; ++i) g_joint_before_fault[i] = s->Out.Joint[i]; s->In.Lim[0] = true; g_test_step = 3; } break;
        case 3: return false;
    }
    return true;
}
DEFINE_CASE_TEST(24, case24_robot_pick_place, RobotPickPlace_t, 3, inst.S.State == S_FAULT && !inst.Out.Vac && inst.Out.Joint[0] == g_joint_before_fault[0] && inst.Out.Joint[1] == g_joint_before_fault[1] && inst.Out.Joint[2] == g_joint_before_fault[2])
