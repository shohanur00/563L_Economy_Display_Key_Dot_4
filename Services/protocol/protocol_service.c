#include "protocol_service.h"
#include "protocol.h"
#include "protocol_codec.h"
#include "protocol_commands.h"
#include "timecore/timecore.h"
#include "logger/frontend/logger.h"

#define PROTOCOL_SERVICE_SYNC_PERIOD_MS    1000U   /* workbook: Master sends Sync every 1 s */

static uint8_t             sync_timer;
static Protocol_SyncData_t sync_data;
static bool                sync_valid;

/* Valid frames only (CheckSum and CRC16 ok) */
static void ProtocolService_OnFrame(const uint8_t *frame, uint16_t frame_length)
{
    if (ProtocolCodec_DecodeSync(frame, frame_length, &sync_data))
    {
        sync_valid = true;
    }
}

static void ProtocolService_LogStatus(void)
{
    uint16_t checksum_errors = 0U;
    uint16_t crc_errors      = 0U;

    (void)Protocol_GetRxErrorCounts(&checksum_errors, &crc_errors);
    LOG_INFO(LOG_MODULE_SYSTEM, "TX Sync, RX bad checksum=%u crc=%u",
             (unsigned int)checksum_errors, (unsigned int)crc_errors);

    if (!sync_valid)
    {
        return;
    }

    /* temperatures in 0.1 degC */
    LOG_INFO(LOG_MODULE_SYSTEM, "FC=%d RC=%d DE=%d AM=%d set=%u/%u door=0x%X defr=0x%X",
             (int)ProtocolCodec_Q8ToDeciC(sync_data.fc_temp_q8),
             (int)ProtocolCodec_Q8ToDeciC(sync_data.rc_temp_q8),
             (int)ProtocolCodec_Q8ToDeciC(sync_data.df_temp_q8),
             (int)ProtocolCodec_Q8ToDeciC(sync_data.ams_temp_q8),
             (unsigned int)sync_data.fc_set_index, (unsigned int)sync_data.rc_set_index,
             (unsigned int)sync_data.door_status, (unsigned int)sync_data.defrost_status);
    LOG_INFO(LOG_MODULE_SYSTEM, "diag=0x%X/%u ins=%u err=0x%X/0x%X prod=%u comm=%u state=%u cnt=%u",
             (unsigned int)sync_data.self_diag, (unsigned int)sync_data.self_diag_seconds,
             (unsigned int)sync_data.ins,
             (unsigned int)sync_data.periph_fan_error, (unsigned int)sync_data.periph_ntc_error,
             (unsigned int)sync_data.production_mode, (unsigned int)sync_data.comm_error,
             (unsigned int)sync_data.system_state, (unsigned int)sync_data.packet_count);
    LOG_INFO(LOG_MODULE_SYSTEM, "CB fwCRC=0x%X%X parCRC=0x%X",
             (unsigned int)(sync_data.cb_firmware_crc >> 16U),
             (unsigned int)(sync_data.cb_firmware_crc & 0xFFFFU),
             (unsigned int)sync_data.cb_parameter_crc);
}

void ProtocolService_Init(void)
{
    Protocol_Init();
    Protocol_SetFrameHandler(ProtocolService_OnFrame);

    sync_valid = false;
    sync_timer = TimeCore_CreateTimer(PROTOCOL_SERVICE_SYNC_PERIOD_MS);
    TimeCore_StartTimer(sync_timer);
}

void ProtocolService_Process(void)
{
    Protocol_Process();

    if (TimeCore_ContinousExpiredEvent(sync_timer))
    {
        const uint8_t dummy = 0x00U;

        (void)Protocol_SendPacket(PROTOCOL_PKT_SYNC, &dummy, 1U);
        ProtocolService_LogStatus();
        sync_valid = false;   /* fresh again only after the next reply */
    }
}

bool     ProtocolService_IsValid(void)            { return sync_valid; }

uint8_t  ProtocolService_GetFcSetIndex(void)      { return sync_data.fc_set_index; }
uint8_t  ProtocolService_GetRcSetIndex(void)      { return sync_data.rc_set_index; }
int16_t  ProtocolService_GetFcTempQ8(void)        { return sync_data.fc_temp_q8; }
int16_t  ProtocolService_GetRcTempQ8(void)        { return sync_data.rc_temp_q8; }
int16_t  ProtocolService_GetDfTempQ8(void)        { return sync_data.df_temp_q8; }
int16_t  ProtocolService_GetAmsTempQ8(void)       { return sync_data.ams_temp_q8; }
uint8_t  ProtocolService_GetDoorStatus(void)      { return sync_data.door_status; }
uint8_t  ProtocolService_GetDefrostStatus(void)   { return sync_data.defrost_status; }
uint8_t  ProtocolService_GetSystemReset(void)     { return sync_data.system_reset; }
uint8_t  ProtocolService_GetSelfDiag(void)        { return sync_data.self_diag; }
uint8_t  ProtocolService_GetSelfDiagSeconds(void) { return sync_data.self_diag_seconds; }
uint8_t  ProtocolService_GetIns(void)             { return sync_data.ins; }
uint8_t  ProtocolService_GetPeriphFanError(void)  { return sync_data.periph_fan_error; }
uint8_t  ProtocolService_GetPeriphNtcError(void)  { return sync_data.periph_ntc_error; }
uint8_t  ProtocolService_GetProductionMode(void)  { return sync_data.production_mode; }
uint8_t  ProtocolService_GetCommError(void)       { return sync_data.comm_error; }
uint8_t  ProtocolService_GetSystemState(void)     { return sync_data.system_state; }
uint8_t  ProtocolService_GetPacketCount(void)     { return sync_data.packet_count; }
uint32_t ProtocolService_GetCbFirmwareCrc(void)   { return sync_data.cb_firmware_crc; }
uint16_t ProtocolService_GetCbParameterCrc(void)  { return sync_data.cb_parameter_crc; }
