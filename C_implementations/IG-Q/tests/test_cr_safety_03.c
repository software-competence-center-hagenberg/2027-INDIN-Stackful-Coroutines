/**
 * @file test_cr_safety_03.c
 * @brief Safety override tests for case03 — E-Stop and Overload
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case03_motor_stardelta.h"

bool cr_test_safety_03(void)
{
    printf("Running case03 Safety Override Tests...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    MotorStarDelta_t motor;
    case03_motor_stardelta_init(&motor);
    motor.Param.TStar = 1000;
    motor.Param.TDwell = 500;
    motor.In.EStop = true;
    motor.In.StartBtn = true;
    motor.In.Overload = false;
    case03_motor_stardelta_cyclic(&motor);
    ASSERT_BOOL(motor.Out.MainCont, true, "case03: MainCont ON");
    ASSERT_BOOL(motor.Out.StarCont, true, "case03: StarCont ON");

    /* E-Stop */
    motor.In.EStop = false;
    case03_motor_stardelta_cyclic(&motor);  /* E-Stop -> cr_pool_reset, all OFF */
    ASSERT_BOOL(motor.Out.MainCont, false, "case03: MainCont OFF on E-Stop");
    ASSERT_BOOL(motor.Out.StarCont, false, "case03: StarCont OFF on E-Stop");
    ASSERT_BOOL(motor.Out.DeltaCont, false, "case03: DeltaCont OFF on E-Stop");

    /* Overload */
    set_mock_time(100);
    motor.In.EStop = true;
    motor.In.StartBtn = true;
    case03_motor_stardelta_cyclic(&motor);  /* -> STAR */
    motor.In.Overload = true;
    case03_motor_stardelta_cyclic(&motor);  /* Overload -> cr_pool_reset */
    ASSERT_BOOL(motor.Out.MainCont, false, "case03: MainCont OFF on Overload");
    ASSERT_BOOL(motor.Out.StarCont, false, "case03: StarCont OFF on Overload");
    ASSERT_BOOL(motor.Out.DeltaCont, false, "case03: DeltaCont OFF on Overload");

    printf("  [PASS] case03 Safety Override Tests\n");
    return true;
}
