#ifndef CASE00_BLINKER_H
#define CASE00_BLINKER_H

/**
 * @file case00_blinker.h
 * @brief Interface for Blinking LED Control
 * @requirement mapping: docs/template/Blinker.md
 */

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the Blinking LED FSM
 */
typedef enum {
    S_ENABLE,
    S_ON,
    S_DISABLE,
    S_OFF
} BlinkerState_t;

/**
 * @brief I/O and Parameter structure for Case #0
 */
typedef struct {
    // Outputs
    struct {
        plc_bool_t Led;
    } Out;

    // Parameters
    struct {
        plc_time_t BlinkTime;
    } Param;

    // Internal State
    struct {
        BlinkerState_t State;
        plc_time_t StateTimer;
    } S;

    cr_t cr;
} Blinker_t;

/**
 * @brief Cyclic execution function for the Blinking LED
 * @param blink Pointer to the blinker instance data
 */
void case00_blinker_cyclic(Blinker_t *blink);
void case00_blinker_init(Blinker_t *blink);

#endif // CASE00_BLINKER_H
