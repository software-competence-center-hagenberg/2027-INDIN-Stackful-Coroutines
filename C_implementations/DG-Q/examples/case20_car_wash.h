/**
 * @file case20_car_wash.h
 * @brief Car Wash Control — Sequential wash/dry cycle with curtain safety
 * @requirement mapping: Case_Requirements.md -> Section #20
 */

#ifndef CASE20_CAR_WASH_H
#define CASE20_CAR_WASH_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for car wash */
typedef enum {
    S_IDLE = 0,
    S_ENTRY,
    S_WASH,
    S_DRY,
    S_EXIT
} CarWashState_t;

/** Instance structure for Case 20: Car Wash Control */
typedef struct {
    struct {
        plc_bool_t Veh;      /* Vehicle present (NC) */
        plc_bool_t Curtain;  /* Safety curtain closed (NC) */
    } In;

    struct {
        plc_bool_t Spray;
        plc_bool_t Dry;
        plc_bool_t Conv;
    } Out;

    struct {
        plc_time_t TWash;  /* Wash duration (ms) */
        plc_time_t TDry;   /* Dry duration (ms) */
    } Param;

    struct {
        CarWashState_t State;
        plc_time_t T_State;  /* Timestamp when current state began */
    } S;

    cr_t cr;  /* MUST be last */
} CarWash_t;

/**
 * @brief Initialize the car wash controller.
 */
void case20_car_wash_init(CarWash_t *inst);

/**
 * @brief Execute one cyclic scan of the car wash controller.
 */
void case20_car_wash_cyclic(CarWash_t *inst);

#endif /* CASE20_CAR_WASH_H */
