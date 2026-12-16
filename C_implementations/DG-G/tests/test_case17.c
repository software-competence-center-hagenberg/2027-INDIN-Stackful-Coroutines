/** @file test_case17.c
 *  @brief Counter scaling, threshold and reset.
 *  @requirement mapping: Case_Requirements.md -> Section #17
 */
#include "../examples/case17_high_speed_counter.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    HighSpeedCounter_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->Param.Scale = 0.5f; s->Param.Target = 10.0f; s->In.Pulses = 10; g_test_step = 1; break;
        case 1: if (s->Out.Length == 5.0f) { ASSERT_BOOL(s->Out.Stopper, false, "below target"); s->In.Pulses = 20; g_test_step = 2; } break;
        case 2: if (s->Out.Stopper) { ASSERT_REAL(s->Out.Length, 10.0f, 0.01f, "scaled target"); s->In.Reset = true; g_test_step = 3; } break;
        case 3: if (s->In.Pulses == 0 && !s->Out.Stopper) { g_test_step = 4; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(17, case17_high_speed_counter, HighSpeedCounter_t, 4, inst.In.Pulses == 0 && !inst.Out.Stopper)
