/**
 * @file case09_packaging_machine.h
 * @brief Packaging Machine Sequence — Sequential FSM
 * @requirement mapping: Case_Requirements.md -> Section #9
 */

#ifndef CASE09_PACKAGING_MACHINE_H
#define CASE09_PACKAGING_MACHINE_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for packaging machine */
typedef enum {
    S_IDLE = 0,
    S_LOADING,
    S_PACKING,
    S_SEALING,
    S_EJECTING,
    S_FAULT
} PackagingMachineState_t;

/** Instance structure for Case 09: Packaging Machine Sequence */
typedef struct {
    struct {
        plc_bool_t Start;
        plc_bool_t LoadSen;
        plc_bool_t PackSen;
        plc_bool_t SealSen;
        plc_bool_t EStop;
    } In;

    struct {
        plc_bool_t LoadAct;
        plc_bool_t PackAct;
        plc_bool_t SealAct;
        plc_bool_t EjectAct;
    } Out;

    struct {
        plc_time_t SealTime;
    } Param;

    struct {
        PackagingMachineState_t State;
        plc_time_t T_Step;
    } S;

    cr_t cr;  /* MUST be last */
} PackagingMachine_t;

/**
 * @brief Initialize the packaging machine controller.
 */
void case09_packaging_machine_init(PackagingMachine_t *inst);

/**
 * @brief Execute one cyclic scan of the packaging machine controller.
 */
void case09_packaging_machine_cyclic(PackagingMachine_t *inst);

#endif /* CASE09_PACKAGING_MACHINE_H */
