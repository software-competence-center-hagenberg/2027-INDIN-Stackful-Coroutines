/**
 * @file test_case24.c
 * @brief Tests for Case 24: Robot Pick & Place
 * @requirement mapping: Case_Requirements.md -> Section #24
 */

#include "test_common.h"
#include "../examples/case24_robot_pick_place.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("24", (RobotPickPlace_t *)cr_inst(cr));
}

/* ── Scan hook: drives the whole test as a state machine ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    RobotPickPlace_t *inst = (RobotPickPlace_t *)cr_inst(cr);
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
            /* Test 2: Object present → PICK */
            inst->In.Obj = true;
            g_test_step = 1;
            break;
        case 1:
            ASSERT_INT(inst->S.State, S_PICK, "Object: state PICK");
            ASSERT_BOOL(inst->Out.Vac, true, "Object: vacuum on");
            ASSERT_REAL(inst->Out.Joint[0], 0.0f, 0.001f, "Object: joint 0 at pick pos");
            /* Test 3: After 500ms → PLACE */
            g_test_step = 2;
            break;
        case 2:
            /* Keep advancing until PLACE is reached (500ms pick delay) */
            if (inst->S.State == S_PLACE) {
                ASSERT_BOOL(inst->Out.Vac, false, "500ms: vacuum off");
                ASSERT_REAL(inst->Out.Joint[0], 1.0f, 0.001f, "500ms: joint 0 at place pos");
                /* Test 4: Arrived at place → IDLE */
                g_test_step = 3;
            }
            break;
        case 3:
            /* The step-chain variant stays in PLACE for a few scans before
             * returning to IDLE, so wait until IDLE is actually reached. */
            if (inst->S.State == S_IDLE) {
                /* Test 5: Limit switch tripped → FAULT */
                inst->In.Obj = true;
                g_test_step = 4;
            }
            break;
        case 4:
            /* Wait for the new cycle to reach PICK before tripping the limit. */
            if (inst->S.State == S_PICK) {
                inst->In.Lim[2] = true;
                g_test_step = 5;
            }
            break;
        case 5:
            ASSERT_INT(inst->S.State, S_FAULT, "Limit: state FAULT");
            ASSERT_BOOL(inst->Out.Vac, false, "Limit: vacuum off");
            /* Test 6: Safety zone not clear → FAULT */
            inst->In.Lim[2] = false;
            inst->In.SafetyZone = false;
            g_test_step = 6;
            break;
        case 6:
            ASSERT_INT(inst->S.State, S_FAULT, "Safety zone: state FAULT");
            /* Test 7: Recovery — clear faults, new object → PICK */
            inst->In.SafetyZone = true;
            inst->In.Obj = true;
            g_test_step = 7;
            break;
        case 7:
            /* The step-chain variant needs an extra scan to leave FAULT,
             * so wait until PICK is actually reached. */
            if (inst->S.State == S_PICK) {
                ASSERT_BOOL(inst->Out.Vac, true, "Recovery: vacuum on");
                g_test_completed = true;
                return false;
            }
            break;
        default:
            break;
    }
    return true;
}

bool test_case24_robot_pick_place(void) {
    RobotPickPlace_t inst;
    case24_robot_pick_place_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (before any scan) ── */
    ASSERT_INT(inst.S.State, S_IDLE, "Initial: state IDLE");
    ASSERT_BOOL(inst.Out.Vac, false, "Initial: vacuum off");
    ASSERT_REAL(inst.Out.Joint[0], 0.0f, 0.001f, "Initial: joint 0 at pick pos");

    /* Run the whole test in one scheduler call */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case24_robot_pick_place_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


