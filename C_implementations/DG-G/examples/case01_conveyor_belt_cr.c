/** @file case01_conveyor_belt_cr.c
 *  @brief Conveyor belt coroutine implementation.
 *  @requirement mapping: Case_Requirements.md -> Section #1
 */
#include "case01_conveyor_belt.h"
#include "../common/cr.h"
#include <string.h>

static bool start_requested(const ConveyorBelt_t *belt) {
    return belt->In.StartBtn && !belt->In.JamSensor;
}

static void enter_idle(ConveyorBelt_t *belt) {
    belt->S.State = S_IDLE;
    belt->Out.ConveyorMotor = false;
    belt->Out.FaultLamp = false;
}

static bool scan_conveyor(cr_t *cr) {
    ConveyorBelt_t *belt = cr_inst(cr);
    if (!belt->In.EStop || belt->In.StopBtn) {
        belt->Out.ConveyorMotor = false;
        belt->S.State = S_IDLE;
        belt->S.JamTimerActive = false;
        return false;
    }
    return true;
}
static void task_coroutine(cr_t *cr) {
    ConveyorBelt_t *belt = cr_inst(cr);
    while (true) {
        enter_idle(belt);
        cr_wait_until(cr, start_requested(belt));
        belt->S.State = S_RUNNING;
        belt->Out.ConveyorMotor = true;
        belt->S.JamTimerActive = false;
        while (true) {
            cr_wait_until(cr, belt->In.JamSensor);
            belt->S.JamTimerStart = get_current_time();
            belt->S.JamTimerActive = true;
            cr_wait_until(cr, !belt->In.JamSensor ||
                          plc_timer_expired(belt->S.JamTimerStart, belt->Param.JamTimeout));
            if (!belt->In.JamSensor) {
                belt->S.JamTimerActive = false;
                continue;
            }
            belt->S.State = S_FAULT;
            belt->Out.ConveyorMotor = false;
            belt->Out.FaultLamp = true;
            belt->S.JamTimerActive = false;
            cr_wait_until(cr, start_requested(belt));
            enter_idle(belt);
            break;
        }
    }
}
void case01_conveyor_belt_init(ConveyorBelt_t *belt) {
    if (!belt) return;
    memset(belt, 0, sizeof(*belt));
    belt->In.EStop = true;
    belt->Param.JamTimeout = 3000u;
    cr_setup(&belt->cr, task_coroutine, scan_conveyor, belt);
}
void case01_conveyor_belt_cyclic(ConveyorBelt_t *belt) {
    if (!belt) return;
    cr_run_scheduler(&belt->cr, (void (*)(void *))case01_conveyor_belt_cyclic);
}
