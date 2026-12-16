#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include "test_common.h"

// Forward declarations of all test functions
bool test_case01_conveyor_belt(void);
bool test_case02_tank_level(void);
bool test_case03_motor_stardelta(void);
bool test_case04_traffic_light(void);
bool test_case05_automated_gate(void);
bool test_case06_pneumatic_cylinder(void);
bool test_case07_silo_weighing(void);
bool test_case08_boiler_level(void);
bool test_case09_packaging_machine(void);
bool test_case10_temperature_pid(void);
bool test_case11_bottle_filling(void);
bool test_case12_batch_mixing(void);
bool test_case13_cnc_tool_change(void);
bool test_case14_redundant_pump(void);
bool test_case15_escalator_control(void);
bool test_case16_oil_separator(void);
bool test_case17_high_speed_counter(void);
bool test_case18_elevator_control(void);
bool test_case19_hvac_ahu(void);
bool test_case20_car_wash(void);
bool test_case21_agv_docking(void);
bool test_case22_fire_alarm(void);
bool test_case23_asrs_crane(void);
bool test_case24_robot_pick_place(void);
bool test_case25_wind_turbine(void);

typedef struct {
    const char* name;
    bool (*func)(void);
} TestCase;

int main(int argc, char *argv[]) {
    setvbuf(stdout, NULL, _IONBF, 0);
    int selected_case = 0;
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--case") != 0) {
            fprintf(stderr, "Usage: plc_test_runner [--case 1..25]\n");
            return 2;
        }
        if (strcmp(argv[i], "--case") == 0) {
            char *end = NULL;
            long number = i + 1 < argc ? strtol(argv[++i], &end, 10) : 0;
            if (!end || *end != '\0' || number < 1 || number > 25) {
                fprintf(stderr, "Usage: plc_test_runner [--case 1..25]\n");
                return 2;
            }
            selected_case = (int)number;
        }
    }

    TestCase tests[] = {
        {"Case #1: Conveyor Belt", test_case01_conveyor_belt},
        {"Case #2: Tank Level", test_case02_tank_level},
        {"Case #3: Motor Star-Delta", test_case03_motor_stardelta},
        {"Case #4: Traffic Light", test_case04_traffic_light},
        {"Case #5: Automated Gate", test_case05_automated_gate},
        {"Case #6: Pneumatic Cylinder", test_case06_pneumatic_cylinder},
        {"Case #7: Silo Weighing", test_case07_silo_weighing},
        {"Case #8: Boiler Level", test_case08_boiler_level},
        {"Case #9: Packaging Machine", test_case09_packaging_machine},
        {"Case #10: Temperature PID", test_case10_temperature_pid},
        {"Case #11: Bottle Filling", test_case11_bottle_filling},
        {"Case #12: Batch Mixing", test_case12_batch_mixing},
        {"Case #13: CNC Tool Change", test_case13_cnc_tool_change},
        {"Case #14: Redundant Pump", test_case14_redundant_pump},
        {"Case #15: Escalator Control", test_case15_escalator_control},
        {"Case #16: Oil Separator", test_case16_oil_separator},
        {"Case #17: High-Speed Counter", test_case17_high_speed_counter},
        {"Case #18: Elevator Control", test_case18_elevator_control},
        {"Case #19: HVAC AHU", test_case19_hvac_ahu},
        {"Case #20: Car Wash", test_case20_car_wash},
        {"Case #21: AGV Docking", test_case21_agv_docking},
        {"Case #22: Fire Alarm", test_case22_fire_alarm},
        {"Case #23: ASRS Crane", test_case23_asrs_crane},
        {"Case #24: Robot Pick & Place", test_case24_robot_pick_place},
        {"Case #25: Wind Turbine", test_case25_wind_turbine},
    };

    int total_tests = sizeof(tests) / sizeof(TestCase);

    /* ── Run tests ─────────────────────────────────────────────── */
    printf("=== PLC Examples Test Suite ===\n");
    int passed = 0;
    int executed = 0;
    for (int i = 0; i < total_tests; i++) {
        if (selected_case && i + 1 != selected_case) continue;
        ++executed;
        reset_mock_time();
        if (run_test_in_session(tests[i].func)) {
            passed++;
        } else {
            printf("  [FAIL] %s\n", tests[i].name);
        }
    }
    printf("\nTest Summary: %d/%d passed\n", passed, executed);

    return (passed == executed) ? 0 : 1;
}
