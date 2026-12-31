#ifndef DOOR_PARAMETERS_H
#define DOOR_PARAMETERS_H

#include "protocol/protocol_commands.h"

/* ============================================================
 * Door parameters
 * The Control Board owns the Cabinet LEDs and the Door-Open alarm
 * (dS1..dS4). This board only needs to know when the Fridge door is open.
 * ============================================================ */

/*
 * Door_Status bit that is the Fridge door (CaL2 / display on).
 * UNVERIFIED: the manual contradicts itself.
 *   page 1  : Freezer door = DoS1, Fridge door = DoS2
 *   page 11 : Fridge door = DoS1, Freezer door = "DoS4" (does not exist)
 * Open the Fridge door and check which bit of Door_Status changes, then set
 * this to PROTOCOL_DOOR_DOS1 or PROTOCOL_DOOR_DOS2.
 */
#define DOOR_FRIDGE_STATUS_MASK       PROTOCOL_DOOR_DOS1

#endif /* DOOR_PARAMETERS_H */
