#ifndef PROTOCOL_COMMANDS_H
#define PROTOCOL_COMMANDS_H

/*
 * L3-P1.2 (563L) Display Board <-> Control Board protocol constants.
 * Source: "563L Communication Protocol" workbook (Sync / Query / Command).
 * This board is the Master (header 0xA5), the Control Board is the Slave
 * (header 0x5A). The Slave only replies after the Master sent a packet.
 */

#include <stdint.h>

/* ------------------------------------------------------------ */
/* Packet types (Table 1.1)                                     */
/* ------------------------------------------------------------ */
#define PROTOCOL_PKT_SYNC                 0x00U
#define PROTOCOL_PKT_QUERY                0x01U
#define PROTOCOL_PKT_COMMAND              0x02U

/* ------------------------------------------------------------ */
/* Frame lengths (Length field = total frame bytes)             */
/* ------------------------------------------------------------ */
#define PROTOCOL_LEN_SYNC_REQ             7U
#define PROTOCOL_LEN_SYNC_RESP            34U
#define PROTOCOL_LEN_QUERY_REQ            7U
#define PROTOCOL_LEN_QUERY_RESP           27U
#define PROTOCOL_LEN_COMMAND_REQ          12U
#define PROTOCOL_LEN_COMMAND_RESP         34U   /* same data as Sync reply */

/* ------------------------------------------------------------ */
/* Query (Table 3.1 / 3.2)                                      */
/* ------------------------------------------------------------ */
#define PROTOCOL_QUERY_CABINET_FRIDGE     0x00U
#define PROTOCOL_QUERY_CABINET_FREEZER    0x01U
#define PROTOCOL_QUERY_CABINET_COUNT      2U
#define PROTOCOL_QUERY_ARRAY_MAX          10U   /* slots in every reply */

/* ------------------------------------------------------------ */
/* Command (Table 4.1)                                          */
/* ------------------------------------------------------------ */
#define PROTOCOL_CMD_INDEX_NO_CHANGE      0xFFU /* out of range: Slave discards */

#define PROTOCOL_ACTION_NONE              0U
#define PROTOCOL_ACTION_START             1U
#define PROTOCOL_ACTION_STOP              2U

#define PROTOCOL_RESET_NONE               0U
#define PROTOCOL_RESET_TRIGGER            1U

/* Buzzer IDs (Table 4.2) */
typedef enum
{
    PROTOCOL_BUZZER_ID_NONE       = 0U,
    PROTOCOL_BUZZER_ID_ONCE       = 1U,
    PROTOCOL_BUZZER_ID_TWICE      = 2U,
    PROTOCOL_BUZZER_ID_THRICE     = 3U,
    PROTOCOL_BUZZER_ID_POWER_ON   = 4U
} Protocol_BuzzerID_t;

/* ------------------------------------------------------------ */
/* SyncData bit fields (Table 2.2 / 2.4)                        */
/* ------------------------------------------------------------ */
#define PROTOCOL_DOOR_DOS1                (1U << 0U)
#define PROTOCOL_DOOR_DOS2                (1U << 1U)

#define PROTOCOL_DEFROST_PULLDOWN_AUTO    (1U << 0U)
#define PROTOCOL_DEFROST_MANUAL           (1U << 1U)
#define PROTOCOL_DEFROST_ABNORMAL         (1U << 2U)
#define PROTOCOL_DEFROST_SURVIVAL         (1U << 3U)

#define PROTOCOL_SELFDIAG_TRIGGERED       (1U << 0U)   /* Bit1..7 = test index */
#define PROTOCOL_SELFDIAG_INDEX_SHIFT     1U

#define PROTOCOL_PERIPH_FAN_EVF1          (1U << 0U)   /* byte 20 */
#define PROTOCOL_PERIPH_NTC_CAS1          (1U << 0U)   /* byte 21 */
#define PROTOCOL_PERIPH_NTC_CAS2          (1U << 1U)
#define PROTOCOL_PERIPH_NTC_DES1          (1U << 2U)
#define PROTOCOL_PERIPH_NTC_AMS           (1U << 3U)

#define PROTOCOL_PRODUCTION_MODE_ON       (1U << 0U)

#define PROTOCOL_SYSTEM_STATE_NORMAL                 0U
#define PROTOCOL_SYSTEM_STATE_ABNORMAL_REFRIGERATION 1U
#define PROTOCOL_SYSTEM_STATE_ABNORMAL_SHUTDOWN      2U

#endif /* PROTOCOL_COMMANDS_H */
