/**
 * @file test_cr_safety_09.c
 * @brief Safety override tests for case09 — E-Stop
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case09_packaging_machine.h"

bool cr_test_safety_09(void)
{
    printf("Running case09 Safety Override Tests...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    PackagingMachine_t mach;
    case09_packaging_machine_init(&mach);
    mach.In.EStop = true;
    mach.In.Start = true;
    case09_packaging_machine_cyclic(&mach);
    ASSERT_BOOL(mach.Out.LoadAct, true,
                "case09: LoadAct ON when started");

    /* E-Stop */
    mach.In.EStop = false;
    case09_packaging_machine_cyclic(&mach);  /* E-Stop -> cr_pool_reset, all OFF */
    ASSERT_BOOL(mach.Out.LoadAct, false, "case09: LoadAct OFF on E-Stop");
    ASSERT_BOOL(mach.Out.PackAct, false, "case09: PackAct OFF on E-Stop");
    ASSERT_BOOL(mach.Out.SealAct, false, "case09: SealAct OFF on E-Stop");
    ASSERT_BOOL(mach.Out.EjectAct, false, "case09: EjectAct OFF on E-Stop");

    /* Recover */
    mach.In.EStop = true;
    mach.In.Start = true;
    case09_packaging_machine_cyclic(&mach);
    ASSERT_INT(mach.S.State, S_IDLE, "case09: acknowledge FAULT before restarting");
    ASSERT_BOOL(mach.Out.LoadAct, false, "case09: actuators stay off during acknowledgement");
    case09_packaging_machine_cyclic(&mach);
    ASSERT_BOOL(mach.Out.LoadAct, true,
                "case09: LoadAct ON after E-Stop recovery");
    cr_destroy(&mach.cr);

    printf("  [PASS] case09 Safety Override Tests\n");
    return true;
}
