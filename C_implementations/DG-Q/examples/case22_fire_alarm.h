/**
 * @file case22_fire_alarm.h
 * @brief Fire Alarm Control — Multi-zone smoke/heat confirmation
 * @requirement mapping: Case_Requirements.md -> Section #22
 */

#ifndef CASE22_FIRE_ALARM_H
#define CASE22_FIRE_ALARM_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** Number of monitored zones */
#define ZONE_COUNT 4

/** FSM states for fire alarm (single-state, no FSM) */
typedef enum {
    S_IDLE = 0
} FireAlarmState_t;

/** Instance structure for Case 22: Fire Alarm Control */
typedef struct {
    struct {
        plc_bool_t Smoke[ZONE_COUNT];
        plc_bool_t Heat[ZONE_COUNT];
        plc_bool_t Reset;
    } In;

    struct {
        plc_bool_t Siren;
        plc_bool_t Doors;
        plc_bool_t HVAC_Off;
    } Out;

    struct {
        FireAlarmState_t State;
        plc_bool_t FireConfirmed[ZONE_COUNT];
    } S;

    cr_t cr;  /* MUST be last */
} FireAlarm_t;

/**
 * @brief Initialize the fire alarm controller.
 */
void case22_fire_alarm_init(FireAlarm_t *inst);

/**
 * @brief Execute one cyclic scan of the fire alarm controller.
 */
void case22_fire_alarm_cyclic(FireAlarm_t *inst);

#endif /* CASE22_FIRE_ALARM_H */
