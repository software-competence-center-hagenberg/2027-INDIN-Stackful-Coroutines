/**
 * @file test_cr_timer_edge_06.c
 * @brief Persistent sequence and exact timer-boundary regression tests
 */
#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case06_pneumatic_cylinder.h"

bool cr_test_timer_edge_06(void)
{
    printf("Running case06 Timer Boundary Tests...\n");
    PneumaticCylinder_t cyl;
    set_time_provider(mock_time_provider);
    set_mock_time(100);
    case06_pneumatic_cylinder_init(&cyl);
    cyl.Param.TTimeout = 2000;
    cyl.In.CmdExt = true;
    case06_pneumatic_cylinder_cyclic(&cyl);
    ASSERT_INT(cyl.S.State, S_EXTENDING, "Extend command starts extension");
    cyl.In.CmdExt = false;
    case06_pneumatic_cylinder_cyclic(&cyl);
    ASSERT_BOOL(cyl.Out.SolExt, true, "Motion persists until its limit or timeout");
    cyl.In.LimExt = true;
    case06_pneumatic_cylinder_cyclic(&cyl);
    ASSERT_INT(cyl.S.State, S_IDLE, "Extension limit completes the motion");
    ASSERT_BOOL(cyl.Out.SolExt, false, "Extension solenoid clears at its limit");

    cyl.In.CmdRet = true;
    case06_pneumatic_cylinder_cyclic(&cyl);
    ASSERT_INT(cyl.S.State, S_RETRACTING, "Retract starts after extension completes");
    advance_mock_time(1999);
    case06_pneumatic_cylinder_cyclic(&cyl);
    ASSERT_BOOL(cyl.Out.SolRet, true, "Retract stays active before timeout");
    advance_mock_time(1);
    case06_pneumatic_cylinder_cyclic(&cyl);
    ASSERT_INT(cyl.S.State, S_FAULT, "Retract faults at the exact deadline");
    ASSERT_BOOL(cyl.Out.SolExt || cyl.Out.SolRet, false, "Timeout clears both solenoids");
    cyl.In.CmdRet = false;
    case06_pneumatic_cylinder_cyclic(&cyl);
    ASSERT_INT(cyl.S.State, S_IDLE, "Released commands acknowledge the fault");
    cr_destroy(&cyl.cr);
    return true;
}
