/**
 * @file test_case02.c
 * @brief Tests for Case 02: Tank Level Control
 * @requirement mapping: Case_Requirements.md -> Section #2
 */

#include "test_common.h"
#include "../examples/case02_tank_level.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("02", (TankLevel_t *)cr_inst(cr));
}

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    TankLevel_t *inst = (TankLevel_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 1: Initial state (level 0 → pump on) */
            inst->In.LevelSensor = 0.0f;
            g_test_step = 1;
            break;
        case 1:
            if (inst->Out.Pump == true && inst->Out.OverflowAlarm == false) {
                /* Test 2: Mid-range (hysteresis band, hold state) */
                inst->In.LevelSensor = 50.0f;
                g_test_step = 2;
            }
            break;
        case 2:
            if (inst->Out.Pump == true && inst->Out.OverflowAlarm == false) {
                /* Test 3: High level (>= HighSet) → pump off */
                inst->In.LevelSensor = 80.0f;
                g_test_step = 3;
            }
            break;
        case 3:
            if (inst->Out.Pump == false && inst->Out.OverflowAlarm == false) {
                /* Test 4: Above high but below critical → pump off, no alarm */
                inst->In.LevelSensor = 90.0f;
                g_test_step = 4;
            }
            break;
        case 4:
            if (inst->Out.Pump == false && inst->Out.OverflowAlarm == false) {
                /* Test 5: Critical high (>= CritHigh) → pump off, alarm */
                inst->In.LevelSensor = 95.0f;
                g_test_step = 5;
            }
            break;
        case 5:
            if (inst->Out.Pump == false && inst->Out.OverflowAlarm == true) {
                /* Test 6: Sensor fault (out of range) → pump off, alarm */
                inst->In.LevelSensor = 150.0f;
                g_test_step = 6;
            }
            break;
        case 6:
            if (inst->Out.Pump == false && inst->Out.OverflowAlarm == true) {
                /* Sensor low fault */
                inst->In.LevelSensor = -5.0f;
                g_test_step = 7;
            }
            break;
        case 7:
            if (inst->Out.Pump == false && inst->Out.OverflowAlarm == true) {
                /* Test 7: Recovery from fault to low level */
                inst->In.LevelSensor = 10.0f;
                g_test_step = 8;
            }
            break;
        case 8:
            if (inst->Out.Pump == true && inst->Out.OverflowAlarm == false) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case02_tank_level(void) {
    TankLevel_t inst;
    case02_tank_level_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case02_tank_level_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (recovery to low level) */
    ASSERT_BOOL(inst.Out.Pump, true, "Recovery low: pump on");
    ASSERT_BOOL(inst.Out.OverflowAlarm, false, "Recovery low: no alarm");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


