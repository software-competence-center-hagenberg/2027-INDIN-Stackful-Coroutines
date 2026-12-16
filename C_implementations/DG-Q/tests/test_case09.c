/**
 * @file test_case09.c
 * @brief Tests for Case 09: Packaging Machine Sequence
 * @requirement mapping: Case_Requirements.md -> Section #9
 */

#include "test_common.h"
#include "../examples/case09_packaging_machine.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("09", (PackagingMachine_t *)cr_inst(cr));
}

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    PackagingMachine_t *inst = (PackagingMachine_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: E-Stop active (FALSE) → FAULT, all outputs off */
            inst->In.EStop = false;
            inst->In.Start = true;
            g_test_step = 1;
            break;
        case 1:
            /* E-Stop forces FAULT — loader off, packer off */
            if (inst->S.State == S_FAULT && inst->Out.LoadAct == false &&
                inst->Out.PackAct == false) {
                /* Test 3: Start → LOADING */
                inst->In.EStop = true;
                inst->In.Start = true;
                g_test_step = 2;
            }
            break;
        case 2:
            /* State LOADING, loader on */
            if (inst->S.State == S_LOADING && inst->Out.LoadAct == true) {
                /* Test 4: LoadSen → PACKING */
                inst->In.LoadSen = true;
                g_test_step = 3;
            }
            break;
        case 3:
            /* State PACKING, packer on */
            if (inst->S.State == S_PACKING && inst->Out.PackAct == true) {
                /* Test 5: PackSen → SEALING */
                inst->In.PackSen = true;
                g_test_step = 4;
            }
            break;
        case 4:
            /* State SEALING, sealer on */
            if (inst->S.State == S_SEALING && inst->Out.SealAct == true) {
                /* Test 6: Seal timer (2000ms) → EJECTING */
                g_test_step = 5;
            }
            break;
        case 5:
            /* State EJECTING, ejector on */
            if (inst->S.State == S_EJECTING && inst->Out.EjectAct == true) {
                /* Test 7: SealSen → IDLE */
                inst->In.SealSen = true;
                g_test_step = 6;
            }
            break;
        case 6:
            /* State IDLE, ejector off */
            if (inst->S.State == S_IDLE && inst->Out.EjectAct == false) {
                /* Test 8: E-Stop during running → FAULT */
                inst->In.SealSen = false;
                inst->In.Start = true;
                g_test_step = 7;
            }
            break;
        case 7:
            /* Back to LOADING */
            if (inst->S.State == S_LOADING) {
                inst->In.EStop = false;
                g_test_step = 8;
            }
            break;
        case 8:
            /* E-Stop forces FAULT — loader off */
            if (inst->S.State == S_FAULT && inst->Out.LoadAct == false) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case09_packaging_machine(void) {
    PackagingMachine_t inst;
    case09_packaging_machine_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state ── */
    ASSERT_INT(inst.S.State, S_IDLE, "Initial: state IDLE");
    ASSERT_BOOL(inst.Out.LoadAct, false, "Initial: loader off");

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case09_packaging_machine_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (E-Stop during running → FAULT) */
    ASSERT_INT(inst.S.State, S_FAULT, "E-Stop: state FAULT");
    ASSERT_BOOL(inst.Out.LoadAct, false, "E-Stop: loader off");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


