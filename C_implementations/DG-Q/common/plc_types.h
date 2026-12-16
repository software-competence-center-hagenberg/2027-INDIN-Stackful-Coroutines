/**
 * @file plc_types.h
 * @brief PLC data type mappings for C implementation
 * @requirement mapping: Case_Requirements.md -> Section 1.2
 */

#ifndef PLC_TYPES_H
#define PLC_TYPES_H

#include <stdbool.h>
#include <stdint.h>

/** PLC BOOL -> C bool */
typedef bool plc_bool_t;

/** PLC INT / DINT -> C int32_t */
typedef int32_t plc_int_t;

/** PLC REAL -> C float */
typedef float plc_real_t;

/** PLC TIME -> C uint32_t (milliseconds) */
typedef uint32_t plc_time_t;

#endif /* PLC_TYPES_H */
