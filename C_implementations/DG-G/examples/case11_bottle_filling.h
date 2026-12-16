#ifndef CASE11_BOTTLE_FILLING_H
#define CASE11_BOTTLE_FILLING_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the Bottle Filling Station FSM
 */

/**
 * @file case11_bottle_filling.h
 * @requirement mapping: Case_Requirements.md -> Section #11 Bottle Filling Station
 */
typedef enum {
    S_WAIT,
    S_FILLING,
    S_VERIFY,
    S_RELEASE
} FillingState_t;

/**
 * @brief I/O and Parameter structure for Case #11: Bottle Filling Station
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t BottlePres; // Bottle at filling nozzle
        plc_bool_t LevelSen;   // Filling level reached
    } In;

    // Outputs
    struct {
        plc_bool_t FillValve; // Fill valve actuator
        plc_bool_t Reject;    // Reject arm actuator
        plc_bool_t Conv;      // Conveyor motor
    } Out;

    // Parameters
    struct {
        plc_time_t TFillMax;      // Max filling time before timeout (ms)
        plc_time_t TRejectWidth;  // Duration of the reject pulse (ms)
    } Param;

    // Internal State
    struct {
        FillingState_t State;
        plc_int_t RejectQueue;    // Counter for bottles marked as BAD
        plc_time_t FillTimerStart;
        plc_time_t RejectTimerStart;
    } S;

    cr_t cr;
} BottleFilling_t;

/**
 * @brief Cyclic execution function for the Bottle Filling Station
 * @param filling Pointer to the bottle filling instance data
 */
void case11_bottle_filling_cyclic(BottleFilling_t *filling);
void case11_bottle_filling_init(BottleFilling_t *filling);

#endif // CASE11_BOTTLE_FILLING_H