#ifndef CASE24_ROBOT_PICK_PLACE_H
#define CASE24_ROBOT_PICK_PLACE_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the Industrial Robot Pick & Place FSM
 */

/**
 * @file case24_robot_pick_place.h
 * @requirement mapping: Case_Requirements.md -> Section #24 Industrial Robot Pick & Place
 */
typedef enum {
    S_IDLE,
    S_PICK,
    S_PLACE,
    S_FAULT
} RobotState_t;

/**
 * @brief I/O and Parameter structure for Case #24: Industrial Robot Pick & Place
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t Obj;          // Object present at pick point
        plc_bool_t Lim[3];      // Joint limits (True = Limit reached/Fault)
        plc_bool_t SafetyZone;   // Safety curtain (True = Clear)
    } In;

    // Outputs
    struct {
        plc_real_t Joint[3];    // Target joint positions
        plc_bool_t Vac;         // Vacuum gripper actuator
    } Out;

    // Internal State
    struct {
        RobotState_t State;
        plc_time_t StateTimerStart;
    } S;

    cr_t cr;
} RobotPickPlace_t;

/**
 * @brief Cyclic execution function for the Robot Pick & Place
 * @param robot Pointer to the robot instance data
 */
void case24_robot_pick_place_cyclic(RobotPickPlace_t *robot);
void case24_robot_pick_place_init(RobotPickPlace_t *robot);

#endif // CASE24_ROBOT_PICK_PLACE_H