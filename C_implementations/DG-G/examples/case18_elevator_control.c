#include <string.h>
#include "case18_elevator_control.h"
#include <stddef.h>
#include <stdbool.h>
#include "../common/plc_utils.h"


/**
 * @file case18_elevator_control.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #18 Elevator Control
 */

void case18_elevator_control_init(ElevatorControl_t *elevator) {
    if (elevator == NULL) return;
    memset(elevator, 0, sizeof(*elevator));
    for (int i = 0; i < 5; i++) {
        elevator->In.Call[i] = false;
        elevator->In.Floor[i] = false;
        elevator->S.CallPending[i] = false;
    }
    elevator->In.Door = true;   // TRUE = closed/healthy
    elevator->Out.Up = false;
    elevator->Out.Down = false;
    elevator->Out.DoorOpen = false;
    elevator->Param.DoorTimeout = 10000;  // 10s door timeout
    elevator->S.CurrentFloor = 0;
    elevator->S.TargetFloor = 0;
    elevator->S.State = S_IDLE;
    elevator->S.DoorTimerStart = 0;
    cr_setup(&elevator->cr, NULL, NULL, elevator);
}

void case18_elevator_control_cyclic(ElevatorControl_t *elevator) {
    if (elevator == NULL) return;

    // Capture external calls into internal pending array (preserves read-only In)
    for (int i = 0; i < 5; i++) {
        elevator->S.CallPending[i] = elevator->S.CallPending[i] || elevator->In.Call[i];
    }

    // 1. Safety Override: Door must be closed for any movement
    if (!elevator->In.Door) {
        elevator->Out.Up = false;
        elevator->Out.Down = false;
        // We don't force state to IDLE here to allow STOPPING state to complete
    }

    // 2. Scheduler/FSM
    switch (elevator->S.State) {
        case S_IDLE:
            elevator->Out.Up = false;
            elevator->Out.Down = false;
            elevator->Out.DoorOpen = false;

            // Find if any floor call is active (use internal pending, not In)
            for (int i = 0; i < 5; i++) {
                if (elevator->S.CallPending[i]) {
                    elevator->S.TargetFloor = i;
                    elevator->S.State = S_MOVING;
                    elevator->S.CallPending[i] = false;  // Clear served call (internal)
                    // Set MOVING outputs on transition
                    if (elevator->S.CurrentFloor < elevator->S.TargetFloor) {
                        elevator->Out.Up = true;
                        elevator->Out.Down = false;
                    } else if (elevator->S.CurrentFloor > elevator->S.TargetFloor) {
                        elevator->Out.Up = false;
                        elevator->Out.Down = true;
                    }
                    break;
                }
            }
            break;

        case S_MOVING:
            // Ensure door is closed before moving
            if (!elevator->In.Door) {
                elevator->Out.Up = false;
                elevator->Out.Down = false;
                break;
            }

            if (elevator->S.CurrentFloor < elevator->S.TargetFloor) {
                elevator->Out.Up = true;
                elevator->Out.Down = false;
            } else if (elevator->S.CurrentFloor > elevator->S.TargetFloor) {
                elevator->Out.Up = false;
                elevator->Out.Down = true;
            } else {
                // Already at target floor (initial state or reached via sensor)
                elevator->Out.Up = false;
                elevator->Out.Down = false;
                elevator->Out.DoorOpen = true;
                elevator->S.State = S_STOPPING;
            }

            // Check if we reached the target floor sensor
            if (elevator->In.Floor[elevator->S.TargetFloor]) {
                elevator->S.State = S_STOPPING;
                elevator->Out.Up = false;
                elevator->Out.Down = false;
                elevator->Out.DoorOpen = true;
            }
            break;

        case S_STOPPING:
            elevator->Out.Up = false;
            elevator->Out.Down = false;
            elevator->Out.DoorOpen = true;

            // Initialize door timer on first entry to STOPPING
            if (elevator->S.DoorTimerStart == 0) {
                plc_time_t now = get_current_time();
                elevator->S.DoorTimerStart = (now == 0) ? 1 : now;
                break;  // Don't check door on entry cycle — give door time to open
            }

            // Door was opened last cycle — now wait for it to close or timeout
            if (elevator->In.Door) {
                // Door confirmed closed — return to IDLE
                elevator->S.State = S_IDLE;
                elevator->S.DoorTimerStart = 0;
                elevator->Out.DoorOpen = false;
                elevator->Out.Up = false;
                elevator->Out.Down = false;
            }
            // Timeout: if door doesn't close within Param.DoorTimeout, return to IDLE
            else if (elevator->Param.DoorTimeout > 0
                     && plc_timer_expired(elevator->S.DoorTimerStart, elevator->Param.DoorTimeout)) {
                elevator->S.State = S_IDLE;
                elevator->S.DoorTimerStart = 0;
                elevator->Out.DoorOpen = false;
                elevator->Out.Up = false;
                elevator->Out.Down = false;
            }
            break;

        default:
            elevator->S.State = S_IDLE;
            break;
    }

    // Update current floor based on sensors
    for (int i = 0; i < 5; i++) {
        if (elevator->In.Floor[i]) {
            elevator->S.CurrentFloor = i;
        }
    }
}
