#ifndef PROTOCOL_TYPES_H
#define PROTOCOL_TYPES_H

#include <stdint.h>

#include "protocol_commands.h"

/*
 * SetIO command payload fields.
 * These fields map to packet bytes 4 through 15 in order.
 * Do not transmit this structure directly; serialize each field explicitly.
 */
typedef struct
{
    uint8_t inverter_pwm_rps;          /* Byte 4: 25..75 */
    uint8_t evf2_duty;                 /* Byte 5: 0..100 */
    uint8_t evf1_duty;                 /* Byte 6: 0..100 */
    uint8_t reserved;                  /* Byte 7: must be 0 */
    uint8_t cof_duty;                  /* Byte 8: 0..100 */

    Protocol_ValveMode_t valve;        /* Byte 9 */
    Protocol_DamperMode_t damper;      /* Byte 10 */

    uint8_t load1;                     /* Byte 11 */
    uint8_t load2;                     /* Byte 12 */
    uint8_t load3;                     /* Byte 13 */

    Protocol_BuzzerID_t beep_id;       /* Byte 14 */
    uint8_t status_flags;              /* Byte 15: AbnormalShutdown / SelfDiagnostic, 0 or 1 */

} Protocol_SetIO_t;

#endif /* PROTOCOL_TYPES_H */
