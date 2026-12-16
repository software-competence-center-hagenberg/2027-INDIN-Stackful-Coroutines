/**
 * @file test_case20.c
 * @brief Tests for Case 20: Car Wash Control
 * @requirement mapping: Case_Requirements.md -> Section #20
 */

#include "test_common.h"
#include "../examples/case20_car_wash.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("20", (CarWash_t *)cr_inst(cr));
}

/* ── Scan hook: drives the whole test as a state machine ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    CarWash_t *inst = (CarWash_t *)cr_inst(cr);
    advance_mock_time(100);

    /* Guard against a stalled state machine: if the expected state is never
     * reached, fail explicitly instead of silently running to the cap. */
    if (cr->scan_count > 200) {
        g_cr_fail_count++;
        printf("  [FAIL] timeout at step %d (state=%d)\n", g_test_step, (int)inst->S.State);
        return false;
    }

    switch (g_test_step) {
        case 0:
            /* Test 2: Curtain open (FALSE) prevents start */
            inst->In.Curtain = false;
            inst->In.Veh = true;
            g_test_step = 1;
            break;
        case 1:
            ASSERT_BOOL(inst->Out.Conv, false, "Curtain: conveyor off");
            ASSERT_INT(inst->S.State, S_IDLE, "Curtain: state IDLE");
            /* Test 3: Vehicle present → ENTRY */
            inst->In.Curtain = true;
            inst->In.Veh = true;
            g_test_step = 2;
            break;
        case 2:
            /* ENTRY→WASH: the step-chain variant needs an extra scan to
             * leave ENTRY, so wait until the state is actually reached. */
            if (inst->S.State == S_WASH) {
                ASSERT_BOOL(inst->Out.Spray, true, "Entry: spray on");
                g_test_step = 3;
            }
            break;
        case 3:
            /* Keep advancing until wash completes */
            if (inst->S.State == S_DRY) {
                ASSERT_BOOL(inst->Out.Spray, false, "Wash: spray off");
                ASSERT_BOOL(inst->Out.Dry, true, "Wash: dry on");
                /* Test 5: Dry completes after TDry (3000ms) */
                g_test_step = 4;
            }
            break;
        case 4:
            /* Keep advancing until dry completes */
            if (inst->S.State == S_EXIT) {
                ASSERT_BOOL(inst->Out.Dry, false, "Dry: dry off");
                ASSERT_BOOL(inst->Out.Conv, true, "Dry: conveyor on");
                /* Test 6: Vehicle leaves → IDLE */
                inst->In.Veh = false;
                g_test_step = 5;
            }
            break;
        case 5:
            if (inst->S.State == S_IDLE) {
                ASSERT_BOOL(inst->Out.Conv, false, "Exit: conveyor off");
                /* Test 7: Vehicle present again → restart cycle */
                inst->In.Veh = true;
                g_test_step = 6;
            }
            break;
        case 6:
            /* Wait for the restarted cycle to reach WASH, then open curtain */
            if (inst->S.State == S_WASH) {
                inst->In.Curtain = false;
                g_test_step = 7;
            }
            break;
        case 7:
            /* Test 7: Curtain opens mid-cycle → reset to IDLE */
            if (inst->S.State == S_IDLE) {
                ASSERT_BOOL(inst->Out.Spray, false, "Curtain: spray off");
                ASSERT_BOOL(inst->Out.Conv, false, "Curtain: conveyor off");
                g_test_completed = true;
                return false;
            }
            break;
    }
    return true;
}

bool test_case20_car_wash(void) {
    CarWash_t inst;
    case20_car_wash_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (before any scan) ── */
    ASSERT_BOOL(inst.Out.Spray, false, "Initial: spray off");
    ASSERT_BOOL(inst.Out.Dry, false, "Initial: dry off");
    ASSERT_BOOL(inst.Out.Conv, false, "Initial: conveyor off");
    ASSERT_INT(inst.S.State, S_IDLE, "Initial: state IDLE");

    /* Run the whole test in one scheduler call */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case20_car_wash_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


