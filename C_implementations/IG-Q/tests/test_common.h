#ifndef TEST_COMMON_H
#define TEST_COMMON_H

#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include "../common/plc_types.h"

// Global mock time for all tests
extern uint32_t g_mock_time_ms;
void set_mock_time(uint32_t time_ms);
void advance_mock_time(uint32_t delta_ms);
void reset_mock_time(void);

/* Runs a complete test with the original backend's scan frames alive. */
bool run_test_in_session(bool (*test)(void));

// Assertion macros for clean test reporting
#define ASSERT_BOOL(actual, expected, msg) \
    if ((actual) != (expected)) { \
        printf("  [FAIL] %s: Expected %s, got %s\n", msg, (expected) ? "TRUE" : "FALSE", (actual) ? "TRUE" : "FALSE"); \
        return false; \
    }

#define ASSERT_REAL(actual, expected, epsilon, msg) \
    if ((actual) < (expected) - (epsilon) || (actual) > (expected) + (epsilon)) { \
        printf("  [FAIL] %s: Expected %f, got %f\n", msg, (double)expected, (double)actual); \
        return false; \
    }

#define ASSERT_INT(actual, expected, msg) \
    if ((actual) != (expected)) { \
        printf("  [FAIL] %s: Expected %d, got %d\n", msg, (int)expected, (int)actual); \
        return false; \
    }

#endif // TEST_COMMON_H
