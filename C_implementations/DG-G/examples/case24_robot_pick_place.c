#include <string.h>
#include "case24_robot_pick_place.h"
#include "../common/plc_utils.h"
#include <stddef.h>

// Define constant positions for Pick and Place points
static const plc_real_t POS_PICK[3] = {10.0f, 20.0f, 5.0f};
static const plc_real_t POS_PLACE[3] = {50.0f, 60.0f, 5.0f};
static const plc_real_t POS_IDLE[3] = {0.0f, 0.0f, 20.0f};


/**
 * @file case24_robot_pick_place.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #24 Industrial Robot Pick & Place
 */
void case24_robot_pick_place_init(RobotPickPlace_t *robot) {
    if (robot == NULL) return;
    memset(robot, 0, sizeof(*robot));
    robot->In.Obj = false;
    robot->In.SafetyZone = true;
    for (int i = 0; i < 3; i++) {
        robot->In.Lim[i] = false;
        robot->Out.Joint[i] = 0.0f;
    }
    robot->Out.Vac = false;
    robot->S.State = S_IDLE;
    robot->S.StateTimerStart = 0;
    cr_setup(&robot->cr, NULL, NULL, robot);
}

void case24_robot_pick_place_cyclic(RobotPickPlace_t *robot) {
    if (robot == NULL) return;

    // 1. Safety Interlocks (High Priority)
    // Check for joint limits or safety curtain breach
    bool safety_violation = false;
    for (int i = 0; i < 3; i++) {
        if (robot->In.Lim[i]) {
            safety_violation = true;
            break;
        }
    }
    if (!robot->In.SafetyZone) {
        safety_violation = true;
    }

    if (safety_violation) {
        robot->S.State = S_FAULT;
    }

    // 2. State Machine (Step Chain)
    switch (robot->S.State) {
        case S_IDLE:
            // Home position, vacuum off
            for (int i = 0; i < 3; i++) robot->Out.Joint[i] = POS_IDLE[i];
            robot->Out.Vac = false;

            // Start cycle if object detected at pick point
            if (robot->In.Obj) {
                robot->S.StateTimerStart = get_current_time();
                robot->S.State = S_PICK;
                for (int i = 0; i < 3; i++) robot->Out.Joint[i] = POS_PICK[i];
                robot->Out.Vac = true;
            }
            break;

        case S_PICK:
            // Move to Pick Position
            for (int i = 0; i < 3; i++) robot->Out.Joint[i] = POS_PICK[i];

            // Actuate vacuum
            robot->Out.Vac = true;

            // Transition to PLACE after 500ms dwell for gripping
            if (plc_timer_expired(robot->S.StateTimerStart, 500)) {
                robot->Out.Vac = false;
                for (int i = 0; i < 3; i++) robot->Out.Joint[i] = POS_PLACE[i];
                robot->S.State = S_PLACE;
                robot->S.StateTimerStart = 0;
            }
            break;

        case S_PLACE:
            // Move to Place Position
            for (int i = 0; i < 3; i++) robot->Out.Joint[i] = POS_PLACE[i];

            // Release vacuum to drop object
            robot->Out.Vac = false;

            // Dwell at place position to ensure object is released, then return to IDLE
            if (robot->S.StateTimerStart == 0) {
                robot->S.StateTimerStart = get_current_time();
            }
            if (plc_timer_expired(robot->S.StateTimerStart, 300)) {
                robot->S.State = S_IDLE;
                robot->S.StateTimerStart = 0;
                for (int i = 0; i < 3; i++) robot->Out.Joint[i] = POS_IDLE[i];
                robot->Out.Vac = false;
            }
            break;

        case S_FAULT:
            // Safety State: Hold current positions (outputs frozen)
            robot->Out.Vac = false;
            
            // Manual Reset: return to IDLE if safety zone is clear and limits are gone
            bool limits_clear = true;
            for (int i = 0; i < 3; i++) {
                if (robot->In.Lim[i]) {
                    limits_clear = false;
                    break;
                }
            }
            if (limits_clear && robot->In.SafetyZone) {
                for (int i = 0; i < 3; i++) robot->Out.Joint[i] = POS_IDLE[i];
                robot->Out.Vac = false;
                robot->S.State = S_IDLE;
            }
            break;

        default:
            robot->S.State = S_IDLE;
            break;
    }
}
