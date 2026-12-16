/**
 * @file cr_common.h
 * @brief Shared macros and types for coroutine-specific test files
 *
 * Extends test_common.h with convenience macros useful across all _cr
 * test files.  Every coroutine test file should include this header.
 */

#ifndef CR_COMMON_H
#define CR_COMMON_H

#include "test_common.h"
#include <float.h>

/* Floating-point assertion with epsilon — used for PLC real comparisons */
#define CR_ASSERT_REAL(actual, expected, epsilon, msg) \
    if ((actual) < (expected) - (epsilon) || (actual) > (expected) + (epsilon)) { \
        printf("  [FAIL] %s: Expected %f, got %f\n", msg, (double)(expected), (double)(actual)); \
        return false; \
    }

/* Assert an array element (for joint arrays, zone arrays, etc.) */
#define CR_ASSERT_REAL_ARR(arr, idx, expected, epsilon, msg) \
    if ((arr)[(idx)] < (expected) - (epsilon) || (arr)[(idx)] > (expected) + (epsilon)) { \
        printf("  [FAIL] %s[%d]: Expected %f, got %f\n", msg, (int)(idx), (double)(expected), (double)(arr)[(idx)]); \
        return false; \
    }

/* Forward declaration of the mock time provider */
plc_time_t mock_time_provider(void);

#endif /* CR_COMMON_H */
