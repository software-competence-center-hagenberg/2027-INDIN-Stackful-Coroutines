#ifndef CASE19_HVAC_AHU_H
#define CASE19_HVAC_AHU_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief I/O and Parameter structure for Case #19: HVAC Air Handling Unit (AHU)
 */

/**
 * @file case19_hvac_ahu.h
 * @requirement mapping: Case_Requirements.md -> Section #19 HVAC Air Handling Unit (AHU)
 */
typedef struct {
    // Inputs
    struct {
        plc_real_t Temp;    // Process Temperature (C)
        plc_real_t Flow;    // Process Airflow (m3/h)
    } In;

    // Outputs
    struct {
        plc_real_t Heat;    // Heater power (0-100%)
        plc_real_t Fan;     // Fan speed (0-100%)
        plc_real_t Damp;    // Damper position (0-100%)
    } Out;

    // Parameters
    struct {
        plc_real_t TSet;       // Temperature setpoint (C)
        plc_real_t FSet;       // Flow setpoint (m3/h)
        plc_real_t CritFlow;   // Minimum safety flow (m3/h)
        
        // Temperature PID Gains
        plc_real_t Kp_T;
        plc_real_t Ki_T;
        plc_real_t Kd_T;
        
        // Flow PID Gains
        plc_real_t Kp_F;
        plc_real_t Ki_F;
        plc_real_t Kd_F;
        
        plc_real_t SampleTime; // Cycle time in seconds
    } Param;

    // Internal State
    struct {
        plc_real_t IntegralT;   // Temp PID integral
        plc_real_t IntegralF;   // Flow PID integral
        plc_real_t PrevErrorT;  // Temp PID previous error
        plc_real_t PrevErrorF;  // Flow PID previous error
        plc_bool_t FirstCallT;  // Temp PID first call flag
        plc_bool_t FirstCallF;  // Flow PID first call flag
    } S;

    cr_t cr;
} HVAC_AHU_t;

/**
 * @brief Cyclic execution function for the HVAC AHU
 * @param ahu Pointer to the HVAC AHU instance data
 */
void case19_hvac_ahu_cyclic(HVAC_AHU_t *ahu);
void case19_hvac_ahu_init(HVAC_AHU_t *ahu);

#endif // CASE19_HVAC_AHU_H