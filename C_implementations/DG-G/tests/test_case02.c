/** @file test_case02.c
 *  @brief Tank hysteresis, overflow, invalid input, and recovery.
 *  @requirement mapping: Case_Requirements.md -> Section #2
 */
#include "../examples/case02_tank_level.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    TankLevel_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->In.LevelSensor = 15.0f; g_test_step = 1; break;
        case 1: if (s->Out.Pump) { s->In.LevelSensor = 50.0f; g_test_step = 2; } break;
        case 2: ASSERT_BOOL(s->Out.Pump, true, "pump holds in hysteresis band"); s->In.LevelSensor = 85.0f; g_test_step = 3; break;
        case 3: if (!s->Out.Pump) { s->In.LevelSensor = 95.0f; g_test_step = 4; } break;
        case 4: if (s->Out.OverflowAlarm) { ASSERT_BOOL(s->Out.Pump, false, "overflow cuts pump"); s->In.LevelSensor = -5.0f; g_test_step = 5; } break;
        case 5: ASSERT_BOOL(s->Out.OverflowAlarm, true, "invalid sensor alarms"); ASSERT_BOOL(s->Out.Pump, false, "invalid sensor cuts pump"); s->In.LevelSensor = 15.0f; g_test_step = 6; break;
        case 6: if (s->Out.Pump && !s->Out.OverflowAlarm) { g_test_step = 7; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(02, case02_tank_level, TankLevel_t, 7, inst.Out.Pump && !inst.Out.OverflowAlarm)
