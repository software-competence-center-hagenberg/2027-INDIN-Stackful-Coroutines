#include "test_common.h"
#include "../examples/case22_fire_alarm.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case22_fire_alarm_cyclic(p) do { case22_fire_alarm_cyclic(p); TRACE_CASE_SAMPLE("22", (p)); } while (0)

bool test_case22_fire_alarm() {
    printf("Running Case #22: Fire Alarm System...\n");

    FireAlarm_t alarm;
    case22_fire_alarm_init(&alarm);

    // 1. Single sensor (no trigger — dual confirmation required)
    alarm.In.Smoke[0] = true;
    alarm.In.Heat[0] = false;
    case22_fire_alarm_cyclic(&alarm);
    ASSERT_BOOL(alarm.Out.Siren, false, "Siren should not trigger on smoke alone");

    // 2. Zone confirmation (Smoke AND Heat -> fire confirmed)
    alarm.In.Heat[0] = true;
    case22_fire_alarm_cyclic(&alarm);
    ASSERT_BOOL(alarm.Out.Siren, true, "Siren should trigger on zone confirmation");
    ASSERT_BOOL(alarm.Out.Doors, true, "Doors should open on fire confirmation");
    ASSERT_BOOL(alarm.Out.HVAC_Off, true, "HVAC should shutdown on fire confirmation");

    // 3. Reset: spec says ONLY Out_Siren = F on reset
    //    Doors should remain open for evacuation, HVAC should stay off
    //    These are safety outputs that require a SEPARATE manual procedure to clear.
    alarm.In.Smoke[0] = false;
    alarm.In.Heat[0] = false;
    alarm.In.Reset = true;
    case22_fire_alarm_cyclic(&alarm);
    ASSERT_BOOL(alarm.Out.Siren, false, "Siren should stop after reset");
    ASSERT_BOOL(alarm.Out.Doors, true, "Doors should STAY OPEN after reset (spec: only siren clears)");
    ASSERT_BOOL(alarm.Out.HVAC_Off, true, "HVAC should STAY OFF after reset (spec: only siren clears)");

    // 4. Reset should only check FireConfirmed, NOT individual sensors.
    //    If a single smoke sensor stays active but there's no dual confirmation, reset should still work.
    alarm.In.Smoke[0] = true;   // Smoke alone persists (no heat)
    alarm.In.Heat[0] = false;
    alarm.In.Reset = true;
    case22_fire_alarm_cyclic(&alarm);
    ASSERT_BOOL(alarm.Out.Siren, false, "Siren should be clear when only Smoke is active (no FireConfirmed)");

    // 5. Zone 2: verify zones other than zone 0 work
    FireAlarm_t alarm2;
    case22_fire_alarm_init(&alarm2);
    alarm2.In.Smoke[2] = true;
    alarm2.In.Heat[2] = true;
    case22_fire_alarm_cyclic(&alarm2);
    ASSERT_BOOL(alarm2.Out.Siren, true, "Siren should trigger on zone 2 confirmation");
    ASSERT_BOOL(alarm2.Out.Doors, true, "Doors should open on zone 2 fire");
    ASSERT_BOOL(alarm2.Out.HVAC_Off, true, "HVAC should shutdown on zone 2 fire");

    // 6. Multi-zone fire: zones 0 and 3 simultaneously
    FireAlarm_t alarm3;
    case22_fire_alarm_init(&alarm3);
    alarm3.In.Smoke[0] = true;
    alarm3.In.Heat[0] = true;
    alarm3.In.Smoke[3] = true;
    alarm3.In.Heat[3] = true;
    case22_fire_alarm_cyclic(&alarm3);
    ASSERT_BOOL(alarm3.Out.Siren, true, "Siren on multi-zone fire");
    ASSERT_BOOL(alarm3.Out.Doors, true, "Doors open on multi-zone fire");
    ASSERT_BOOL(alarm3.Out.HVAC_Off, true, "HVAC off on multi-zone fire");

    // 7. Zone mix: confirmed fire on zone 1, smoke-only on zone 4
    FireAlarm_t alarm4;
    case22_fire_alarm_init(&alarm4);
    alarm4.In.Smoke[1] = true;
    alarm4.In.Heat[1] = true;  // Zone 1 confirmed fire
    alarm4.In.Smoke[4] = true; // Zone 4 smoke only (no heat)
    case22_fire_alarm_cyclic(&alarm4);
    ASSERT_BOOL(alarm4.Out.Siren, true, "Siren on zone 1 fire (zone 4 smoke-only should not block)");

    // Clear zone 1 fire, keep zone 4 smoke-only, then reset
    alarm4.In.Smoke[1] = false;
    alarm4.In.Heat[1] = false;
    alarm4.In.Reset = true;
    case22_fire_alarm_cyclic(&alarm4);
    ASSERT_BOOL(alarm4.Out.Siren, false, "Siren clears when fire confirmed zone clears (zone 4 smoke-only remains)");

    printf("  [PASS] Case #22\n");
    return true;
}


