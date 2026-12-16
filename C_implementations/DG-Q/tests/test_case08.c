/**
 * @file test_case08.c
 * @brief Tests for Case 08: Boiler Water Level Management
 * @requirement mapping: Case_Requirements.md -> Section #8
 */

#include "test_common.h"
#include "../examples/case08_boiler_level.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("08", (BoilerLevel_t *)cr_inst(cr));
}

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    BoilerLevel_t *inst = (BoilerLevel_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: Level below critical low → alarm + full pump */
            inst->In.Level = 0.1f;
            inst->Param.CritLow = 0.2f;
            g_test_step = 1;
            break;
        case 1:
            /* Low alarm on, pump at 100% */
            if (inst->Out.LowAlarm == true && inst->Out.PumpSpeed > 99.99f) {
                /* Test 3: Level at setpoint → no alarm, pump near zero */
                inst->In.Level = 1.0f;
                inst->Param.SetPoint = 1.0f;
                inst->Param.Kp = 10.0f;
                inst->Param.Ki = 0.0f;
                inst->Param.Kd = 0.0f;
                inst->S.Integral = 0.0f;
                inst->S.PrevError = 0.0f;
                inst->S.FirstCall = true;
                g_test_step = 2;
            }
            break;
        case 2:
            /* No alarm, pump ~0% */
            if (inst->Out.LowAlarm == false && inst->Out.PumpSpeed < 1.0f) {
                /* Test 4: Level below setpoint → positive pump output */
                inst->In.Level = 0.5f;
                inst->S.Integral = 0.0f;
                inst->S.PrevError = 0.0f;
                inst->S.FirstCall = true;
                g_test_step = 3;
            }
            break;
        case 3:
            /* No alarm, pump ~50% */
            if (inst->Out.LowAlarm == false &&
                inst->Out.PumpSpeed > 49.0f && inst->Out.PumpSpeed < 51.0f) {
                /* Test 5: Output clamped to [0, 100] */
                inst->In.Level = 0.0f;
                inst->Param.CritLow = 0.0f;
                inst->Param.Kp = 1000.0f;
                inst->S.Integral = 0.0f;
                inst->S.PrevError = 0.0f;
                inst->S.FirstCall = true;
                g_test_step = 4;
            }
            break;
        case 4:
            /* Pump clamped to max 100% */
            if (inst->Out.PumpSpeed > 99.99f) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case08_boiler_level(void) {
    BoilerLevel_t inst;
    case08_boiler_level_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state ── */
    ASSERT_BOOL(inst.Out.LowAlarm, false, "Initial: no low alarm");
    ASSERT_INT(inst.S.State, S_IDLE, "Initial: state IDLE");

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case08_boiler_level_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (output clamped to [0, 100]) */
    ASSERT_REAL(inst.Out.PumpSpeed, 100.0f, 0.01f, "Clamp: pump max 100%");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}



