#include "test_common.h"
#include "../examples/case02_tank_level.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case02_tank_level_cyclic(p) do { case02_tank_level_cyclic(p); TRACE_CASE_SAMPLE("02", (p)); } while (0)

bool test_case02_tank_level() {
    printf("Running Case #2: Tank Level Control...\n");
    
    TankLevel_t tank;
    case02_tank_level_init(&tank);
    tank.Param.LowSet = 20.0f;
    tank.Param.HighSet = 80.0f;
    tank.Param.CritHigh = 95.0f;

    // 1. Level low -> Pump ON
    tank.In.LevelSensor = 15.0f;
    case02_tank_level_cyclic(&tank);
    ASSERT_BOOL(tank.Out.Pump, true, "Pump should start below LowSet");

    // 2. Level rising -> Pump stays ON (Hysteresis)
    tank.In.LevelSensor = 50.0f;
    case02_tank_level_cyclic(&tank);
    ASSERT_BOOL(tank.Out.Pump, true, "Pump should stay ON until HighSet");

    // 3. Level high -> Pump OFF
    tank.In.LevelSensor = 85.0f;
    case02_tank_level_cyclic(&tank);
    ASSERT_BOOL(tank.Out.Pump, false, "Pump should stop above HighSet");

    // 4. Critical High -> Overflow Alarm
    tank.In.LevelSensor = 96.0f;
    case02_tank_level_cyclic(&tank);
    ASSERT_BOOL(tank.Out.OverflowAlarm, true, "Overflow alarm should trigger");
    ASSERT_BOOL(tank.Out.Pump, false, "Pump must be OFF on overflow");

    // 5. Out of range -> Error
    tank.In.LevelSensor = 110.0f;
    case02_tank_level_cyclic(&tank);
    ASSERT_BOOL(tank.Out.OverflowAlarm, true, "Overflow alarm should trigger on sensor error");

    // 6. Negative sensor value -> Overflow Alarm
    tank.In.LevelSensor = -5.0f;
    case02_tank_level_cyclic(&tank);
    ASSERT_BOOL(tank.Out.OverflowAlarm, true, "Overflow alarm should trigger on negative sensor");
    ASSERT_BOOL(tank.Out.Pump, false, "Pump must be OFF on negative sensor");

    // 7. Alarm clears when level drops below CritHigh
    tank.In.LevelSensor = 70.0f;
    case02_tank_level_cyclic(&tank);
    ASSERT_BOOL(tank.Out.OverflowAlarm, false, "Overflow alarm should clear below CritHigh");

    // 8. Pump re-starts when level drops below LowSet after being above HighSet
    tank.In.LevelSensor = 85.0f; // Above HighSet, pump OFF
    case02_tank_level_cyclic(&tank);
    ASSERT_BOOL(tank.Out.Pump, false, "Pump should be OFF above HighSet");
    tank.In.LevelSensor = 15.0f; // Below LowSet, pump should restart
    case02_tank_level_cyclic(&tank);
    ASSERT_BOOL(tank.Out.Pump, true, "Pump should restart below LowSet");

    // 9. Exact boundary: Level == LowSet (20.0)
    TankLevel_t tank2;
    case02_tank_level_init(&tank2);
    tank2.Param.LowSet = 20.0f;
    tank2.Param.HighSet = 80.0f;
    tank2.Param.CritHigh = 95.0f;
    tank2.In.LevelSensor = 20.0f; // Exactly at LowSet
    case02_tank_level_cyclic(&tank2);
    ASSERT_BOOL(tank2.Out.Pump, true, "Pump should be ON at exact LowSet boundary");

    // 10. Exact boundary: Level == HighSet (80.0)
    tank2.In.LevelSensor = 80.0f; // Exactly at HighSet
    case02_tank_level_cyclic(&tank2);
    ASSERT_BOOL(tank2.Out.Pump, false, "Pump should be OFF at exact HighSet boundary");

    // 11. Exact boundary: Level == CritHigh (95.0)
    tank2.In.LevelSensor = 95.0f; // Exactly at CritHigh
    case02_tank_level_cyclic(&tank2);
    ASSERT_BOOL(tank2.Out.OverflowAlarm, true, "Overflow alarm should trigger at exact CritHigh boundary");

    printf("  [PASS] Case #2\n");
    return true;
}

