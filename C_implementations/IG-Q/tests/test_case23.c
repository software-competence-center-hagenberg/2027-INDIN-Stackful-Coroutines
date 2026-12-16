#include "test_common.h"
#include "../examples/case23_asrs_crane.h"
#include "../../../D_verification/trace_support/trace_cases.h"
#define case23_asrs_crane_cyclic(p) do { case23_asrs_crane_cyclic(p); TRACE_CASE_SAMPLE("23", (p)); } while (0)

bool test_case23_asrs_crane() {
    printf("Running Case #23: Warehouse ASRS Crane...\n");
    
    ASRSCrane_t crane;
    case23_asrs_crane_init(&crane);
    crane.Param.TargetX = 10.0f;
    crane.Param.TargetY = 20.0f;
    crane.Param.TargetZ = 5.0f;
    crane.Param.Kp = 1.0f;

    // 1. Move X
    crane.In.X = 0.0f;
    crane.In.Y = 0.0f;
    crane.In.Z = 0.0f;
    case23_asrs_crane_cyclic(&crane);
    ASSERT_BOOL(crane.Out.XM != 0.0f, true, "X motor should be active");
    ASSERT_BOOL(crane.Out.YM == 0.0f, true, "Y motor should wait for X");

    // 2. Move Y
    crane.In.X = 10.0f;
    case23_asrs_crane_cyclic(&crane);
    ASSERT_BOOL(crane.Out.YM != 0.0f, true, "Y motor should be active after X reaches target");

    // 3. Move Z
    crane.In.Y = 20.0f;
    case23_asrs_crane_cyclic(&crane);
    ASSERT_BOOL(crane.Out.ZM != 0.0f, true, "Z motor should be active after Y reaches target");

    // 4. Grip at Z target
    crane.In.Z = 5.0f;
    case23_asrs_crane_cyclic(&crane);
    ASSERT_BOOL(crane.Out.Grip, true, "Gripper should activate at final target");

    // 5. All axes at target — all motors zero, gripper ON
    ASRSCrane_t crane2;
    case23_asrs_crane_init(&crane2);
    crane2.Param.TargetX = 10.0f;
    crane2.Param.TargetY = 20.0f;
    crane2.Param.TargetZ = 5.0f;
    crane2.Param.Kp = 1.0f;
    crane2.In.X = 10.0f;  // Already at X target
    crane2.In.Y = 20.0f;  // Already at Y target
    crane2.In.Z = 5.0f;   // Already at Z target
    case23_asrs_crane_cyclic(&crane2);
    ASSERT_REAL(crane2.Out.XM, 0.0f, 0.01f, "X motor should be zero at target");
    ASSERT_REAL(crane2.Out.YM, 0.0f, 0.01f, "Y motor should be zero at target");
    ASSERT_REAL(crane2.Out.ZM, 0.0f, 0.01f, "Z motor should be zero at target");
    ASSERT_BOOL(crane2.Out.Grip, true, "Gripper ON when all axes at target");

    // 6. Zero-distance move: all targets zero, all positions zero
    ASRSCrane_t crane3;
    case23_asrs_crane_init(&crane3);
    // Defaults: TargetX/Y/Z = 0.0, position already 0.0 from init
    case23_asrs_crane_cyclic(&crane3);
    ASSERT_REAL(crane3.Out.XM, 0.0f, 0.01f, "X motor zero with no distance");
    ASSERT_REAL(crane3.Out.YM, 0.0f, 0.01f, "Y motor zero with no distance");
    ASSERT_REAL(crane3.Out.ZM, 0.0f, 0.01f, "Z motor zero with no distance");
    ASSERT_BOOL(crane3.Out.Grip, true, "Gripper ON when already at zero target");

    // 7. Negative direction: target < position -> negative motor output
    ASRSCrane_t crane4;
    case23_asrs_crane_init(&crane4);
    crane4.Param.TargetX = 0.0f;
    crane4.In.X = 10.0f; // Position ahead of target
    case23_asrs_crane_cyclic(&crane4);
    ASSERT_BOOL(crane4.Out.XM < 0.0f, true, "X motor should be negative when position > target");

    // 8. Gripper OFF when at least one axis is off-target
    ASRSCrane_t crane5;
    case23_asrs_crane_init(&crane5);
    crane5.Param.TargetX = 10.0f;
    crane5.Param.TargetY = 20.0f;
    crane5.Param.TargetZ = 5.0f;
    crane5.In.X = 10.0f;  // X at target
    crane5.In.Y = 20.0f;  // Y at target
    crane5.In.Z = 3.0f;   // Z off target
    case23_asrs_crane_cyclic(&crane5);
    ASSERT_BOOL(crane5.Out.Grip, false, "Gripper should be OFF when Z is off-target");
    ASSERT_BOOL(crane5.Out.ZM != 0.0f, true, "Z motor should be active");

    printf("  [PASS] Case #23\n");
    return true;
}

