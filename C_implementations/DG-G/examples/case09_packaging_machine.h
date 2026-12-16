#ifndef CASE09_PACKAGING_MACHINE_H
#define CASE09_PACKAGING_MACHINE_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/**
 * @brief States for the Packaging Machine Sequence FSM
 */

/**
 * @file case09_packaging_machine.h
 * @requirement mapping: Case_Requirements.md -> Section #9 Packaging Machine Sequence
 */
typedef enum {
    S_IDLE,
    S_LOADING,
    S_PACKING,
    S_SEALING,
    S_EJECTING,
    S_FAULT
} PackagingState_t;

/**
 * @brief I/O and Parameter structure for Case #9: Packaging Machine Sequence
 */
typedef struct {
    // Inputs
    struct {
        plc_bool_t Start;
        plc_bool_t LoadSen;
        plc_bool_t PackSen;
        plc_bool_t SealSen;
        plc_bool_t EStop; // NC: TRUE = Healthy
    } In;

    // Outputs
    struct {
        plc_bool_t LoadAct;
        plc_bool_t PackAct;
        plc_bool_t SealAct;
        plc_bool_t EjectAct;
    } Out;

    // Internal State
    struct {
        PackagingState_t State;
        plc_time_t StepTimerStart;
    } S;

    cr_t cr;
} PackagingMachine_t;

/**
 * @brief Cyclic execution function for the Packaging Machine Sequence
 * @param machine Pointer to the packaging machine instance data
 */
void case09_packaging_machine_cyclic(PackagingMachine_t *machine);
void case09_packaging_machine_init(PackagingMachine_t *machine);

#endif // CASE09_PACKAGING_MACHINE_H