#ifndef PROTOCOL_REQUEST_H
#define PROTOCOL_REQUEST_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Query cabinet selector (Master -> Slave).
 * The selector is carried in the single Query data byte.
 */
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

/* Send the 7-byte Master -> Slave Sync request. */
bool ProtocolRequest_SendSync(void);

/* Request the Fridge set-temperature array from the Control Board. */
bool ProtocolRequest_QueryFridge(void);

/* Request the Freezer set-temperature array from the Control Board. */
bool ProtocolRequest_QueryFreezer(void);

/*
 * Send a Command packet payload.
 * The payload layout is defined by the 563L protocol specification.
 */
bool ProtocolRequest_SendCommand(const uint8_t *data, uint8_t data_length);

/*
 * Individual Command APIs.
 * Each call updates one field and immediately transmits the complete
 * 6-byte Command Data payload. Other fields retain their previous values.
 */
bool ProtocolRequest_SetIndexFridge(uint8_t index);
bool ProtocolRequest_SetIndexFreezer(uint8_t index);
bool ProtocolRequest_SetManualDefrost(uint8_t action);
bool ProtocolRequest_SetSelfDiagnosis(uint8_t action);
bool ProtocolRequest_SetSystemReset(uint8_t action);
bool ProtocolRequest_SetBuzzerTone(uint8_t tone);
bool ProtocolRequest_SetBuzzerToneNone(void);
bool ProtocolRequest_SetBuzzerToneOnce(void);
bool ProtocolRequest_SetBuzzerToneTwice(void);
bool ProtocolRequest_SetBuzzerToneThrice(void);
bool ProtocolRequest_SetBuzzerTonePowerOn(void);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_REQUEST_H */
