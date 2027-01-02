#ifndef PROTOCOL_SERVICE_H
#define PROTOCOL_SERVICE_H

#include <stdint.h>
#include <stdbool.h>

void ProtocolService_Init(void);      /* protocol layer + 1 s Sync timer */
void ProtocolService_Process(void);   /* RX drain + periodic Sync TX; call every loop */

/* True while the latest Sync reply is fresh (decoded since the last Sync was sent) */
bool ProtocolService_IsValid(void);

/* Latest Sync reply fields (workbook table 2.1). Temperatures are S16 Q8 (1/256 degC). */
uint8_t  ProtocolService_GetFcSetIndex(void);
uint8_t  ProtocolService_GetRcSetIndex(void);
int16_t  ProtocolService_GetFcTempQ8(void);
int16_t  ProtocolService_GetRcTempQ8(void);
int16_t  ProtocolService_GetDfTempQ8(void);
int16_t  ProtocolService_GetAmsTempQ8(void);
uint8_t  ProtocolService_GetDoorStatus(void);
uint8_t  ProtocolService_GetDefrostStatus(void);
uint8_t  ProtocolService_GetSystemReset(void);
uint8_t  ProtocolService_GetSelfDiag(void);
uint8_t  ProtocolService_GetSelfDiagSeconds(void);
uint8_t  ProtocolService_GetIns(void);
uint8_t  ProtocolService_GetPeriphFanError(void);
uint8_t  ProtocolService_GetPeriphNtcError(void);
uint8_t  ProtocolService_GetProductionMode(void);
uint8_t  ProtocolService_GetCommError(void);
uint8_t  ProtocolService_GetSystemState(void);
uint8_t  ProtocolService_GetPacketCount(void);
uint32_t ProtocolService_GetCbFirmwareCrc(void);
uint16_t ProtocolService_GetCbParameterCrc(void);

#endif
