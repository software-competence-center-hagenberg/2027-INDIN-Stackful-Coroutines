#include <string.h>
#include "case20_car_wash.h"
#include "../common/plc_utils.h"
#include <stddef.h>


/**
 * @file case20_car_wash.c
 * @brief Step-chain implementation of this PLC case.
 * @requirement mapping: Case_Requirements.md -> Section #20 Automatic Car Wash Station
 */
void case20_car_wash_init(CarWash_t *wash) {
    if (wash == NULL) return;
    memset(wash, 0, sizeof(*wash));
    wash->In.Veh = false;
    wash->In.Curtain = true;
    wash->Out.Spray = false;
    wash->Out.Dry = false;
    wash->Out.Conv = false;
    wash->Param.TWash = 30000;
    wash->Param.TDry = 20000;
    wash->S.State = S_IDLE;
    wash->S.StateTimerStart = 0;
    cr_setup(&wash->cr, NULL, NULL, wash);
}

void case20_car_wash_cyclic(CarWash_t *wash) {
    if (wash == NULL) return;

    // 1. Safety Override
    // If safety curtain is breached (NC=FALSE), stop all outputs and reset to IDLE
    if (!wash->In.Curtain) {
        wash->Out.Conv = false;
        wash->Out.Spray = false;
        wash->Out.Dry = false;
        wash->S.State = S_IDLE;
        return;
    }

    // 2. State Machine (Step Chain)
    switch (wash->S.State) {
        case S_IDLE:
            wash->Out.Conv = false;
            wash->Out.Spray = false;
            wash->Out.Dry = false;

            // Transition to ENTRY if vehicle detected
            if (wash->In.Veh) {
                wash->S.State = S_ENTRY;
                wash->Out.Conv = true;
                wash->Out.Spray = false;
                wash->Out.Dry = false;
            }
            break;

        case S_ENTRY:
            wash->Out.Conv = true;
            wash->Out.Spray = false;
            wash->Out.Dry = false;

            // In a real system, a sensor would detect the vehicle is in position.
            // Here we assume the state transitions to WASH when the conveyor has moved the car.
            // For simplicity, we simulate a fixed entry time or rely on In.Veh logic.
            // Requirement says "Vehicle at pos -> ...", we'll simulate this with a simple timer
            // or assume a virtual sensor for the sake of the example logic.
            if (!wash->In.Veh) { // Vehicle has moved fully into the wash area
                wash->S.State = S_WASH;
                wash->S.StateTimerStart = get_current_time();
                wash->Out.Conv = false;
                wash->Out.Spray = true;
                wash->Out.Dry = false;
            }
            break;

        case S_WASH:
            wash->Out.Conv = false;
            wash->Out.Spray = true;
            wash->Out.Dry = false;

            // Transition to DRY after wash time
            if (plc_timer_expired(wash->S.StateTimerStart, wash->Param.TWash)) {
                wash->S.State = S_DRY;
                wash->S.StateTimerStart = get_current_time();
                wash->Out.Spray = false;
                wash->Out.Dry = true;
                wash->Out.Conv = false;
            }
            break;

        case S_DRY:
            wash->Out.Conv = false;
            wash->Out.Spray = false;
            wash->Out.Dry = true;

            // Transition to EXIT after dry time
            if (plc_timer_expired(wash->S.StateTimerStart, wash->Param.TDry)) {
                wash->S.State = S_EXIT;
                wash->Out.Dry = false;
                wash->Out.Conv = true;
                wash->Out.Spray = false;
            }
            break;

        case S_EXIT:
            wash->Out.Conv = true;
            wash->Out.Spray = false;
            wash->Out.Dry = false;

            // Transition back to IDLE once vehicle has left
            if (!wash->In.Veh) {
                wash->S.State = S_IDLE;
                wash->Out.Conv = false;
                wash->Out.Spray = false;
                wash->Out.Dry = false;
            }
            break;

        default:
            wash->S.State = S_IDLE;
            break;
    }
}
