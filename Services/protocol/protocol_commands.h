#ifndef PROTOCOL_COMMANDS_H
#define PROTOCOL_COMMANDS_H

/*
 * L3-P1.2 (563L) Display Board <-> Control Board protocol constants.
 * Source: "563L Communication Protocol" workbook. This board is the Master
 * (header 0xA5); the Control Board is the Slave (header 0x5A) and only
 * replies after the Master sent a packet.
 */

/* Packet types (Table 1.1). */
#define PROTOCOL_PKT_SYNC       0x00U
#define PROTOCOL_PKT_QUERY      0x01U
#define PROTOCOL_PKT_COMMAND    0x02U

/* Query cabinet selector (Master -> Slave). */
typedef enum
{
    PROTOCOL_REQUEST_QUERY_FRIDGE  = 0x00U,
    PROTOCOL_REQUEST_QUERY_FREEZER = 0x01U
} ProtocolRequest_QueryCabinet_t;

/* Buzzer tone values (Table 4.2). */
typedef enum
{
    PROTOCOL_BUZZER_TONE_NONE     = 0x00U,
    PROTOCOL_BUZZER_TONE_ONCE     = 0x01U,
    PROTOCOL_BUZZER_TONE_TWICE    = 0x02U,
    PROTOCOL_BUZZER_TONE_THRICE   = 0x03U,
    PROTOCOL_BUZZER_TONE_POWER_ON = 0x04U
} ProtocolRequest_BuzzerTone_t;

/* Manual defrost command values. */
typedef enum
{
    PROTOCOL_MANUAL_DEFROST_NO_ACTION = 0x00U,
    PROTOCOL_MANUAL_DEFROST_START     = 0x01U,
    PROTOCOL_MANUAL_DEFROST_STOP      = 0x02U
} ProtocolRequest_ManualDefrost_t;

/* Self-diagnosis command values. */
typedef enum
{
    PROTOCOL_SELF_DIAGNOSIS_NO_ACTION = 0x00U,
    PROTOCOL_SELF_DIAGNOSIS_START     = 0x01U,
    PROTOCOL_SELF_DIAGNOSIS_STOP      = 0x02U
} ProtocolRequest_SelfDiagnosis_t;

/* System reset command values. */
typedef enum
{
    PROTOCOL_SYSTEM_RESET_NO_ACTION = 0x00U,
    PROTOCOL_SYSTEM_RESET_EXECUTE   = 0x01U
} ProtocolRequest_SystemReset_t;

#endif /* PROTOCOL_COMMANDS_H */
