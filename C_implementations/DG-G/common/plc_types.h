/** @file plc_types.h
 *  @brief Fixed-width PLC data types.
 *  @requirement mapping: Case_Requirements.md -> Section 1.2
 */
#ifndef PLC_TYPES_H
#define PLC_TYPES_H
#include <stdbool.h>
#include <stdint.h>
/* Match the PLC examples' BOOL, DINT, REAL, and millisecond TIME values. */
typedef bool plc_bool_t;
typedef int32_t plc_int_t;
typedef float plc_real_t;
typedef uint32_t plc_time_t;
#endif
