#ifndef PLC_TYPES_H
#define PLC_TYPES_H

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Global data type mappings as per Engineering Specification v3.0
 */
typedef bool    plc_bool_t;
typedef int32_t plc_int_t;
typedef float   plc_real_t;
typedef uint32_t plc_time_t; // Milliseconds

#endif // PLC_TYPES_H