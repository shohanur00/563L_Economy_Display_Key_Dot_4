#ifndef PROTOCOL_TYPES_H
#define PROTOCOL_TYPES_H

#include <stdint.h>
#include <stdbool.h>

/* Sync reply (Control Board -> Display), workbook table 2.1. Temperatures are S16 Q8 (1/256 degC). */
#define PROTOCOL_SYNC_REPLY_LENGTH      34U

#define PROTOCOL_DOOR_DOS1_MASK         0x01U   /* 1 = open */
#define PROTOCOL_DOOR_DOS2_MASK         0x02U

#define PROTOCOL_DEFROST_AUTO_MASK      0x01U   /* Pulldown / Automatic */
#define PROTOCOL_DEFROST_MANUAL_MASK    0x02U
#define PROTOCOL_DEFROST_ABNORMAL_MASK  0x04U
#define PROTOCOL_DEFROST_SURVIVAL_MASK  0x08U

#define PROTOCOL_FAN_EVF1_MASK          0x01U
#define PROTOCOL_NTC_CAS1_MASK          0x01U
#define PROTOCOL_NTC_CAS2_MASK          0x02U
#define PROTOCOL_NTC_DES1_MASK          0x04U
#define PROTOCOL_NTC_AMS_MASK           0x08U

typedef struct
{
    uint8_t  fc_set_index;          /* byte 4  Freezer set index */
    uint8_t  rc_set_index;          /* byte 5  Fridge set index */
    int16_t  fc_temp_q8;            /* byte 6-7  CaS1 */
    int16_t  rc_temp_q8;            /* byte 8-9  CaS2 */
    int16_t  df_temp_q8;            /* byte 10-11 DeS1 */
    int16_t  ams_temp_q8;           /* byte 12-13 AmS */
    uint8_t  door_status;           /* byte 14 */
    uint8_t  defrost_status;        /* byte 15 */
    uint8_t  system_reset;          /* byte 16 */
    uint8_t  self_diag;             /* byte 17: bit0 triggered, bit1-7 test index */
    uint8_t  self_diag_seconds;     /* byte 18 */
    uint8_t  ins;                   /* byte 19 inverter speed */
    uint8_t  periph_fan_error;      /* byte 20 */
    uint8_t  periph_ntc_error;      /* byte 21 */
    uint8_t  production_mode;       /* byte 22 bit0 */
    uint8_t  comm_error;            /* byte 23 */
    uint8_t  system_state;          /* byte 24 */
    uint8_t  packet_count;          /* byte 25 */
    uint32_t cb_firmware_crc;       /* byte 26-29 */
    uint16_t cb_parameter_crc;      /* byte 30-31 */
} Protocol_SyncData_t;

#endif
