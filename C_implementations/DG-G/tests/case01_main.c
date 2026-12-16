/** @file case01_main.c
 *  @brief Focused Case 1 test runner.
 *  @requirement mapping: Case_Requirements.md -> Section #1
 */
#include <stdbool.h>
#include <stdio.h>
int g_cr_fail_count = 0;
bool test_case01_conveyor_belt(void);
int main(void) {
    bool ok = test_case01_conveyor_belt();
    puts(ok ? "Case 1 PASS" : "Case 1 FAIL");
    return ok ? 0 : 1;
}
