#include "case01_conveyor_belt.h"
#include "../common/plc_utils.h"

/**
 * @file case01_conveyor_belt.c
 * @brief Implementation of Conveyor Belt Control
 * @requirement mapping: Case_Requirements.md -> Section #1 Conveyor Belt Control
 */

void case01_conveyor_belt_init(ConveyorBelt_t *belt) {
    if (belt == NULL) return;
    belt->In.StartBtn = false;
    belt->In.StopBtn = false;
    belt->In.JamSensor = false;
    belt->In.EStop = true;
    belt->Out.ConveyorMotor = false;
    belt->Out.FaultLamp = false;
    belt->Param.JamTimeout = 5000;
    belt->S.State = S_IDLE;
    belt->S.JamTimerStart = 0;
}

void case01_conveyor_belt_cyclic(ConveyorBelt_t *belt) {
    if (belt == NULL) return;

    // Logic 1: Safety: Emergency Stop (High Priority)
    if (!belt->In.EStop) {
        belt->Out.ConveyorMotor = false;
        belt->S.State = S_IDLE;
        return; // Immediate exit for safety
    }

    // Logic 2: Global Stop
    if (belt->In.StopBtn) {
        belt->Out.ConveyorMotor = false;
        belt->S.State = S_IDLE;
    }

    // 3. State Machine (Step Chain)
    switch (belt->S.State) {
        case S_IDLE:
            belt->Out.ConveyorMotor = false;
            belt->Out.FaultLamp = false;
            
            // Logic 3: Transition to RUNNING (Start)
            if (belt->In.StartBtn && !belt->In.JamSensor) {
                belt->S.State = S_RUNNING;
                belt->Out.ConveyorMotor = true;  // Set RUNNING output on transition
                belt->Out.FaultLamp = false;
            }
            break;

        case S_RUNNING:
            belt->Out.ConveyorMotor = true;
            belt->Out.FaultLamp = false;

            // Logic 4: Jam Detection
            if (belt->In.JamSensor) {
                if (belt->S.JamTimerStart == 0) {
                    plc_time_t now = get_current_time();
                    belt->S.JamTimerStart = (now == 0) ? 1 : now;
                } else if (plc_timer_expired(belt->S.JamTimerStart, belt->Param.JamTimeout)) {
                    belt->Out.ConveyorMotor = false;
                    belt->Out.FaultLamp = true;
                    belt->S.State = S_FAULT;
                }
            } else {
                belt->S.JamTimerStart = 0; // Reset timer if sensor clears
            }
            break;

        case S_FAULT:
            belt->Out.ConveyorMotor = false;
            belt->Out.FaultLamp = true;

            // Logic 5: Reset fault
            if (belt->In.StartBtn && !belt->In.JamSensor) {
                belt->S.State = S_IDLE;
                belt->Out.ConveyorMotor = false;
                belt->Out.FaultLamp = false;
            }
            break;

        default:
            belt->S.State = S_IDLE;
            break;
    }
}