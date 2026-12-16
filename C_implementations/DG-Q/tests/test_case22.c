/**
 * @file test_case22.c
 * @brief Tests for Case 22: Fire Alarm Control
 * @requirement mapping: Case_Requirements.md -> Section #22
 */

#include "test_common.h"
#include "../examples/case22_fire_alarm.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("22", (FireAlarm_t *)cr_inst(cr));
}

/* ── Scan hook: drives the whole test as a state machine ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    FireAlarm_t *inst = (FireAlarm_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: Smoke only (no heat) → no confirmation */
            inst->In.Smoke[0] = true;
            inst->In.Heat[0] = false;
            g_test_step = 1;
            break;
        case 1:
            ASSERT_BOOL(inst->S.FireConfirmed[0], false, "Smoke only: not confirmed");
            ASSERT_BOOL(inst->Out.Siren, false, "Smoke only: siren off");
            /* Test 3: Smoke AND Heat → confirmed, alarm active */
            inst->In.Heat[0] = true;
            g_test_step = 2;
            break;
        case 2:
            ASSERT_BOOL(inst->S.FireConfirmed[0], true, "Smoke+Heat: confirmed");
            ASSERT_BOOL(inst->Out.Siren, true, "Smoke+Heat: siren on");
            ASSERT_BOOL(inst->Out.Doors, true, "Smoke+Heat: doors on");
            ASSERT_BOOL(inst->Out.HVAC_Off, true, "Smoke+Heat: HVAC off");
            /* Test 4: Second zone also confirmed */
            inst->In.Smoke[2] = true;
            inst->In.Heat[2] = true;
            g_test_step = 3;
            break;
        case 3:
            ASSERT_BOOL(inst->S.FireConfirmed[2], true, "Zone 2: confirmed");
            ASSERT_BOOL(inst->Out.Siren, true, "Zone 2: siren on");
            /* Test 5: Fire cleared but no reset → siren stays on */
            inst->In.Smoke[0] = false;
            inst->In.Heat[0] = false;
            inst->In.Smoke[2] = false;
            inst->In.Heat[2] = false;
            inst->In.Reset = false;
            g_test_step = 4;
            break;
        case 4:
            ASSERT_BOOL(inst->Out.Siren, true, "Cleared no reset: siren stays on");
            ASSERT_BOOL(inst->Out.Doors, false, "Cleared no reset: doors off");
            /* Test 6: Fire cleared + reset → siren off */
            inst->In.Reset = true;
            g_test_step = 5;
            break;
        case 5:
            ASSERT_BOOL(inst->Out.Siren, false, "Cleared + reset: siren off");
            /* Test 7: Active fire ignores reset */
            inst->In.Smoke[1] = true;
            inst->In.Heat[1] = true;
            inst->In.Reset = true;
            g_test_step = 6;
            break;
        case 6:
            ASSERT_BOOL(inst->Out.Siren, true, "Active fire: siren on despite reset");
            g_test_completed = true;
            return false;
    }
    return true;
}

bool test_case22_fire_alarm(void) {
    FireAlarm_t inst;
    case22_fire_alarm_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state (before any scan) ── */
    ASSERT_BOOL(inst.Out.Siren, false, "Initial: siren off");
    ASSERT_BOOL(inst.Out.Doors, false, "Initial: doors off");
    ASSERT_BOOL(inst.Out.HVAC_Off, false, "Initial: HVAC off");
    ASSERT_INT(inst.S.State, S_IDLE, "Initial: state IDLE");

    /* Run the whole test in one scheduler call */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case22_fire_alarm_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


