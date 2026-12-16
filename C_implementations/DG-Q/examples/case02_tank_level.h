/**
 * @file case02_tank_level.h
 * @brief Tank Level Control — Pump control with overflow protection
 * @requirement mapping: Case_Requirements.md -> Section #2
 */

#ifndef CASE02_TANK_LEVEL_H
#define CASE02_TANK_LEVEL_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for tank level control (combinational — single state) */
typedef enum {
    S_IDLE = 0
} TankLevelState_t;

/** Instance structure for Case 02: Tank Level Control */
typedef struct {
    struct {
        plc_real_t LevelSensor;  /* 0-100% */
    } In;

    struct {
        plc_bool_t Pump;
        plc_bool_t OverflowAlarm;
    } Out;

    struct {
        plc_real_t LowSet;     /* 20% */
        plc_real_t HighSet;    /* 80% */
        plc_real_t CritHigh;   /* 95% */
    } Param;

    struct {
        TankLevelState_t State;
    } S;

    cr_t cr;  /* MUST be last */
} TankLevel_t;

/**
 * @brief Initialize the tank level controller.
 */
void case02_tank_level_init(TankLevel_t *inst);

/**
 * @brief Execute one cyclic scan of the tank level controller.
 */
void case02_tank_level_cyclic(TankLevel_t *inst);

#endif /* CASE02_TANK_LEVEL_H */
