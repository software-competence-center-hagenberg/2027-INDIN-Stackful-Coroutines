#include <string.h>
#include "case03_motor_stardelta.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case03_motor_stardelta.c
 * @brief Step-chain motor starter implementation.
 * @requirement mapping: Case_Requirements.md -> Section #3 3-Phase Motor Start/Stop (Star-Delta)
 */
void case03_motor_stardelta_init(MotorStarDelta_t *motor) {
    if (motor == NULL) return;
    memset(motor, 0, sizeof(*motor));
    motor->In.StartBtn = false;
    motor->In.StopBtn = false;
    motor->In.Overload = false;
    motor->In.EStop = true;
    motor->Out.MainCont = false;
    motor->Out.StarCont = false;
    motor->Out.DeltaCont = false;
    motor->Param.TStar = 5000;
    motor->Param.TDwell = 500;
    motor->S.State = S_OFF;
    motor->S.PhaseTimerStart = 0;
    cr_setup(&motor->cr, NULL, NULL, motor);
}

void case03_motor_stardelta_cyclic(MotorStarDelta_t *motor) {
    if (motor == NULL) return;

    // 1. Global Stop / Safety (High Priority)
    if (motor->In.StopBtn || motor->In.Overload || !motor->In.EStop) {
        motor->Out.MainCont = false;
        motor->Out.StarCont = false;
        motor->Out.DeltaCont = false;
        motor->S.State = S_OFF;
        motor->S.PhaseTimerStart = 0;
        return;
    }

    // 2. State Machine (Step Chain)
    switch (motor->S.State) {
        case S_OFF:
            motor->Out.MainCont = false;
            motor->Out.StarCont = false;
            motor->Out.DeltaCont = false;

            // Start condition
            if (motor->In.StartBtn && motor->In.EStop && !motor->In.Overload) {
                motor->S.State = S_STAR;
                motor->S.PhaseTimerStart = get_current_time();
                motor->Out.MainCont = true;
                motor->Out.StarCont = true;
                motor->Out.DeltaCont = false;
            }
            break;

        case S_STAR:
            motor->Out.MainCont = true;
            motor->Out.StarCont = true;
            motor->Out.DeltaCont = false;

            // Transition to DWELL after TStar
            if (plc_timer_expired(motor->S.PhaseTimerStart, motor->Param.TStar)) {
                motor->S.State = S_DWELL;
                motor->S.PhaseTimerStart = get_current_time();
                motor->Out.MainCont = true;
                motor->Out.StarCont = false;
                motor->Out.DeltaCont = false;
            }
            break;

        case S_DWELL:
            motor->Out.MainCont = true;
            motor->Out.StarCont = false;
            motor->Out.DeltaCont = false;

            // Transition to DELTA after TDwell
            if (plc_timer_expired(motor->S.PhaseTimerStart, motor->Param.TDwell)) {
                motor->S.State = S_DELTA;
                motor->Out.MainCont = true;
                motor->Out.StarCont = false;
                motor->Out.DeltaCont = true;
            }
            break;

        case S_DELTA:
            motor->Out.MainCont = true;
            motor->Out.StarCont = false;
            motor->Out.DeltaCont = true;
            // Remains in Delta until Stop/Safety triggered
            break;

        default:
            motor->S.State = S_OFF;
            break;
    }
}
