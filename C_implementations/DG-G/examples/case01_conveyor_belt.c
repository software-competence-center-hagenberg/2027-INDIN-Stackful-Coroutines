/** @file case01_conveyor_belt.c
 *  @brief Conveyor belt step-chain implementation.
 *  @requirement mapping: Case_Requirements.md -> Section #1
 */
#include "case01_conveyor_belt.h"
#include "../common/plc_utils.h"
#include <string.h>
void case01_conveyor_belt_init(ConveyorBelt_t *belt) {
    if (!belt) return;
    memset(belt, 0, sizeof(*belt));
    belt->In.EStop = true;
    belt->Param.JamTimeout = 3000u;
    cr_setup(&belt->cr, NULL, NULL, belt);
}
void case01_conveyor_belt_cyclic(ConveyorBelt_t *belt) {
    if (!belt) return;
    if (!belt->In.EStop || belt->In.StopBtn) {
        belt->Out.ConveyorMotor = false;
        belt->S.State = S_IDLE;
        belt->S.JamTimerActive = false;
        return;
    }
    switch (belt->S.State) {
        case S_IDLE:
            belt->Out.ConveyorMotor = false;
            belt->Out.FaultLamp = false;
            if (belt->In.StartBtn && !belt->In.JamSensor) {
                belt->S.State = S_RUNNING;
                belt->Out.ConveyorMotor = true;
            }
            break;
        case S_RUNNING:
            belt->Out.ConveyorMotor = true;
            if (!belt->In.JamSensor) {
                belt->S.JamTimerActive = false;
            } else if (!belt->S.JamTimerActive) {
                belt->S.JamTimerStart = get_current_time();
                belt->S.JamTimerActive = true;
            } else if (plc_timer_expired(belt->S.JamTimerStart, belt->Param.JamTimeout)) {
                belt->S.State = S_FAULT;
                belt->Out.ConveyorMotor = false;
                belt->Out.FaultLamp = true;
                belt->S.JamTimerActive = false;
            }
            break;
        case S_FAULT:
            belt->Out.ConveyorMotor = false;
            belt->Out.FaultLamp = true;
            if (belt->In.StartBtn && !belt->In.JamSensor) {
                belt->S.State = S_IDLE;
                belt->Out.FaultLamp = false;
            }
            break;
        default:
            belt->S.State = S_IDLE;
            belt->Out.ConveyorMotor = false;
            belt->Out.FaultLamp = false;
            belt->S.JamTimerActive = false;
            break;
    }
}
