#ifndef CASE25_WIND_TURBINE_H
#define CASE25_WIND_TURBINE_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief I/O and Parameter structure for Case #25: Wind Turbine Yaw & Pitch Control
 */

/**
 * @file case25_wind_turbine.h
 * @requirement mapping: Case_Requirements.md -> Section #25 Wind Turbine Yaw & Pitch Control
 */
typedef struct {
    // Inputs
    struct {
        plc_real_t WindSpd;    // Wind speed (m/s)
        plc_real_t WindDir;    // Wind direction (deg)
        plc_real_t YawPos;     // Current yaw angle (deg)
    } In;

    // Outputs
    struct {
        plc_real_t Yaw;        // Yaw motor speed
        plc_real_t Pitch;      // Pitch angle (deg)
        plc_bool_t Brake;      // Brake actuator
    } Out;

    // Parameters
    struct {
        plc_real_t StormLimit;  // Storm speed threshold (m/s)
        plc_real_t RatedSpd;    // Rated wind speed (m/s)
        plc_real_t Kp_Yaw;      // Yaw proportional gain
    } Param;

    cr_t cr;
} WindTurbine_t;

/**
 * @brief Cyclic execution function for the Wind Turbine Yaw & Pitch Control
 * @param turbine Pointer to the wind turbine instance data
 */
void case25_wind_turbine_cyclic(WindTurbine_t *turbine);
void case25_wind_turbine_init(WindTurbine_t *turbine);

#endif // CASE25_WIND_TURBINE_H