#include "test_common.h"
#include "../examples/case16_oil_separator.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case16_oil_separator_cyclic(p) do { case16_oil_separator_cyclic(p); TRACE_CASE_SAMPLE("16", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case16_oil_separator() {
    printf("Running Case #16: Oil Separator...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    OilSeparator_t sep;
    case16_oil_separator_init(&sep);
    sep.Param.Target = 3000.0f;
    sep.Param.VibLimit = 5.0f;
    sep.Param.RampDuration = 60000;

    // 1. Start Ramp
    sep.In.Start = true;
    sep.In.Vib = 0.0f;
    case16_oil_separator_cyclic(&sep);
    ASSERT_BOOL(sep.Out.Freq > 0.0f, true, "Frequency should start increasing");

    // 2. Frequency increases during ramp
    float first_freq = sep.Out.Freq;
    advance_mock_time(30000); // Half of ramp duration
    case16_oil_separator_cyclic(&sep);
    ASSERT_BOOL(sep.Out.Freq > first_freq, true, "Frequency should increase during ramp");

    // 3. Reach target for valve (within 50 RPM of target)
    sep.In.Speed = 2960.0f;
    case16_oil_separator_cyclic(&sep);
    ASSERT_BOOL(sep.Out.Valve, true, "Valve should open near target speed");

    // 4. Vibration Trip
    sep.In.Vib = 6.0f; // Above limit
    case16_oil_separator_cyclic(&sep);
    ASSERT_REAL(sep.Out.Freq, 0.0f, 0.01f, "Freq must be 0 on vibration trip");
    ASSERT_BOOL(sep.Out.Valve, false, "Valve must close on trip");

    // 5. Trip recovery: new Start command should restart
    sep.In.Vib = 0.0f;
    sep.In.Start = true;
    case16_oil_separator_cyclic(&sep);
    ASSERT_BOOL(sep.Out.Freq > 0.0f, true, "Frequency should restart after trip recovery");

    // 6. Valve closes when speed is below target range
    OilSeparator_t sep2;
    case16_oil_separator_init(&sep2);
    sep2.Param.Target = 3000.0f;
    sep2.In.Start = true;
    sep2.In.Speed = 2500.0f; // Well below target
    case16_oil_separator_cyclic(&sep2);
    ASSERT_BOOL(sep2.Out.Valve, false, "Valve should be off when speed is below target");

    // 7. Ramp completion: Freq reaches 100% after RampDuration
    OilSeparator_t sep3;
    case16_oil_separator_init(&sep3);
    sep3.Param.Target = 3000.0f;
    sep3.Param.RampDuration = 60000;
    sep3.In.Start = true;
    sep3.In.Vib = 0.0f;
    set_mock_time(0);
    case16_oil_separator_cyclic(&sep3); // Timer initializes
    advance_mock_time(61000); // Past RampDuration
    case16_oil_separator_cyclic(&sep3);
    ASSERT_REAL(sep3.Out.Freq, 100.0f, 0.1f, "Freq should reach 100% after ramp completes");

    // 8. Stop command: Start=false → Freq=0, RampTimerStart=0
    sep3.In.Start = false;
    case16_oil_separator_cyclic(&sep3);
    ASSERT_REAL(sep3.Out.Freq, 0.0f, 0.01f, "Freq should be 0 when Start is released");
    ASSERT_INT(sep3.S.RampTimerStart, 0, "RampTimerStart should reset on stop");

    printf("  [PASS] Case #16\n");
    return true;
}


