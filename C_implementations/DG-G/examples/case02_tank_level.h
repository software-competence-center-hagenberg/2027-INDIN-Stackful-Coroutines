#ifndef CASE02_TANK_LEVEL_H
#define CASE02_TANK_LEVEL_H

/**
 * @file case02_tank_level.h
 * @brief Interface for Tank Level Control System
 * @requirement mapping: Case_Requirements.md -> Section #2 Tank Level Control System
 */

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief I/O and Parameter structure for Case #2: Tank Level Control System
 */
typedef struct {
    // Inputs
    struct {
        plc_real_t LevelSensor; // 0.0 - 100.0%
    } In;

    // Outputs
    struct {
        plc_bool_t Pump;
        plc_bool_t OverflowAlarm;
    } Out;

    // Parameters
    struct {
        plc_real_t LowSet;      // Pump start threshold
        plc_real_t HighSet;     // Pump stop threshold
        plc_real_t CritHigh;     // Overflow alarm threshold
    } Param;

    cr_t cr;
} TankLevel_t;

/**
 * @brief Cyclic execution function for the Tank Level Control System
 * @param tank Pointer to the tank level control instance data
 */
void case02_tank_level_cyclic(TankLevel_t *tank);
void case02_tank_level_init(TankLevel_t *tank);

#endif // CASE02_TANK_LEVEL_H