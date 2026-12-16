/** @file test_case19.c
 *  @brief HVAC dual control and low-flow heater interlock.
 *  @requirement mapping: Case_Requirements.md -> Section #19
 */
#include "../examples/case19_hvac_ahu.h"
#ifndef USE_COROUTINE
/* Match the coroutine's initial task slice before the scripted scans. */
#define SCENARIO_TEST_SETUP(inst, function) function##_cyclic(&(inst))
#endif
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    HVAC_AHU_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->In.Temp = s->Param.TSet - 5.0f; s->In.Flow = s->Param.CritFlow + 100.0f; g_test_step = 1; break;
        case 1: if (s->Out.Heat > 0.0f && s->Out.Fan > 0.0f) { ASSERT_BOOL(s->Out.Heat <= 100.0f && s->Out.Fan <= 100.0f, true, "PID outputs clamped"); s->In.Flow = s->Param.CritFlow - 1.0f; g_test_step = 2; } break;
        case 2: if (s->Out.Heat == 0.0f) { ASSERT_BOOL(s->Out.Fan >= 0.0f, true, "fan remains controlled"); g_test_step = 3; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(19, case19_hvac_ahu, HVAC_AHU_t, 3, inst.Out.Heat == 0.0f)
