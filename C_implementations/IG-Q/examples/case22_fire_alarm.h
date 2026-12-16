#ifndef CASE22_FIRE_ALARM_H
#define CASE22_FIRE_ALARM_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief I/O and Parameter structure for Case #22: Fire Alarm System with Zone Control
 */

/**
 * @file case22_fire_alarm.h
 * @requirement mapping: Case_Requirements.md -> Section #22 Fire Alarm System with Zone Control
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t Smoke[5];    // Smoke sensors for 5 zones
        plc_bool_t Heat[5];     // Heat sensors for 5 zones
        plc_bool_t Reset;       // Manual reset button
    } In;

    // Outputs
    struct {
        plc_bool_t Siren;       // Global alarm siren
        plc_bool_t Doors;       // Emergency door release
        plc_bool_t HVAC_Off;    // HVAC shutdown signal
    } Out;

    // Internal State
    struct {
        plc_bool_t FireConfirmed[5]; // Per-zone confirmation state
    } S;

    cr_t cr;
} FireAlarm_t;

/**
 * @brief Cyclic execution function for the Fire Alarm System
 * @param fa Pointer to the fire alarm system instance data
 */
void case22_fire_alarm_cyclic(FireAlarm_t *fa);
void case22_fire_alarm_init(FireAlarm_t *fa);

#endif // CASE22_FIRE_ALARM_H