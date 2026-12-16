/**
 * @file case11_bottle_filling.h
 * @brief Bottle Filling Station — Sequential filling with reject tracking
 * @requirement mapping: Case_Requirements.md -> Section #11
 */

#ifndef CASE11_BOTTLE_FILLING_H
#define CASE11_BOTTLE_FILLING_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for bottle filling */
typedef enum {
    S_WAIT = 0,
    S_FILLING,
    S_VERIFY,
    S_RELEASE
} BottleFillingState_t;

/** Instance structure for Case 11: Bottle Filling Station */
typedef struct {
    struct {
        plc_bool_t BottlePres;
        plc_bool_t LevelSen;
    } In;

    struct {
        plc_bool_t FillValve;
        plc_bool_t Reject;
        plc_bool_t Conv;
    } Out;

    struct {
        plc_time_t VerifyTimeout;
    } Param;

    struct {
        BottleFillingState_t State;
        plc_int_t RejectQueue;
        plc_time_t T_Fill;
    } S;

    cr_t cr;  /* MUST be last */
} BottleFilling_t;

/**
 * @brief Initialize the bottle filling controller.
 */
void case11_bottle_filling_init(BottleFilling_t *inst);

/**
 * @brief Execute one cyclic scan of the bottle filling controller.
 */
void case11_bottle_filling_cyclic(BottleFilling_t *inst);

#endif /* CASE11_BOTTLE_FILLING_H */
