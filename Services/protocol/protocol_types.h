#ifndef PROTOCOL_TYPES_H
#define PROTOCOL_TYPES_H

#include <stdint.h>

#include "protocol_commands.h"

/*
 * SyncData (Table 2.1), Slave -> Master, bytes 4..31 of a 34-byte frame.
 * Decoded field by field; never copy the frame into this structure.
 * Temperatures are S16 Q8 (degC * 256), Big Endian on the wire.
 */
typedef struct
{
    uint8_t  fc_set_index;        /* Byte 4      Freezer set-temperature index */
    uint8_t  rc_set_index;        /* Byte 5      Fridge set-temperature index  */
    int16_t  fc_temp_q8;          /* Byte 6..7   CaS1 */
    int16_t  rc_temp_q8;          /* Byte 8..9   CaS2 */
    int16_t  df_temp_q8;          /* Byte 10..11 DeS1 */
    int16_t  ams_temp_q8;         /* Byte 12..13 AmS  */
    uint8_t  door_status;         /* Byte 14 */
    uint8_t  defrost_status;      /* Byte 15 */
    uint8_t  system_reset;        /* Byte 16 */
    uint8_t  self_diag;           /* Byte 17: Bit0 triggered, Bit1..7 test index */
    uint8_t  self_diag_seconds;   /* Byte 18 */
    uint8_t  ins;                 /* Byte 19 */
    uint8_t  periph_fan_error;    /* Byte 20 */
    uint8_t  periph_ntc_error;    /* Byte 21 */
    uint8_t  production_mode;     /* Byte 22 */
    uint8_t  comm_error;          /* Byte 23 */
    uint8_t  system_state;        /* Byte 24 */
    uint8_t  packet_count;        /* Byte 25 */
    uint32_t cb_firmware_crc;     /* Byte 26..29 */
    uint16_t cb_parameter_crc;    /* Byte 30..31 */
} Protocol_SyncData_t;

/* QueryData (Table 3.2), Slave -> Master, bytes 4..24 of a 27-byte frame. */
typedef struct
{
    uint8_t array_len;                          /* Byte 4 */
    int16_t value_q8[PROTOCOL_QUERY_ARRAY_MAX]; /* Byte 5..24, index 0..9 */
} Protocol_QueryData_t;

/* Fields of the next Command frame (Table 4.1). */
typedef struct
{
    uint8_t set_index_fridge;    /* Byte 4 */
    uint8_t set_index_freezer;   /* Byte 5 */
    uint8_t manual_defrost;      /* Byte 6 */
    uint8_t self_diagnosis;      /* Byte 7 */
    uint8_t system_reset;        /* Byte 8 */
    uint8_t buzzer_id;           /* Byte 9 */
} Protocol_CommandData_t;

#endif /* PROTOCOL_TYPES_H */
