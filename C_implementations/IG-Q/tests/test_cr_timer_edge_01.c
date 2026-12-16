/**
 * @file test_cr_timer_edge_01.c
 * @brief Persistent sequence and exact timer-boundary regression tests
 */
#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case01_conveyor_belt.h"

bool cr_test_timer_edge_01(void)
{
    printf("Running case01 Timer Boundary Tests...\n");
    ConveyorBelt_t belt;
    set_time_provider(mock_time_provider);
    set_mock_time(100);
    case01_conveyor_belt_init(&belt);
    belt.Param.JamTimeout = 1000;
    belt.In.StartBtn = true;
    case01_conveyor_belt_cyclic(&belt);
    belt.In.StartBtn = false;
    case01_conveyor_belt_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_RUNNING, "Start release must preserve the running latch");

    belt.In.JamSensor = true;
    case01_conveyor_belt_cyclic(&belt);
    advance_mock_time(999);
    case01_conveyor_belt_cyclic(&belt);
    ASSERT_BOOL(belt.Out.ConveyorMotor, true, "Motor stays on before the jam deadline");
    advance_mock_time(1);
    case01_conveyor_belt_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_FAULT, "Jam expires at the exact deadline");
    ASSERT_BOOL(belt.Out.ConveyorMotor, false, "Motor stops on jam timeout");

    belt.In.JamSensor = false;
    belt.In.StartBtn = true;
    case01_conveyor_belt_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_IDLE, "Reset acknowledges the fault");
    case01_conveyor_belt_cyclic(&belt);
    ASSERT_INT(belt.S.State, S_RUNNING, "New start resumes operation");
    cr_destroy(&belt.cr);
    return true;
}
