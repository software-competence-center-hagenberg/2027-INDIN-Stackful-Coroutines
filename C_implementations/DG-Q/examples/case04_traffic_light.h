/**
 * @file case04_traffic_light.h
 * @brief Traffic Light Control — Cyclic signal with pedestrian crossing
 * @requirement mapping: Case_Requirements.md -> Section #4
 */

#ifndef CASE04_TRAFFIC_LIGHT_H
#define CASE04_TRAFFIC_LIGHT_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for traffic light */
typedef enum {
    S_GREEN = 0,
    S_YELLOW,
    S_RED
} TrafficLightState_t;

/** Instance structure for Case 04: Traffic Light */
typedef struct {
    struct {
        plc_bool_t PedBtn;
    } In;

    struct {
        plc_bool_t LightRed;
        plc_bool_t LightYellow;
        plc_bool_t LightGreen;
        plc_bool_t PedWalk;
    } Out;

    struct {
        plc_time_t TGreen;
        plc_time_t TYellow;
        plc_time_t TRed;
    } Param;

    struct {
        TrafficLightState_t State;
        plc_time_t T_State;  /* State start timestamp */
    } S;

    cr_t cr;  /* MUST be last */
} TrafficLight_t;

/**
 * @brief Initialize the traffic light controller.
 */
void case04_traffic_light_init(TrafficLight_t *inst);

/**
 * @brief Execute one cyclic scan of the traffic light controller.
 */
void case04_traffic_light_cyclic(TrafficLight_t *inst);

#endif /* CASE04_TRAFFIC_LIGHT_H */
