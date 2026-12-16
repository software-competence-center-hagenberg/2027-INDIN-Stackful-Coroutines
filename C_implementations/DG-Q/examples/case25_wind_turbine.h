/**
 * @file case25_wind_turbine.h
 * @brief Wind Turbine Control — Yaw, pitch, and storm protection
 * @requirement mapping: Case_Requirements.md -> Section #25
 */

#ifndef CASE25_WIND_TURBINE_H
#define CASE25_WIND_TURBINE_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for wind turbine (single-state, no FSM) */
typedef enum {
    S_IDLE = 0
} WindTurbineState_t;

/** Instance structure for Case 25: Wind Turbine Control */
typedef struct {
    struct {
        plc_real_t WindSpd;  /* Wind speed (m/s) */
        plc_real_t WindDir;  /* Wind direction (deg) */
        plc_real_t YawPos;   /* Current yaw position (deg) */
    } In;

    struct {
        plc_real_t Yaw;    /* Yaw motor command */
        plc_real_t Pitch;  /* Blade pitch (deg) */
        plc_bool_t Brake;
    } Out;

    struct {
        plc_real_t StormLimit;  /* Storm wind speed limit (m/s) */
        plc_real_t RatedSpd;    /* Rated wind speed (m/s) */
        plc_real_t Kp_Yaw;      /* Yaw proportional gain */
    } Param;

    struct {
        WindTurbineState_t State;
    } S;

    cr_t cr;  /* MUST be last */
} WindTurbine_t;

/**
 * @brief Initialize the wind turbine controller.
 */
void case25_wind_turbine_init(WindTurbine_t *inst);

/**
 * @brief Execute one cyclic scan of the wind turbine controller.
 */
void case25_wind_turbine_cyclic(WindTurbine_t *inst);

#endif /* CASE25_WIND_TURBINE_H */
