/**
 * @file test_cr_safety_01.c
 * @brief Safety override tests for case01 — E-Stop and StopBtn
 *
 * E-Stop and StopBtn reset the pool via cr_pool_reset, so the coroutine
 * restarts from the top on the next _cyclic().
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case01_conveyor_belt.h"

bool cr_test_safety_01(void)
{
    printf("Running case01 Safety Override Tests...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    /* E-Stop during RUNNING */
    {
        ConveyorBelt_t belt;
        case01_conveyor_belt_init(&belt);
        belt.Param.JamTimeout = 1000;
        belt.In.EStop = true;
        belt.In.StartBtn = true;
        belt.In.JamSensor = false;
        case01_conveyor_belt_cyclic(&belt);
        ASSERT_BOOL(belt.Out.ConveyorMotor, true,
                    "case01: motor ON when started");

        belt.In.EStop = false;
        case01_conveyor_belt_cyclic(&belt);  /* E-Stop -> cr_pool_reset, motor OFF */
        ASSERT_BOOL(belt.Out.ConveyorMotor, false,
                    "case01: motor OFF on E-Stop");

        belt.In.EStop = true;
        belt.In.StartBtn = true;
        case01_conveyor_belt_cyclic(&belt);  /* restarts -> RUNNING */
        ASSERT_BOOL(belt.Out.ConveyorMotor, true,
                    "case01: motor ON after E-Stop recovery");
    }

    /* StopBtn during RUNNING */
    {
        set_mock_time(100);
        ConveyorBelt_t belt;
        case01_conveyor_belt_init(&belt);
        belt.Param.JamTimeout = 1000;
        belt.In.EStop = true;
        belt.In.StartBtn = true;
        case01_conveyor_belt_cyclic(&belt);
        ASSERT_BOOL(belt.Out.ConveyorMotor, true,
                    "case01 StopBtn: motor ON when started");

        belt.In.StartBtn = false;
        belt.In.StopBtn = true;
        case01_conveyor_belt_cyclic(&belt);  /* StopBtn -> cr_pool_reset */
        ASSERT_BOOL(belt.Out.ConveyorMotor, false,
                    "case01 StopBtn: motor OFF after Stop");

        belt.In.StopBtn = false;
        belt.In.StartBtn = true;
        case01_conveyor_belt_cyclic(&belt);  /* restarts -> RUNNING */
        ASSERT_BOOL(belt.Out.ConveyorMotor, true,
                    "case01 StopBtn: motor ON after restart");
    }

    printf("  [PASS] case01 Safety Override Tests\n");
    return true;
}
