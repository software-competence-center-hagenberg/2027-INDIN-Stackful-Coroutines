#include "test_common.h"
#include "../examples/case08_boiler_level.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case08_boiler_level_cyclic(p) do { case08_boiler_level_cyclic(p); TRACE_CASE_SAMPLE("08", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case08_boiler_level() {
    printf("Running Case #8: Boiler Water Level...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    BoilerLevel_t boiler;
    case08_boiler_level_init(&boiler);
    boiler.Param.SetPoint = 5.0f;
    boiler.Param.Kp = 10.0f;
    boiler.Param.Ki = 0.1f;
    boiler.Param.Kd = 1.0f;
    boiler.Param.CritLow = 1.0f;
    boiler.Param.SampleTime = 0.1f;

    // 1. Normal PID Control (Level below setpoint -> pump active)
    boiler.In.Level = 4.0f;
    case08_boiler_level_cyclic(&boiler);
    ASSERT_BOOL(boiler.Out.PumpSpeed > 0.0f, true, "Pump should be active to raise level");
    ASSERT_BOOL(boiler.Out.PumpSpeed <= 100.0f, true, "Pump speed must be clamped to 100%");

    // 2. Critical Low Override
    boiler.In.Level = 0.5f;
    case08_boiler_level_cyclic(&boiler);
    ASSERT_BOOL(boiler.Out.LowAlarm, true, "Low level alarm should trigger");
    ASSERT_REAL(boiler.Out.PumpSpeed, 100.0f, 0.01f, "Pump should force 100% on critical low");

    // 3. Alarm clears when level recovers above critical
    boiler.In.Level = 2.0f;
    case08_boiler_level_cyclic(&boiler);
    ASSERT_BOOL(boiler.Out.LowAlarm, false, "Alarm should clear when above critical low");

    // 4. Multi-cycle integral windup test (verifies Ki is functional)
    BoilerLevel_t boiler2;
    case08_boiler_level_init(&boiler2);
    boiler2.Param.SetPoint = 5.0f;
    boiler2.Param.Kp = 5.0f;
    boiler2.Param.Ki = 1.0f;
    boiler2.Param.Kd = 0.0f;
    boiler2.Param.SampleTime = 0.1f;
    boiler2.Param.CritLow = 0.0f; // Disable critical low for this test

    boiler2.In.Level = 4.0f; // Sustained error = 1.0
    case08_boiler_level_cyclic(&boiler2);
    float first_output = boiler2.Out.PumpSpeed;

    // Second cycle with same error -> integral accumulates -> output should increase
    advance_mock_time(100);
    case08_boiler_level_cyclic(&boiler2);
    ASSERT_BOOL(boiler2.Out.PumpSpeed > first_output, true,
                "Integral windup: output should increase on 2nd cycle with sustained error");

    // 5. NOTE: Derivative term is now functional (reentrant, per-instance prev_error).
    //    Full derivative tests would require controlled multi-cycle error changes.
    //    The reentrancy fix (Phase 1.5) ensures each PID instance has independent state.

    printf("  [PASS] Case #8\n");
    return true;
}


