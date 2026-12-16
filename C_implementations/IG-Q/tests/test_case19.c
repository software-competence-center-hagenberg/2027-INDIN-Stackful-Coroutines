#include "test_common.h"
#include "../examples/case19_hvac_ahu.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case19_hvac_ahu_cyclic(p) do { case19_hvac_ahu_cyclic(p); TRACE_CASE_SAMPLE("19", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case19_hvac_ahu() {
    printf("Running Case #19: HVAC AHU...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    HVAC_AHU_t ahu;
    case19_hvac_ahu_init(&ahu);
    ahu.Param.TSet = 22.0f;
    ahu.Param.FSet = 5000.0f;
    ahu.Param.CritFlow = 1000.0f;
    ahu.Param.Kp_T = 2.0f;
    ahu.Param.Kp_F = 0.01f;
    ahu.Param.SampleTime = 0.1f;

    // 1. Temperature control (Cold -> heater active)
    ahu.In.Temp = 18.0f;
    ahu.In.Flow = 5000.0f; // Normal flow
    case19_hvac_ahu_cyclic(&ahu);
    ASSERT_BOOL(ahu.Out.Heat > 0.0f, true, "Heater should be active when cold");

    // 2. Flow control (Low flow -> fan active)
    ahu.In.Flow = 4000.0f;
    case19_hvac_ahu_cyclic(&ahu);
    ASSERT_BOOL(ahu.Out.Fan > 0.0f, true, "Fan should be active to increase flow");

    // 3. Safety Interlock: Low Flow -> heater must be off
    ahu.In.Flow = 500.0f; // Below CritFlow
    case19_hvac_ahu_cyclic(&ahu);
    ASSERT_REAL(ahu.Out.Heat, 0.0f, 0.01f, "Heat must be 0 if flow is below critical");

    // 4. Heat resumes when flow recovers above critical
    ahu.In.Flow = 5000.0f;
    case19_hvac_ahu_cyclic(&ahu);
    ASSERT_BOOL(ahu.Out.Heat > 0.0f, true, "Heat should resume when flow recovers");

    // 5. Multi-cycle integral windup (temperature PID)
    HVAC_AHU_t ahu2;
    case19_hvac_ahu_init(&ahu2);
    ahu2.Param.TSet = 22.0f;
    ahu2.Param.FSet = 5000.0f;
    ahu2.Param.CritFlow = 1000.0f;
    ahu2.Param.Kp_T = 1.0f;
    ahu2.Param.Ki_T = 0.5f;
    ahu2.Param.SampleTime = 0.1f;
    ahu2.In.Temp = 18.0f;
    ahu2.In.Flow = 5000.0f;

    case19_hvac_ahu_cyclic(&ahu2);
    float first_heat = ahu2.Out.Heat;

    advance_mock_time(100);
    case19_hvac_ahu_cyclic(&ahu2);
    ASSERT_BOOL(ahu2.Out.Heat > first_heat, true, "Integral windup: heat should increase on 2nd cycle");

    // 6. Damper output: fully open when flow below setpoint
    HVAC_AHU_t ahu3;
    case19_hvac_ahu_init(&ahu3);
    ahu3.Param.TSet = 22.0f;
    ahu3.Param.FSet = 5000.0f;
    ahu3.Param.CritFlow = 1000.0f;
    ahu3.In.Temp = 22.0f;
    ahu3.In.Flow = 4000.0f; // Below FSet
    case19_hvac_ahu_cyclic(&ahu3);
    ASSERT_REAL(ahu3.Out.Damp, 100.0f, 0.01f, "Damper should be fully open when flow below setpoint");

    // 7. Damper output: closed when flow at/above setpoint
    ahu3.In.Flow = 5000.0f;
    case19_hvac_ahu_cyclic(&ahu3);
    ASSERT_REAL(ahu3.Out.Damp, 0.0f, 0.01f, "Damper should be closed when flow at setpoint");

    // 8. Heat output clamping: PID output must be within [0, 100]
    HVAC_AHU_t ahu4;
    case19_hvac_ahu_init(&ahu4);
    ahu4.Param.TSet = 100.0f;
    ahu4.Param.FSet = 5000.0f;
    ahu4.Param.CritFlow = 1000.0f;
    ahu4.Param.Kp_T = 10.0f;  // High gain to force saturation
    ahu4.Param.Ki_T = 0.0f;
    ahu4.Param.Kd_T = 0.0f;
    ahu4.In.Temp = 10.0f;     // Large error = 90, P = 10*90 = 900
    ahu4.In.Flow = 5000.0f;
    case19_hvac_ahu_cyclic(&ahu4);
    ASSERT_REAL(ahu4.Out.Heat, 100.0f, 0.01f, "Heat must clamp to 100% when PID saturated");

    printf("  [PASS] Case #19\n");
    return true;
}


