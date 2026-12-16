/** @file test_case12.c
 *  @brief Dose, mix, and valve interlock.
 *  @requirement mapping: Case_Requirements.md -> Section #12
 */
#include "../examples/case12_batch_mixing.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    BatchMixing_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->Param.TMix = 300; s->In.Start = true; g_test_step = 1; break;
        case 1: if (s->S.State == S1_FILL1 && s->Out.V1) { ASSERT_BOOL(s->Out.Mixer || s->Out.V2, false, "fill one interlock"); s->In.Start = false; s->In.Lev1 = true; g_test_step = 2; } break;
        case 2: if (s->S.State == S2_FILL2 && s->Out.V2) { ASSERT_BOOL(s->Out.Mixer || s->Out.V1, false, "fill two interlock"); s->In.Lev2 = true; g_test_step = 3; } break;
        case 3: if (s->S.State == S3_MIX && s->Out.Mixer) { ASSERT_BOOL(s->Out.V1 || s->Out.V2, false, "mixer valve interlock"); g_test_step = 4; } break;
        case 4: if (s->S.State == S4_IDLE && !s->Out.Mixer) { g_test_step = 5; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(12, case12_batch_mixing, BatchMixing_t, 5, inst.S.State == S4_IDLE && !inst.Out.Mixer)
