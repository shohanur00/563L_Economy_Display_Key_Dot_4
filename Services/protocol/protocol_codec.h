/**
 * @file    protocol_codec.h
 * @brief   Decode Control Board replies (SyncData, QueryData) and give simple
 *          getters. Layout source: "563L Communication Protocol" workbook.
 *
 * Temperatures are S16 Q8 (degC * 256), Big Endian. The *DeciC getters round
 * to the nearest 0.1 degC (the Display rounds again to whole degC).
 */

#ifndef PROTOCOL_CODEC_H
#define PROTOCOL_CODEC_H

#include <stdbool.h>
#include <stdint.h>

#include "protocol_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---- Decoders (frames must already be CheckSum / CRC valid) ---- */
bool ProtocolCodec_DecodeSync(const uint8_t *frame, uint16_t frame_length,
                              Protocol_SyncData_t *out);
bool ProtocolCodec_DecodeQuery(const uint8_t *frame, uint16_t frame_length,
                               Protocol_QueryData_t *out);

int16_t ProtocolCodec_Q8ToDeciC(int16_t q8);

/* ---- Store (called by protocol_control) ---- */
void ProtocolCodec_Init(void);
void ProtocolCodec_StoreSync(const Protocol_SyncData_t *data);
void ProtocolCodec_StoreQuery(uint8_t cabinet, const Protocol_QueryData_t *data);

/* ---- Sync status ---- */
bool     ProtocolStatus_IsValid(void);              /* at least one SyncData stored */
uint32_t ProtocolStatus_GetSyncCount(void);
bool     ProtocolStatus_GetSnapshot(Protocol_SyncData_t *out);

uint8_t  ProtocolStatus_GetFreezerSetIndex(void);
uint8_t  ProtocolStatus_GetFridgeSetIndex(void);

int16_t  ProtocolStatus_GetCaS1Q8(void);            /* Freezer cabinet */
int16_t  ProtocolStatus_GetCaS2Q8(void);            /* Fridge cabinet  */
int16_t  ProtocolStatus_GetDeS1Q8(void);
int16_t  ProtocolStatus_GetAmSQ8(void);
int16_t  ProtocolStatus_GetCaS1DeciC(void);
int16_t  ProtocolStatus_GetCaS2DeciC(void);
int16_t  ProtocolStatus_GetDeS1DeciC(void);
int16_t  ProtocolStatus_GetAmSDeciC(void);

bool     ProtocolStatus_IsDoS1(void);
bool     ProtocolStatus_IsDoS2(void);

uint8_t  ProtocolStatus_GetDefrostStatus(void);     /* PROTOCOL_DEFROST_* bits */
bool     ProtocolStatus_IsManualDefrost(void);
bool     ProtocolStatus_IsAbnormalDefrost(void);
bool     ProtocolStatus_IsNormalDefrost(void);      /* pulldown/automatic or survival */
bool     ProtocolStatus_IsAnyDefrost(void);

bool     ProtocolStatus_IsSelfDiagnosisActive(void);
uint8_t  ProtocolStatus_GetSelfDiagnosisTest(void);     /* tXX */
uint8_t  ProtocolStatus_GetSelfDiagnosisSeconds(void);  /* SSS */

bool     ProtocolStatus_IsProductionMode(void);
bool     ProtocolStatus_IsCommError(void);
uint8_t  ProtocolStatus_GetSystemState(void);           /* PROTOCOL_SYSTEM_STATE_* */
uint8_t  ProtocolStatus_GetInverterSpeed(void);
uint8_t  ProtocolStatus_GetPacketCount(void);
bool     ProtocolStatus_IsSystemResetTriggered(void);

uint8_t  ProtocolStatus_GetFanErrorBits(void);          /* byte 20 */
uint8_t  ProtocolStatus_GetNtcErrorBits(void);          /* byte 21 */
bool     ProtocolStatus_IsEvF1Fault(void);
bool     ProtocolStatus_IsCaS1Error(void);
bool     ProtocolStatus_IsCaS2Error(void);
bool     ProtocolStatus_IsDeS1Error(void);
bool     ProtocolStatus_IsAmSError(void);

uint32_t ProtocolStatus_GetCbFirmwareCrc(void);
uint16_t ProtocolStatus_GetCbParameterCrc(void);

/* ---- Query status (set-temperature arrays) ---- */
bool     ProtocolQuery_IsReady(uint8_t cabinet);
uint8_t  ProtocolQuery_GetArrayLen(uint8_t cabinet);
/* Q8 value of one set-temperature index; false if not ready or out of range */
bool     ProtocolQuery_GetValueQ8(uint8_t cabinet, uint8_t index, int16_t *q8);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_CODEC_H */
