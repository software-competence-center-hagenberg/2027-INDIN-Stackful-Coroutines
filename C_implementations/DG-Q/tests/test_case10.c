/**
 * @file test_case10.c
 * @brief Tests for Case 10: Temperature PID Control
 * @requirement mapping: Case_Requirements.md -> Section #10
 */

#include "test_common.h"
#include "../examples/case10_temperature_pid.h"
#include "../../../D_verification/trace_support/trace_cases.h"

static void trace_observer(cr_t *cr) {
    TRACE_CASE_SAMPLE("10", (TemperaturePid_t *)cr_inst(cr));
}

/* ── Test scan hook: state machine driving the whole test ─────────────── */

static int g_test_step = 0;
static bool g_test_completed;

static bool test_scan_hook(cr_t *cr) {
    TemperaturePid_t *inst = (TemperaturePid_t *)cr_inst(cr);
    advance_mock_time(100);

    switch (g_test_step) {
        case 0:
            /* Test 2: Temp at setpoint → heater near zero */
            inst->In.Temp = 80.0f;
            inst->Param.SetPoint = 80.0f;
            inst->Param.Kp = 5.0f;
            inst->Param.Ki = 0.0f;
            inst->Param.Kd = 0.0f;
            inst->S.Integral = 0.0f;
            inst->S.PrevError = 0.0f;
            inst->S.FirstCall = true;
            g_test_step = 1;
            break;
        case 1:
            /* Heater ~0% */
            if (inst->Out.HeaterPWM < 1.0f) {
                /* Test 3: Temp below setpoint → positive heater output */
                inst->In.Temp = 60.0f;
                inst->S.Integral = 0.0f;
                inst->S.PrevError = 0.0f;
                inst->S.FirstCall = true;
                g_test_step = 2;
            }
            break;
        case 2:
            /* Heater ~100% */
            if (inst->Out.HeaterPWM > 99.0f) {
                /* Test 4: Over-temperature safety → heater off */
                inst->In.Temp = 130.0f;
                inst->Param.MaxTemp = 120.0f;
                inst->S.Integral = 0.0f;
                inst->S.PrevError = 0.0f;
                inst->S.FirstCall = true;
                g_test_step = 3;
            }
            break;
        case 3:
            /* Heater off (over-temp) */
            if (inst->Out.HeaterPWM < 0.01f) {
                /* Test 5: Output clamped to [0, 100] */
                inst->In.Temp = 0.0f;
                inst->Param.SetPoint = 80.0f;
                inst->Param.Kp = 1000.0f;
                inst->Param.MaxTemp = 1000.0f;
                inst->S.Integral = 0.0f;
                inst->S.PrevError = 0.0f;
                inst->S.FirstCall = true;
                g_test_step = 4;
            }
            break;
        case 4:
            /* Heater clamped to max 100% */
            if (inst->Out.HeaterPWM > 99.99f) {
                g_test_completed = true;
                return false;  /* test done */
            }
            break;
    }
    return true;
}

bool test_case10_temperature_pid(void) {
    TemperaturePid_t inst;
    case10_temperature_pid_init(&inst);

    /* Set up mock time */
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    /* ── Test 1: Initial state ── */
    ASSERT_INT(inst.S.State, S_IDLE, "Initial: state IDLE");

    /* Run the whole test in one scheduler pass */
    g_test_step = 0;
    g_test_completed = false;
    inst.cr.on_scan = test_scan_hook;
    inst.cr.trace_scan = trace_observer;
    cr_run_scheduler(&inst.cr, case10_temperature_pid_cyclic);

    bool completed = g_test_completed && inst.cr.scan_count < 100000;
    if (!completed) printf("  Scenario incomplete: step=%d, scans=%d\n", g_test_step, (int)inst.cr.scan_count);

    /* Final assertions (output clamped to [0, 100]) */
    ASSERT_REAL(inst.Out.HeaterPWM, 100.0f, 0.01f, "Clamp: heater max 100%");

    cr_destroy(&inst.cr);
    ASSERT_BOOL(completed, true, "Scenario reached its final step before the scan limit");
    return true;
}


