/**
 * @file test_cr_timer_edge_11.c
 * @brief Input-driven tests for case11 — bottle filling in coroutine mode
 */

#include "cr_common.h"
#include "../common/plc_utils.h"
#include "../examples/case11_bottle_filling.h"

bool cr_test_timer_edge_11(void)
{
    printf("Running case11 Input-Driven Transitions...\n");

    set_time_provider(mock_time_provider);
    set_mock_time(100);

    BottleFilling_t fill;
    case11_bottle_filling_init(&fill);
    fill.Param.TFillMax = 1000;
    fill.Param.TRejectWidth = 500;
    fill.In.BottlePres = true;
    fill.In.LevelSen = false;

    case11_bottle_filling_cyclic(&fill);  /* bottle-wait exits -> FILLING, yields in fill timer */
    ASSERT_BOOL(fill.Out.FillValve, true,
                "case11: FillValve ON during FILLING");
    ASSERT_BOOL(fill.Out.Conv, false,
                "case11: Conveyor stopped during fill");

    /* Level sensor reached */
    fill.In.LevelSen = true;
    case11_bottle_filling_cyclic(&fill);  /* FILLING -> VERIFY */
    ASSERT_INT(fill.S.State, S_VERIFY, "case11: VERIFY lasts a scan");
    ASSERT_BOOL(fill.Out.Conv, false, "case11: Conveyor stays off in VERIFY");
    case11_bottle_filling_cyclic(&fill);  /* VERIFY -> RELEASE */
    ASSERT_BOOL(fill.Out.FillValve, false,
                "case11: FillValve OFF when level reached");
    ASSERT_BOOL(fill.Out.Conv, true,
                "case11: Conveyor ON in RELEASE");

    /* Bottle leaves — the suspended sequence advances back to WAIT. */
    fill.In.BottlePres = false;
    case11_bottle_filling_cyclic(&fill);  /* bottle-clear exits -> back to WAIT */
    ASSERT_BOOL(fill.Out.Conv, true,
                "case11: Conveyor ON in WAIT state");
    ASSERT_INT(fill.S.State, S_WAIT, "case11: completed bottle returns to WAIT");
    cr_destroy(&fill.cr);

    printf("  [PASS] case11 Input-Driven Transitions\n");
    return true;
}
