#include "test_common.h"
#include "../examples/case11_bottle_filling.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case11_bottle_filling_cyclic(p) do { case11_bottle_filling_cyclic(p); TRACE_CASE_SAMPLE("11", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case11_bottle_filling() {
    printf("Running Case #11: Bottle Filling Station...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    BottleFilling_t fill;
    case11_bottle_filling_init(&fill);

    // 1. WAIT -> FILLING
    fill.In.BottlePres = true;
    case11_bottle_filling_cyclic(&fill);
    ASSERT_INT(fill.S.State, S_FILLING, "Should transition to FILLING");
    ASSERT_BOOL(fill.Out.FillValve, true, "Valve should open");
    ASSERT_BOOL(fill.Out.Conv, false, "Conveyor should stop");

    // 2. FILLING -> VERIFY
    fill.In.LevelSen = true;
    case11_bottle_filling_cyclic(&fill);
    ASSERT_INT(fill.S.State, S_VERIFY, "Should transition to VERIFY");

    // 3. VERIFY -> RELEASE (Good bottle)
    case11_bottle_filling_cyclic(&fill);
    ASSERT_INT(fill.S.State, S_RELEASE, "Should transition to RELEASE");
    ASSERT_BOOL(fill.Out.Conv, true, "Conveyor should restart");

    // 4. Verify Reject Queue (Bad bottle)
    // Let the good bottle leave before presenting the next one. The coroutine
    // program counter is not controlled by writing the FSM's diagnostic enum.
    fill.In.BottlePres = false;
    case11_bottle_filling_cyclic(&fill);
    ASSERT_INT(fill.S.State, S_WAIT, "Good bottle should clear before the next fill");
    fill.In.BottlePres = true;
    case11_bottle_filling_cyclic(&fill); // to FILLING
    fill.In.LevelSen = false; // Never fills
    advance_mock_time(6000);
    case11_bottle_filling_cyclic(&fill); // to VERIFY
    case11_bottle_filling_cyclic(&fill); // to RELEASE

    ASSERT_INT(fill.S.RejectQueue, 1, "Reject queue should increment for timeout");
    ASSERT_BOOL(fill.Out.Reject, true, "Reject arm should activate");

    // 5. RELEASE -> WAIT: BottlePres=false triggers return to WAIT
    fill.In.BottlePres = false;
    case11_bottle_filling_cyclic(&fill);
    ASSERT_INT(fill.S.State, S_WAIT, "Should return to WAIT when bottle passes");
    ASSERT_BOOL(fill.Out.Reject, false, "Reject should be OFF in WAIT");
    ASSERT_BOOL(fill.Out.Conv, true, "Conveyor should run in WAIT");

    // 6. Reject timer expiry: advance past TRejectWidth -> queue decrements
    BottleFilling_t fill2;
    case11_bottle_filling_init(&fill2);
    set_mock_time(0);
    fill2.In.BottlePres = true;
    case11_bottle_filling_cyclic(&fill2); // to FILLING
    fill2.In.LevelSen = false;
    advance_mock_time(6000);
    case11_bottle_filling_cyclic(&fill2); // to VERIFY
    case11_bottle_filling_cyclic(&fill2); // to RELEASE
    ASSERT_INT(fill2.S.RejectQueue, 1, "Reject queue should be 1");

    // RELEASE case body runs, timer initializes
    case11_bottle_filling_cyclic(&fill2);

    // Advance past TRejectWidth (1000ms) -> queue decrements
    advance_mock_time(1100);
    case11_bottle_filling_cyclic(&fill2);
    ASSERT_INT(fill2.S.RejectQueue, 0, "Reject queue should decrement after timer expiry");
    ASSERT_BOOL(fill2.Out.Reject, false, "Reject should be OFF after queue clears");

    // 7. Default switch case — corrupt state recovers to safe state
    fill.S.State = (FillingState_t)999;
    case11_bottle_filling_cyclic(&fill);
    ASSERT_INT(fill.S.State, S_WAIT, "Should recover from invalid state to S_WAIT");

    printf("  [PASS] Case #11\n");
    return true;
}


