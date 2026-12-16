/**
 * @file case16_oil_separator.h
 * @brief Oil Separator — Linear ramp with vibration trip
 * @requirement mapping: Case_Requirements.md -> Section #16
 */

#ifndef CASE16_OIL_SEPARATOR_H
#define CASE16_OIL_SEPARATOR_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for oil separator (single-state, no FSM) */
typedef enum {
    S_IDLE = 0
} OilSeparatorState_t;

/** Instance structure for Case 16: Oil Separator */
typedef struct {
    struct {
        plc_real_t Speed;   /* RPM */
        plc_real_t Vib;     /* mm/s */
        plc_bool_t Start;
    } In;

    struct {
        plc_real_t Freq;    /* 0-100% */
        plc_bool_t Valve;
    } Out;

    struct {
        plc_real_t Target;     /* RPM */
        plc_real_t VibLimit;   /* mm/s */
    } Param;

    struct {
        OilSeparatorState_t State;
        plc_time_t T_Ramp;
    } S;

    cr_t cr;  /* MUST be last */
} OilSeparator_t;

/**
 * @brief Initialize the oil separator controller.
 */
void case16_oil_separator_init(OilSeparator_t *inst);

/**
 * @brief Execute one cyclic scan of the oil separator controller.
 */
void case16_oil_separator_cyclic(OilSeparator_t *inst);

#endif /* CASE16_OIL_SEPARATOR_H */
