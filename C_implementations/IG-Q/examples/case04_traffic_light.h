#ifndef CASE04_TRAFFIC_LIGHT_H
#define CASE04_TRAFFIC_LIGHT_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the Traffic Light Controller FSM
 */

/**
 * @file case04_traffic_light.h
 * @requirement mapping: Case_Requirements.md -> Section #4 Traffic Light Controller
 */
typedef enum {
    S_GREEN,
    S_YELLOW,
    S_RED
} TrafficState_t;

/**
 * @brief I/O and Parameter structure for Case #4: Traffic Light Controller
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t PedBtn;
    } In;

    // Outputs
    struct {
        plc_bool_t LightRed;
        plc_bool_t LightYellow;
        plc_bool_t LightGreen;
        plc_bool_t PedWalk;
    } Out;

    // Parameters
    struct {
        plc_time_t TGreen;  // Nominal Green time (ms)
        plc_time_t TYellow; // Yellow transition time (ms)
        plc_time_t TRed;    // Red time (ms)
    } Param;

    // Internal State
    struct {
        TrafficState_t State;
        plc_time_t StateTimerStart;
    } S;

    cr_t cr;
} TrafficLight_t;

/**
 * @brief Cyclic execution function for the Traffic Light Controller
 * @param tl Pointer to the traffic light instance data
 */
void case04_traffic_light_cyclic(TrafficLight_t *tl);
void case04_traffic_light_init(TrafficLight_t *tl);

#endif // CASE04_TRAFFIC_LIGHT_H