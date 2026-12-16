#include "test_common.h"
#include "../examples/case03_motor_stardelta.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case03_motor_stardelta_cyclic(p) do { case03_motor_stardelta_cyclic(p); TRACE_CASE_SAMPLE("03", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case03_motor_stardelta() {
    printf("Running Case #3: Motor Star-Delta...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    MotorStarDelta_t motor;
    case03_motor_stardelta_init(&motor);
    motor.Param.TStar = 1000;
    motor.Param.TDwell = 500;
    motor.In.EStop = true;

    // 1. Start sequence
    motor.In.StartBtn = true;
    case03_motor_stardelta_cyclic(&motor);
    ASSERT_INT(motor.S.State, S_STAR, "Should start in STAR state");
    ASSERT_BOOL(motor.Out.MainCont, true, "Main contactor ON");
    ASSERT_BOOL(motor.Out.StarCont, true, "Star contactor ON");
    ASSERT_BOOL(motor.Out.DeltaCont, false, "Delta contactor OFF");

    // 2. Transition to DWELL
    advance_mock_time(1100);
    case03_motor_stardelta_cyclic(&motor);
    ASSERT_INT(motor.S.State, S_DWELL, "Should transition to DWELL");
    ASSERT_BOOL(motor.Out.StarCont, false, "Star contactor OFF");
    ASSERT_BOOL(motor.Out.DeltaCont, false, "Delta contactor OFF");

    // 3. Transition to DELTA
    advance_mock_time(600);
    case03_motor_stardelta_cyclic(&motor);
    ASSERT_INT(motor.S.State, S_DELTA, "Should transition to DELTA");
    ASSERT_BOOL(motor.Out.DeltaCont, true, "Delta contactor ON");

    // 4. Emergency Stop
    motor.In.EStop = false;
    case03_motor_stardelta_cyclic(&motor);
    ASSERT_INT(motor.S.State, S_OFF, "Should return to OFF on E-Stop");
    ASSERT_BOOL(motor.Out.MainCont, false, "All outputs OFF");

    // 5. StopBtn during S_DELTA
    MotorStarDelta_t motor2;
    case03_motor_stardelta_init(&motor2);
    set_mock_time(0);
    motor2.Param.TStar = 1000;
    motor2.Param.TDwell = 500;
    motor2.In.EStop = true;
    motor2.In.StartBtn = true;
    case03_motor_stardelta_cyclic(&motor2); // -> S_STAR
    advance_mock_time(1100);
    case03_motor_stardelta_cyclic(&motor2); // -> S_DWELL
    advance_mock_time(600);
    case03_motor_stardelta_cyclic(&motor2); // -> S_DELTA
    ASSERT_INT(motor2.S.State, S_DELTA, "Should be in DELTA");
    motor2.In.StopBtn = true;
    case03_motor_stardelta_cyclic(&motor2);
    ASSERT_INT(motor2.S.State, S_OFF, "Should return to OFF on StopBtn");
    ASSERT_BOOL(motor2.Out.MainCont, false, "Main contactor OFF");
    ASSERT_BOOL(motor2.Out.StarCont, false, "Star contactor OFF");
    ASSERT_BOOL(motor2.Out.DeltaCont, false, "Delta contactor OFF");

    // 6. Overload during S_STAR
    MotorStarDelta_t motor3;
    case03_motor_stardelta_init(&motor3);
    motor3.Param.TStar = 1000;
    motor3.Param.TDwell = 500;
    motor3.In.EStop = true;
    motor3.In.StartBtn = true;
    case03_motor_stardelta_cyclic(&motor3); // -> S_STAR
    motor3.In.Overload = true;
    case03_motor_stardelta_cyclic(&motor3);
    ASSERT_INT(motor3.S.State, S_OFF, "Should return to OFF on Overload");
    ASSERT_BOOL(motor3.Out.MainCont, false, "Main contactor OFF on overload");

    // 7. Default switch case — corrupt state recovers to safe state
    motor.S.State = (MotorState_t)999;
    motor.In.StopBtn = false;
    motor.In.Overload = false;
    motor.In.EStop = true;
    case03_motor_stardelta_cyclic(&motor);
    ASSERT_INT(motor.S.State, S_OFF, "Should recover from invalid state to OFF");
    ASSERT_BOOL(motor.Out.MainCont, false, "MainCont must be OFF after state recovery");
    ASSERT_BOOL(motor.Out.StarCont, false, "StarCont must be OFF after state recovery");
    ASSERT_BOOL(motor.Out.DeltaCont, false, "DeltaCont must be OFF after state recovery");

    printf("  [PASS] Case #3\n");
    return true;
}

