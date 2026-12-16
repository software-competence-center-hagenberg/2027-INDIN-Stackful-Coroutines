/**
 * @file test_cr_timer_edge_03.c
 * @brief Persistent sequence and exact timer-boundary regression tests
 */
#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case03_motor_stardelta.h"

bool cr_test_timer_edge_03(void)
{
    printf("Running case03 Timer Boundary Tests...\n");
    MotorStarDelta_t motor;
    set_time_provider(mock_time_provider);
    set_mock_time(100);
    case03_motor_stardelta_init(&motor);
    motor.Param.TStar = 1000;
    motor.Param.TDwell = 500;
    motor.In.StartBtn = true;
    case03_motor_stardelta_cyclic(&motor);
    motor.In.StartBtn = false;
    advance_mock_time(999);
    case03_motor_stardelta_cyclic(&motor);
    ASSERT_INT(motor.S.State, S_STAR, "STAR persists after momentary Start releases");
    ASSERT_BOOL(motor.Out.StarCont, true, "Star contactor stays on before the deadline");
    advance_mock_time(1);
    case03_motor_stardelta_cyclic(&motor);
    ASSERT_INT(motor.S.State, S_DWELL, "STAR completes at its deadline");
    ASSERT_BOOL(motor.Out.StarCont || motor.Out.DeltaCont, false, "Both phase contactors off in DWELL");
    advance_mock_time(499);
    case03_motor_stardelta_cyclic(&motor);
    ASSERT_INT(motor.S.State, S_DWELL, "DWELL lasts its full duration");
    advance_mock_time(1);
    case03_motor_stardelta_cyclic(&motor);
    ASSERT_INT(motor.S.State, S_DELTA, "DWELL completes at its deadline");
    ASSERT_BOOL(motor.Out.DeltaCont, true, "Delta contactor turns on");
    motor.In.StopBtn = true;
    case03_motor_stardelta_cyclic(&motor);
    ASSERT_BOOL(motor.Out.MainCont || motor.Out.StarCont || motor.Out.DeltaCont, false,
                "Stop clears all contactors");
    cr_destroy(&motor.cr);
    return true;
}
