/**
 * @file case24_robot_pick_place.h
 * @brief Robot Pick & Place — Pick, place, and limit-switch fault handling
 * @requirement mapping: Case_Requirements.md -> Section #24
 */

#ifndef CASE24_ROBOT_PICK_PLACE_H
#define CASE24_ROBOT_PICK_PLACE_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** Number of robot joints */
#define JOINT_COUNT 4

/** FSM states for robot pick & place */
typedef enum {
    S_IDLE = 0,
    S_PICK,
    S_PLACE,
    S_FAULT
} RobotPickPlaceState_t;

/** Instance structure for Case 24: Robot Pick & Place */
typedef struct {
    struct {
        plc_bool_t Obj;          /* Object present at pick position */
        plc_bool_t Lim[JOINT_COUNT];  /* Limit switches (T = tripped) */
        plc_bool_t SafetyZone;   /* T = clear */
    } In;

    struct {
        plc_real_t Joint[JOINT_COUNT];  /* Joint positions */
        plc_bool_t Vac;
    } Out;

    struct {
        RobotPickPlaceState_t State;
        plc_time_t T_State;  /* Timestamp when current state began */
        plc_bool_t PickActive;  /* set when entering PICK; gates PLACE */
        plc_bool_t CycleComplete;  /* retained for the shared instance layout */
    } S;

    cr_t cr;  /* MUST be last */
} RobotPickPlace_t;

/**
 * @brief Initialize the robot pick & place controller.
 */
void case24_robot_pick_place_init(RobotPickPlace_t *inst);

/**
 * @brief Execute one cyclic scan of the robot pick & place controller.
 */
void case24_robot_pick_place_cyclic(RobotPickPlace_t *inst);

#endif /* CASE24_ROBOT_PICK_PLACE_H */
