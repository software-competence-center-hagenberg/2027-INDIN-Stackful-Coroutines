/** @file test_case07.c
 *  @brief Silo tare, target alarm and discharge cutoff.
 *  @requirement mapping: Case_Requirements.md -> Section #7
 */
#include "../examples/case07_silo_weighing.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    SiloWeighing_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->Param.Tare = 10.0f; s->Param.Target = 50.0f; s->In.LoadCell = 60.0f; g_test_step = 1; break;
        case 1: if (s->Out.FillAlarm) { ASSERT_REAL(s->S.NetWeight, 50.0f, 0.01f, "tare subtraction"); s->In.CmdDischarge = true; g_test_step = 2; } break;
        case 2: if (s->Out.Discharge) { s->In.LoadCell = 10.0f; g_test_step = 3; } break;
        case 3: if (!s->Out.Discharge) { ASSERT_REAL(s->S.NetWeight, 0.0f, 0.01f, "empty net weight"); g_test_step = 4; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(07, case07_silo_weighing, SiloWeighing_t, 4, !inst.Out.Discharge && inst.S.NetWeight <= 0.1f)
