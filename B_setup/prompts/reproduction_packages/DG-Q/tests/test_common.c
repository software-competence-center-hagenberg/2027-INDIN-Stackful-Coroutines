#include "test_common.h"

uint32_t g_mock_time_ms = 0;

void set_mock_time(uint32_t time_ms) {
    g_mock_time_ms = time_ms;
}

void advance_mock_time(uint32_t delta_ms) {
    g_mock_time_ms += delta_ms;
}

void reset_mock_time(void) {
    g_mock_time_ms = 0;
}

plc_time_t mock_time_provider(void) {
    return g_mock_time_ms;
}
