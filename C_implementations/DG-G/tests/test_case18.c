/** @file test_case18.c
 *  @brief Elevator call, movement, arrival and door interlock.
 *  @requirement mapping: Case_Requirements.md -> Section #18
 */
#include "../examples/case18_elevator_control.h"
#include "scenario.h"
static int g_test_step;
static bool test_scan_hook(cr_t *cr) {
    ElevatorControl_t *s = cr_inst(cr);
    advance_mock_time(100);
    switch (g_test_step) {
        case 0: s->In.Call[3] = true; g_test_step = 1; break;
        case 1: if (s->S.State == S_MOVING && s->Out.Up) { ASSERT_BOOL(s->Out.Down, false, "one travel direction"); s->In.Call[3] = false; s->In.Door = false; g_test_step = 2; } break;
        case 2: if (!s->Out.Up && !s->Out.Down) { s->In.Door = true; s->In.Floor[3] = true; g_test_step = 3; } break;
        case 3: if (s->S.State == S_STOPPING && s->Out.DoorOpen) { ASSERT_BOOL(s->Out.Up || s->Out.Down, false, "motors off at floor"); g_test_step = 4; return false; } break;
    }
    return true;
}
DEFINE_CASE_TEST(18, case18_elevator_control, ElevatorControl_t, 4, !inst.Out.Up && !inst.Out.Down && inst.Out.DoorOpen)
