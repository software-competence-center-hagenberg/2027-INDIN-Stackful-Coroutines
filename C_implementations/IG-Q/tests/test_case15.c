#include "test_common.h"
#include "../examples/case15_escalator_control.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case15_escalator_control_cyclic(p) do { case15_escalator_control_cyclic(p); TRACE_CASE_SAMPLE("15", (p)); } while (0)
#include "../common/plc_utils.h"

plc_time_t mock_time_provider(void);

bool test_case15_escalator_control() {
    printf("Running Case #15: Escalator Control...\n");
    set_time_provider(mock_time_provider);
    set_mock_time(0);

    EscalatorControl_t esc;
    case15_escalator_control_init(&esc);
    esc.In.EStop = true;
    esc.In.Dir = true;

    // 1. Run command -> Brake release
    case15_escalator_control_cyclic(&esc);
    ASSERT_BOOL(esc.Out.Brake, true, "Brake should release first");
    ASSERT_BOOL(esc.Out.Motor, false, "Motor should not start immediately");

    // 2. Wait for brake delay
    advance_mock_time(110);
    case15_escalator_control_cyclic(&esc);
    ASSERT_BOOL(esc.Out.Motor, true, "Motor should start after brake delay");

    // 3. Emergency Stop
    esc.In.EStop = false;
    case15_escalator_control_cyclic(&esc);
    ASSERT_BOOL(esc.Out.Motor, false, "Motor must stop on E-Stop");
    ASSERT_BOOL(esc.Out.Brake, false, "Brake must engage on E-Stop");

    // 4. Overload detection -> immediate stop
    EscalatorControl_t esc2;
    case15_escalator_control_init(&esc2);
    esc2.In.EStop = true;
    esc2.In.Dir = true;
    esc2.In.Load = true;
    case15_escalator_control_cyclic(&esc2);
    ASSERT_BOOL(esc2.Out.Motor, false, "Motor must stop on overload");
    ASSERT_BOOL(esc2.Out.Brake, false, "Brake must engage on overload");

    // 5. No direction -> everything off
    EscalatorControl_t esc3;
    case15_escalator_control_init(&esc3);
    esc3.In.EStop = true;
    esc3.In.Dir = false;
    case15_escalator_control_cyclic(&esc3);
    ASSERT_BOOL(esc3.Out.Motor, false, "Motor should be off with no direction");
    ASSERT_BOOL(esc3.Out.Brake, false, "Brake should be off with no direction");

    // 6. E-Stop overrides direction
    EscalatorControl_t esc4;
    case15_escalator_control_init(&esc4);
    esc4.In.EStop = false;
    esc4.In.Dir = true;
    case15_escalator_control_cyclic(&esc4);
    ASSERT_BOOL(esc4.Out.Motor, false, "Motor should be off on E-Stop even with direction");
    ASSERT_BOOL(esc4.Out.Brake, false, "Brake should be off on E-Stop even with direction");

    // 7. Recovery after E-Stop clears
    EscalatorControl_t esc5;
    case15_escalator_control_init(&esc5);
    set_mock_time(0);
    esc5.In.EStop = false;
    esc5.In.Dir = true;
    case15_escalator_control_cyclic(&esc5);
    ASSERT_BOOL(esc5.Out.Motor, false, "Motor off during E-Stop");
    // Release E-Stop
    esc5.In.EStop = true;
    case15_escalator_control_cyclic(&esc5);
    ASSERT_BOOL(esc5.Out.Brake, true, "Brake should release after E-Stop recovery");
    ASSERT_BOOL(esc5.Out.Motor, false, "Motor should not start immediately (brake delay)");
    advance_mock_time(110);
    case15_escalator_control_cyclic(&esc5);
    ASSERT_BOOL(esc5.Out.Motor, true, "Motor should start after brake delay on recovery");

    // 8. Recovery after Overload clears
    EscalatorControl_t esc6;
    case15_escalator_control_init(&esc6);
    set_mock_time(0);
    esc6.In.EStop = true;
    esc6.In.Dir = true;
    esc6.In.Load = true;
    case15_escalator_control_cyclic(&esc6);
    ASSERT_BOOL(esc6.Out.Motor, false, "Motor off during overload");
    // Clear overload
    esc6.In.Load = false;
    case15_escalator_control_cyclic(&esc6);
    ASSERT_BOOL(esc6.Out.Brake, true, "Brake should release after overload recovery");
    advance_mock_time(110);
    case15_escalator_control_cyclic(&esc6);
    ASSERT_BOOL(esc6.Out.Motor, true, "Motor should start after overload recovery");

    printf("  [PASS] Case #15\n");
    return true;
}


