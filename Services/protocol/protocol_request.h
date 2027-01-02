#ifndef PROTOCOL_REQUEST_H
#define PROTOCOL_REQUEST_H

#include <stdbool.h>
#include <stdint.h>

#include "protocol_commands.h"

#ifdef __cplusplus
extern "C" {
#endif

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
bool ProtocolRequest_SetManualDefrostNoAction(void);
bool ProtocolRequest_StartManualDefrost(void);
bool ProtocolRequest_StopManualDefrost(void);
bool ProtocolRequest_SetSelfDiagnosisNoAction(void);
bool ProtocolRequest_StartSelfDiagnosis(void);
bool ProtocolRequest_StopSelfDiagnosis(void);
bool ProtocolRequest_SetSystemResetNoAction(void);
bool ProtocolRequest_ExecuteSystemReset(void);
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
