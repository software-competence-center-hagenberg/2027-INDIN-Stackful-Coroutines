/**
 * @file case19_hvac_ahu.h
 * @brief HVAC AHU — Dual PID control with flow interlock
 * @requirement mapping: Case_Requirements.md -> Section #19
 */

#ifndef CASE19_HVAC_AHU_H
#define CASE19_HVAC_AHU_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for HVAC AHU (single-state, no FSM) */
typedef enum {
    S_IDLE = 0
} HvacAhuState_t;

/** Instance structure for Case 19: HVAC AHU */
typedef struct {
    struct {
        plc_real_t Temp;   /* C */
        plc_real_t Flow;   /* m3/h */
    } In;

    struct {
        plc_real_t Heat;   /* 0-100% */
        plc_real_t Fan;    /* 0-100% */
        plc_real_t Damp;   /* 0-100% */
    } Out;

    struct {
        plc_real_t TSet;
        plc_real_t FSet;
        plc_real_t CritFlow;
        plc_real_t Kp_T;
        plc_real_t Ki_T;
        plc_real_t Kd_T;
        plc_real_t Kp_F;
        plc_real_t Ki_F;
        plc_real_t Kd_F;
    } Param;

    struct {
        HvacAhuState_t State;
        plc_real_t Integral_T;
        plc_real_t PrevError_T;
        plc_bool_t FirstCall_T;
        plc_real_t Integral_F;
        plc_real_t PrevError_F;
        plc_bool_t FirstCall_F;
    } S;

    cr_t cr;  /* MUST be last */
} HvacAhu_t;

/**
 * @brief Initialize the HVAC AHU controller.
 */
void case19_hvac_ahu_init(HvacAhu_t *inst);

/**
 * @brief Execute one cyclic scan of the HVAC AHU controller.
 */
void case19_hvac_ahu_cyclic(HvacAhu_t *inst);

#endif /* CASE19_HVAC_AHU_H */
