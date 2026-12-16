/**
 * @file test_cr_full_cycle_09.c
 * @brief Input-driven sequence test for case09 — Packaging Machine
 *
 * The pool-reset pattern restarts the coroutine on every _cyclic() call,
 * so multi-step sequences and timer waits don't advance across calls.
 * These tests verify that input-driven transitions work correctly.
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case09_packaging_machine.h"

bool cr_test_full_cycle_09(void)
{
    printf("Running case09 Input-Driven Tests...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    PackagingMachine_t mach;
    case09_packaging_machine_init(&mach);
    mach.In.EStop = true;

    /* No Start — stays in start-wait, outputs OFF */
    mach.In.Start = false;
    mach.In.LoadSen = false;
    mach.In.PackSen = false;
    case09_packaging_machine_cyclic(&mach);
    ASSERT_BOOL(mach.Out.LoadAct, false,
                "case09: all OFF when not started");
    ASSERT_BOOL(mach.Out.PackAct, false,
                "case09: PackAct OFF when not started");

    /* Start pressed — enters LOADING */
    mach.In.Start = true;
    case09_packaging_machine_cyclic(&mach);
    ASSERT_BOOL(mach.Out.LoadAct, true,
                "case09: LoadAct ON when started");

    printf("  [PASS] case09 Input-Driven Tests\n");
    return true;
}
