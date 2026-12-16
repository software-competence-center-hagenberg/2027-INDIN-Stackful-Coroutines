/** @file test_case09.c
 *  @brief Packaging sequence and emergency stop.
 *  @requirement mapping: Case_Requirements.md -> Section #9
 */
#include "../examples/case09_packaging_machine.h"
#include "scenario.h"
static int g_test_step;
static plc_time_t g_eject_started;
static bool test_scan_hook(cr_t *cr) {
    PackagingMachine_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->In.Start = true; g_test_step = 1; break;
        case 1: if (s->Out.LoadAct && s->S.State == S_LOADING) { s->In.Start = false; s->In.LoadSen = true; g_test_step = 2; } break;
        case 2: if (s->Out.PackAct && s->S.State == S_PACKING) { s->In.LoadSen = false; s->In.PackSen = true; g_test_step = 3; } break;
        case 3: if (s->Out.SealAct && s->S.State == S_SEALING) { s->In.PackSen = false; g_test_step = 4; } break;
        case 4: if (s->Out.EjectAct && s->S.State == S_EJECTING) { g_eject_started = g_mock_time_ms; g_test_step = 5; } break;
        case 5:
            ASSERT_BOOL(s->Out.EjectAct && s->S.State == S_EJECTING, true, "ejection waits for SealSen");
            if (g_mock_time_ms - g_eject_started >= 2500u) { s->In.SealSen = true; g_test_step = 6; }
            break;
        case 6: if (s->S.State == S_IDLE && !s->Out.EjectAct) { s->In.SealSen = false; s->In.Start = true; g_test_step = 7; } break;
        case 7: if (s->Out.LoadAct && s->S.State == S_LOADING) { s->In.EStop = false; g_test_step = 8; } break;
        case 8: return false;
    }
    return true;
}
DEFINE_CASE_TEST(09, case09_packaging_machine, PackagingMachine_t, 8, inst.S.State == S_FAULT && !inst.Out.LoadAct && !inst.Out.PackAct && !inst.Out.SealAct && !inst.Out.EjectAct)
