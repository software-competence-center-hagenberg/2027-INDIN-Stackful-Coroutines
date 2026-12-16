#include "test_common.h"
#include "../examples/case10_temperature_pid.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case10_temperature_pid_cyclic(p) do { case10_temperature_pid_cyclic(p); TRACE_CASE_SAMPLE("10", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case10_temperature_pid() {
    printf("Running Case #10: Temperature PID...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    TemperaturePID_t pid;
    case10_temperature_pid_init(&pid);
    pid.Param.SetPoint = 100.0f;
    pid.Param.Kp = 2.0f;
    pid.Param.Ki = 0.1f;
    pid.Param.Kd = 0.01f;
    pid.Param.MaxTemp = 150.0f;
    pid.Param.SampleTime = 0.1f;

    // 1. Normal control (Error = 10.0)
    pid.In.Temp = 90.0f;
    case10_temperature_pid_cyclic(&pid);
    ASSERT_BOOL(pid.Out.HeaterPWM > 0.0f, true, "Heater should be active to increase temp");

    // 2. Saturation (Large error -> output clamped)
    pid.In.Temp = 20.0f; // Error = 80.0
    case10_temperature_pid_cyclic(&pid);
    ASSERT_BOOL(pid.Out.HeaterPWM <= 100.0f, true, "Output must be clamped to 100%");

    // 3. Safety Cutoff (Temperature above MaxTemp -> heater off)
    pid.In.Temp = 151.0f;
    case10_temperature_pid_cyclic(&pid);
    ASSERT_REAL(pid.Out.HeaterPWM, 0.0f, 0.01f, "Heater must be OFF when MaxTemp exceeded");

    // 4. Multi-cycle integral windup test (verifies Ki is functional)
    TemperaturePID_t pid2;
    case10_temperature_pid_init(&pid2);
    pid2.Param.SetPoint = 100.0f;
    pid2.Param.Kp = 1.0f;
    pid2.Param.Ki = 0.5f;
    pid2.Param.Kd = 0.0f;
    pid2.Param.MaxTemp = 200.0f;
    pid2.Param.SampleTime = 0.1f;

    pid2.In.Temp = 90.0f; // Sustained error = 10.0
    case10_temperature_pid_cyclic(&pid2);
    float first_output = pid2.Out.HeaterPWM;

    advance_mock_time(100);
    case10_temperature_pid_cyclic(&pid2);
    ASSERT_BOOL(pid2.Out.HeaterPWM > first_output, true,
                "Integral windup: output should increase on 2nd cycle with sustained error");

    // 5. Negative output clamp: temp above setpoint should clamp to 0
    TemperaturePID_t pid3;
    case10_temperature_pid_init(&pid3);
    pid3.Param.SetPoint = 100.0f;
    pid3.Param.Kp = 2.0f;
    pid3.Param.Ki = 0.0f;
    pid3.Param.Kd = 0.0f;
    pid3.Param.MaxTemp = 150.0f;
    pid3.Param.SampleTime = 0.1f;

    pid3.In.Temp = 120.0f; // Error = -20.0, raw output = -40.0
    case10_temperature_pid_cyclic(&pid3);
    ASSERT_REAL(pid3.Out.HeaterPWM, 0.0f, 0.01f, "Negative PID output must clamp to 0%");

    // 6. MaxTemp exact boundary: temp == MaxTemp should force heater off
    TemperaturePID_t pid4;
    case10_temperature_pid_init(&pid4);
    pid4.Param.SetPoint = 100.0f;
    pid4.Param.Kp = 2.0f;
    pid4.Param.Ki = 0.1f;
    pid4.Param.Kd = 0.01f;
    pid4.Param.MaxTemp = 150.0f;
    pid4.Param.SampleTime = 0.1f;

    pid4.In.Temp = 150.0f; // Exactly at MaxTemp
    case10_temperature_pid_cyclic(&pid4);
    ASSERT_REAL(pid4.Out.HeaterPWM, 0.0f, 0.01f, "Heater must be OFF at MaxTemp boundary");

    // 7. Derivative term: verify Kd contributes with changing error
    TemperaturePID_t pid5;
    case10_temperature_pid_init(&pid5);
    pid5.Param.SetPoint = 100.0f;
    pid5.Param.Kp = 0.0f;
    pid5.Param.Ki = 0.0f;
    pid5.Param.Kd = 1.0f;
    pid5.Param.MaxTemp = 200.0f;
    pid5.Param.SampleTime = 0.1f;

    pid5.In.Temp = 90.0f; // error = 10.0, first call
    case10_temperature_pid_cyclic(&pid5);
    float d_first = pid5.Out.HeaterPWM; // Should be 0 (first call, derivative skipped)
    ASSERT_REAL(d_first, 0.0f, 0.01f, "Derivative should be 0 on first call");

    advance_mock_time(100);
    pid5.In.Temp = 95.0f; // error = 5.0, d(error)/dt = (5-10)/0.1 = -50, d_out = 1.0 * -50 = -50
    case10_temperature_pid_cyclic(&pid5);
    // Negative derivative (error decreasing) clamped to 0 by anti-windup
    ASSERT_REAL(pid5.Out.HeaterPWM, 0.0f, 0.01f, "Negative derivative clamped to 0%");

    advance_mock_time(100);
    pid5.In.Temp = 85.0f; // error = 15.0, d(error)/dt = (15-5)/0.1 = 100, d_out = 1.0 * 100 = 100
    case10_temperature_pid_cyclic(&pid5);
    ASSERT_REAL(pid5.Out.HeaterPWM, 100.0f, 0.01f, "Positive derivative clamped to 100%");

    printf("  [PASS] Case #10\n");
    return true;
}


