/** @file test_case01.c
 *  @brief Shared conveyor belt scenario.
 *  @requirement mapping: Case_Requirements.md -> Section #1
 */
#include "test_common.h"
#include "../common/plc_utils.h"
#include "../examples/case01_conveyor_belt.h"
#include "../../../D_verification/trace_support/trace_case01.h"
static int g_test_step;
static plc_time_t g_jam_started;

static void trace_observer(cr_t *cr) {
    trace_case01_sample((const ConveyorBelt_t *)cr_inst(cr));
}

static bool test_scan_hook(cr_t *cr) {
    ConveyorBelt_t *belt = (ConveyorBelt_t *)cr_inst(cr);
    advance_mock_time(100u);
    switch (g_test_step) {
        case 0:
            belt->In.StartBtn = true;
            g_test_step = 1;
            break;
        case 1:
            if (belt->S.State == S_RUNNING && belt->Out.ConveyorMotor) {
                belt->In.StartBtn = false;
                belt->In.JamSensor = true;
                g_test_step = 2;
            }
            break;
        case 2:
            if (belt->S.JamTimerActive) {
                g_jam_started = g_mock_time_ms;
                g_test_step = 3;
            }
            break;
        case 3:
            ASSERT_BOOL(belt->Out.ConveyorMotor, true, "motor during short jam");
            if (g_mock_time_ms - g_jam_started >= 500u) {
                belt->In.JamSensor = false;
                g_test_step = 4;
            }
            break;
        case 4:
            if (!belt->S.JamTimerActive && belt->Out.ConveyorMotor) {
                belt->In.JamSensor = true;
                g_test_step = 5;
            }
            break;
        case 5:
            if (belt->S.State == S_FAULT) {
                ASSERT_BOOL(belt->Out.ConveyorMotor, false, "motor after jam timeout");
                ASSERT_BOOL(belt->Out.FaultLamp, true, "fault lamp after timeout");
                belt->In.JamSensor = false;
                belt->In.StartBtn = true;
                g_test_step = 6;
            }
            break;
        case 6:
            if (belt->S.State == S_IDLE && !belt->Out.FaultLamp) {
                belt->In.StartBtn = false;
                g_test_step = 7;
            }
            break;
        case 7:
            belt->In.StartBtn = true;
            g_test_step = 8;
            break;
        case 8:
            if (belt->S.State == S_RUNNING && belt->Out.ConveyorMotor) {
                belt->In.EStop = false;
                g_test_step = 9;
            }
            break;
        case 9:
            return false;
    }
    return true;
}

bool test_case01_conveyor_belt(void) {
    ConveyorBelt_t belt;
    set_time_provider(mock_time_provider);
    set_mock_time(0u);
    cr_test_reset();
    case01_conveyor_belt_init(&belt);
    ASSERT_BOOL(belt.Out.ConveyorMotor, false, "initial motor");
    ASSERT_BOOL(belt.Out.FaultLamp, false, "initial fault lamp");
    g_test_step = 0;
    trace_case01_reset();
    belt.cr.on_scan = test_scan_hook;
    belt.cr.trace_scan = trace_observer;
    cr_run_scheduler(&belt.cr, (void (*)(void *))case01_conveyor_belt_cyclic);
    ASSERT_INT(g_test_step, 9, "scenario completed");
    ASSERT_INT(belt.S.State, S_IDLE, "E-stop state");
    ASSERT_BOOL(belt.Out.ConveyorMotor, false, "E-stop motor");
    cr_destroy(&belt.cr);
    set_time_provider(NULL);
    return cr_test_ok();
}


