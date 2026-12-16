/** @file test_case22.c
 *  @brief Two-sensor zone confirmation, latch, and reset.
 *  @requirement mapping: Case_Requirements.md -> Section #22
 */
#include "../examples/case22_fire_alarm.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    FireAlarm_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->In.Smoke[2] = true; g_test_step = 1; break;
        case 1: ASSERT_BOOL(s->Out.Siren, false, "smoke alone is insufficient"); s->In.Heat[2] = true; g_test_step = 2; break;
        case 2: if (s->Out.Siren) { ASSERT_BOOL(s->S.FireConfirmed[2] && s->Out.Doors && s->Out.HVAC_Off, true, "confirmed zone actions"); s->In.Smoke[2] = false; s->In.Heat[2] = false; g_test_step = 3; } break;
        case 3: ASSERT_BOOL(s->Out.Siren, true, "alarm latched until reset"); s->In.Reset = true; g_test_step = 4; break;
        case 4: if (!s->Out.Siren) { g_test_step = 5; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(22, case22_fire_alarm, FireAlarm_t, 5, !inst.Out.Siren)
