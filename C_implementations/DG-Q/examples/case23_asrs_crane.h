/**
 * @file case23_asrs_crane.h
 * @brief ASRS Crane Control — Sequential X/Y/Z axis positioning
 * @requirement mapping: Case_Requirements.md -> Section #23
 */

#ifndef CASE23_ASRS_CRANE_H
#define CASE23_ASRS_CRANE_H

#include "../common/plc_types.h"
#include "../common/cr.h"

/** FSM states for ASRS crane (single-state, no FSM) */
typedef enum {
    S_IDLE = 0
} AsrsCraneState_t;

/** Instance structure for Case 23: ASRS Crane Control */
typedef struct {
    struct {
        plc_real_t X;   /* Current X position */
        plc_real_t Y;   /* Current Y position */
        plc_real_t Z;   /* Current Z position */
        plc_bool_t Load;
    } In;

    struct {
        plc_real_t XM;  /* X motor speed */
        plc_real_t YM;  /* Y motor speed */
        plc_real_t ZM;  /* Z motor speed */
        plc_bool_t Grip;
    } Out;

    struct {
        plc_real_t TargetX;
        plc_real_t TargetY;
        plc_real_t TargetZ;
        plc_real_t Kp;
    } Param;

    struct {
        AsrsCraneState_t State;
    } S;

    cr_t cr;  /* MUST be last */
} AsrsCrane_t;

/**
 * @brief Initialize the ASRS crane controller.
 */
void case23_asrs_crane_init(AsrsCrane_t *inst);

/**
 * @brief Execute one cyclic scan of the ASRS crane controller.
 */
void case23_asrs_crane_cyclic(AsrsCrane_t *inst);

#endif /* CASE23_ASRS_CRANE_H */
