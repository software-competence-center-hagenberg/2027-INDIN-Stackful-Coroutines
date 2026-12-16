/**
 * @file test_case06.c
 * @brief Tests for Case 06: Pneumatic Cylinder Control
 * @requirement mapping: Case_Requirements.md -> Section #6
 */

#include "test_common.h"
#include "../examples/case06_pneumatic_cylinder.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("06", (PneumaticCylinder_t *)cr_inst(cr));
}

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    PneumaticCylinder_t *inst = (PneumaticCylinder_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: CmdExt → EXTENDING */
            inst->In.CmdExt = true;
            g_test_step = 1;
            break;
        case 1:
            /* Sol ext on, sol ret off, state EXTENDING */
            if (inst->Out.SolExt == true && inst->Out.SolRet == false &&
                inst->S.State == S_EXTENDING) {
                /* Test 3: LimExt reached → IDLE */
                inst->In.LimExt = true;
                g_test_step = 2;
            }
            break;
        case 2:
            /* Sol ext off, state IDLE */
            if (inst->Out.SolExt == false && inst->S.State == S_IDLE) {
                /* Test 4: CmdRet → RETRACTING (cylinder at extended position) */
                inst->In.CmdExt = false;
                inst->In.CmdRet = true;
                inst->In.LimExt = true;   /* Cylinder is extended */
                inst->In.LimRet = false;  /* Not at retracted limit */
                g_test_step = 3;
            }
            break;
        case 3:
            /* Sol ret on, sol ext off, state RETRACTING */
            if (inst->Out.SolRet == true && inst->Out.SolExt == false &&
                inst->S.State == S_RETRACTING) {
                /* Test 5: LimRet reached → IDLE */
                inst->In.LimRet = true;   /* Cylinder reached retracted limit */
                inst->In.LimExt = false;
                g_test_step = 4;
            }
            break;
        case 4:
            /* Sol ret off, state IDLE */
            if (inst->Out.SolRet == false && inst->S.State == S_IDLE) {
                /* Test 6: Timeout during extend → FAULT */
                inst->In.CmdRet = false;
                inst->In.CmdExt = true;
                inst->In.LimExt = false;
                g_test_step = 5;
            }
            break;
        case 5:
            /* State EXTENDING */
            if (inst->S.State == S_EXTENDING) {
                /* Advance past timeout (10000ms) → FAULT */
                g_test_step = 6;
            }
            break;
        case 6:
            /* Timeout: sol ext off, sol ret off, state FAULT */
            if (inst->Out.SolExt == false && inst->Out.SolRet == false &&
                inst->S.State == S_FAULT) {
                /* Test 7: Reset from fault */
                inst->In.CmdExt = false;
                g_test_step = 7;
            }
            break;
        case 7:
            /* Reset: state IDLE */
            if (inst->S.State == S_IDLE) {
                /* Test 8: Timeout during retract → FAULT */
                inst->In.CmdRet = true;
                inst->In.LimRet = false;
                g_test_step = 8;
            }
            break;
        case 8:
            /* State RETRACTING */
            if (inst->S.State == S_RETRACTING) {
                /* Advance past timeout (10000ms) → FAULT */
                g_test_step = 9;
            }
            break;
        case 9:
            /* Retract timeout: state FAULT */
            if (inst->S.State == S_FAULT) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case06_pneumatic_cylinder(void) {
    PneumaticCylinder_t inst;
    case06_pneumatic_cylinder_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (IDLE) ── */
    ASSERT_BOOL(inst.Out.SolExt, false, "Initial: sol ext off");
    ASSERT_BOOL(inst.Out.SolRet, false, "Initial: sol ret off");
    ASSERT_INT(inst.S.State, S_IDLE, "Initial: state IDLE");

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case06_pneumatic_cylinder_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (retract timeout → FAULT) */
    ASSERT_INT(inst.S.State, S_FAULT, "Retract timeout: state FAULT");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


