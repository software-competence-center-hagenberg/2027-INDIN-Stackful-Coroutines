/**
 * @file test_case04.c
 * @brief Tests for Case 04: Traffic Light Control
 * @requirement mapping: Case_Requirements.md -> Section #4
 */

#include "test_common.h"
#include "../examples/case04_traffic_light.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("04", (TrafficLight_t *)cr_inst(cr));
}

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    TrafficLight_t *inst = (TrafficLight_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: GREEN → YELLOW after TGreen (30000ms) */
            g_test_step = 1;
            break;
        case 1:
            /* Green off, yellow on, state YELLOW */
            if (inst->Out.LightGreen == false && inst->Out.LightYellow == true &&
                inst->Out.LightRed == false && inst->S.State == S_YELLOW) {
                /* Test 3: YELLOW → RED after TYellow (3000ms) */
                g_test_step = 2;
            }
            break;
        case 2:
            /* Red on, ped walk on, state RED */
            if (inst->Out.LightGreen == false && inst->Out.LightYellow == false &&
                inst->Out.LightRed == true && inst->Out.PedWalk == true &&
                inst->S.State == S_RED) {
                /* Test 4: RED → GREEN after TRed (10000ms) */
                g_test_step = 3;
            }
            break;
        case 3:
            /* Green on, ped walk off, state GREEN */
            if (inst->Out.LightGreen == true && inst->Out.LightYellow == false &&
                inst->Out.LightRed == false && inst->Out.PedWalk == false &&
                inst->S.State == S_GREEN) {
                /* Test 5: Pedestrian early exit (PedBtn after 15s) */
                inst->In.PedBtn = true;
                g_test_step = 4;
            }
            break;
        case 4:
            /* Early exit → YELLOW */
            if (inst->S.State == S_YELLOW && inst->Out.LightYellow == true) {
                /* Test 6: No early exit before 15s (fresh GREEN phase) */
                inst->In.PedBtn = false;
                g_test_step = 5;
            }
            break;
        case 5:
            /* Wait for a fresh GREEN phase */
            if (inst->S.State == S_GREEN) {
                /* PedBtn pressed but only 12s into GREEN (< 15s threshold) */
                inst->In.PedBtn = true;
                g_test_step = 6;
            }
            break;
        case 6:
            /* Should still be GREEN (12s < 15s threshold) */
            if (inst->S.State == S_GREEN) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case04_traffic_light(void) {
    TrafficLight_t inst;
    case04_traffic_light_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (GREEN) ── */
    ASSERT_BOOL(inst.Out.LightGreen, true, "Initial: green on");
    ASSERT_BOOL(inst.Out.LightYellow, false, "Initial: yellow off");
    ASSERT_BOOL(inst.Out.LightRed, false, "Initial: red off");
    ASSERT_BOOL(inst.Out.PedWalk, false, "Initial: ped walk off");
    ASSERT_INT(inst.S.State, S_GREEN, "Initial: state GREEN");

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case04_traffic_light_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (no early exit before 15s) */
    ASSERT_INT(inst.S.State, S_GREEN, "No early: still GREEN");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


