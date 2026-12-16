#ifndef CASE20_CAR_WASH_H
#define CASE20_CAR_WASH_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the Automatic Car Wash Station FSM
 */

/**
 * @file case20_car_wash.h
 * @requirement mapping: Case_Requirements.md -> Section #20 Automatic Car Wash Station
 */
typedef enum {
    S_IDLE,
    S_ENTRY,
    S_WASH,
    S_DRY,
    S_EXIT
} CarWashState_t;

/**
 * @brief I/O and Parameter structure for Case #20: Automatic Car Wash Station
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t Veh;       // Vehicle present
        plc_bool_t Curtain;   // Safety curtain (NC: TRUE = Healthy/Clear)
    } In;

    // Outputs
    struct {
        plc_bool_t Spray;     // Water spray actuator
        plc_bool_t Dry;       // Dryer actuator
        plc_bool_t Conv;      // Conveyor motor
    } Out;

    // Parameters
    struct {
        plc_time_t TWash;     // Wash duration (ms)
        plc_time_t TDry;      // Dry duration (ms)
    } Param;

    // Internal State
    struct {
        CarWashState_t State;
        plc_time_t StateTimerStart;
    } S;

    cr_t cr;
} CarWash_t;

/**
 * @brief Cyclic execution function for the Automatic Car Wash Station
 * @param wash Pointer to the car wash instance data
 */
void case20_car_wash_cyclic(CarWash_t *wash);
void case20_car_wash_init(CarWash_t *wash);

#endif // CASE20_CAR_WASH_H