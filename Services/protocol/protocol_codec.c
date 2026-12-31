#include "protocol_codec.h"
#include "protocol_commands.h"

static Protocol_SyncData_t  sync_data;
static bool                 sync_valid;
static uint32_t             sync_count;

static Protocol_QueryData_t query_data[PROTOCOL_QUERY_CABINET_COUNT];
static bool                 query_valid[PROTOCOL_QUERY_CABINET_COUNT];

/* ============================================================
 * Helpers
 * ============================================================ */

static int16_t Codec_GetS16BE(const uint8_t *p)
{
    return (int16_t)(((uint16_t)p[0] << 8U) | p[1]);
}

static uint16_t Codec_GetU16BE(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8U) | p[1]);
}

static uint32_t Codec_GetU32BE(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24U) | ((uint32_t)p[1] << 16U) |
           ((uint32_t)p[2] << 8U)  |  (uint32_t)p[3];
}

int16_t ProtocolCodec_Q8ToDeciC(int16_t q8)
{
    int32_t scaled = (int32_t)q8 * 10;

    /* round half away from zero */
    scaled += (scaled >= 0) ? 128 : -128;
    return (int16_t)(scaled / 256);
}

/* ============================================================
 * Decoders
 * ============================================================ */

bool ProtocolCodec_DecodeSync(const uint8_t *frame, uint16_t frame_length,
                              Protocol_SyncData_t *out)
{
    if ((frame == 0) || (out == 0) ||
        (frame_length != PROTOCOL_LEN_SYNC_RESP) ||
        ((frame[3] != PROTOCOL_PKT_SYNC) && (frame[3] != PROTOCOL_PKT_COMMAND)))
    {
        return false;
    }

    /* Reject reserved bits and out-of-range enumerated status values. */
    if (((frame[14] & 0xFCU) != 0U) ||
        ((frame[15] & 0xF0U) != 0U) ||
        (frame[16] > 1U) ||
        ((frame[20] & 0xFEU) != 0U) ||
        ((frame[21] & 0xF0U) != 0U) ||
        ((frame[22] & 0xFEU) != 0U) ||
        (frame[23] > 1U) || (frame[24] > 2U))
    {
        return false;
    }

    out->fc_set_index      = frame[4];
    out->rc_set_index      = frame[5];
    out->fc_temp_q8        = Codec_GetS16BE(&frame[6]);
    out->rc_temp_q8        = Codec_GetS16BE(&frame[8]);
    out->df_temp_q8        = Codec_GetS16BE(&frame[10]);
    out->ams_temp_q8       = Codec_GetS16BE(&frame[12]);
    out->door_status       = frame[14];
    out->defrost_status    = frame[15];
    out->system_reset      = frame[16];
    out->self_diag         = frame[17];
    out->self_diag_seconds = frame[18];
    out->ins               = frame[19];
    out->periph_fan_error  = frame[20];
    out->periph_ntc_error  = frame[21];
    out->production_mode   = frame[22];
    out->comm_error        = frame[23];
    out->system_state      = frame[24];
    out->packet_count      = frame[25];
    out->cb_firmware_crc   = Codec_GetU32BE(&frame[26]);
    out->cb_parameter_crc  = Codec_GetU16BE(&frame[30]);

    return true;
}

bool ProtocolCodec_DecodeQuery(const uint8_t *frame, uint16_t frame_length,
                               Protocol_QueryData_t *out)
{
    uint8_t i;

    if ((frame == 0) || (out == 0) ||
        (frame_length != PROTOCOL_LEN_QUERY_RESP) ||
        (frame[3] != PROTOCOL_PKT_QUERY) ||
        (frame[4] > PROTOCOL_QUERY_ARRAY_MAX))
    {
        return false;
    }

    out->array_len = frame[4];

    for (i = 0U; i < PROTOCOL_QUERY_ARRAY_MAX; i++)
    {
        out->value_q8[i] = Codec_GetS16BE(&frame[5U + (2U * i)]);
    }

    return true;
}

/* ============================================================
 * Store
 * ============================================================ */

void ProtocolCodec_Init(void)
{
    uint8_t i;

    sync_valid = false;
    sync_count = 0U;
    sync_data  = (Protocol_SyncData_t){0};

    for (i = 0U; i < PROTOCOL_QUERY_CABINET_COUNT; i++)
    {
        query_valid[i] = false;
        query_data[i]  = (Protocol_QueryData_t){0};
    }
}

void ProtocolCodec_StoreSync(const Protocol_SyncData_t *data)
{
    if (data == 0)
    {
        return;
    }

    sync_data  = *data;
    sync_valid = true;
    sync_count++;
}

void ProtocolCodec_StoreQuery(uint8_t cabinet, const Protocol_QueryData_t *data)
{
    if ((data == 0) || (cabinet >= PROTOCOL_QUERY_CABINET_COUNT))
    {
        return;
    }

    query_data[cabinet]  = *data;
    query_valid[cabinet] = true;
}

/* ============================================================
 * Sync status
 * ============================================================ */

bool     ProtocolStatus_IsValid(void)      { return sync_valid; }
uint32_t ProtocolStatus_GetSyncCount(void) { return sync_count; }

bool ProtocolStatus_GetSnapshot(Protocol_SyncData_t *out)
{
    if ((out == 0) || !sync_valid)
    {
        return false;
    }

    *out = sync_data;
    return true;
}

uint8_t ProtocolStatus_GetFreezerSetIndex(void) { return sync_data.fc_set_index; }
uint8_t ProtocolStatus_GetFridgeSetIndex(void)  { return sync_data.rc_set_index; }

int16_t ProtocolStatus_GetCaS1Q8(void) { return sync_data.fc_temp_q8; }
int16_t ProtocolStatus_GetCaS2Q8(void) { return sync_data.rc_temp_q8; }
int16_t ProtocolStatus_GetDeS1Q8(void) { return sync_data.df_temp_q8; }
int16_t ProtocolStatus_GetAmSQ8(void)  { return sync_data.ams_temp_q8; }

int16_t ProtocolStatus_GetCaS1DeciC(void) { return ProtocolCodec_Q8ToDeciC(sync_data.fc_temp_q8); }
int16_t ProtocolStatus_GetCaS2DeciC(void) { return ProtocolCodec_Q8ToDeciC(sync_data.rc_temp_q8); }
int16_t ProtocolStatus_GetDeS1DeciC(void) { return ProtocolCodec_Q8ToDeciC(sync_data.df_temp_q8); }
int16_t ProtocolStatus_GetAmSDeciC(void)  { return ProtocolCodec_Q8ToDeciC(sync_data.ams_temp_q8); }

bool ProtocolStatus_IsDoS1(void) { return ((sync_data.door_status & PROTOCOL_DOOR_DOS1) != 0U); }
bool ProtocolStatus_IsDoS2(void) { return ((sync_data.door_status & PROTOCOL_DOOR_DOS2) != 0U); }

uint8_t ProtocolStatus_GetDefrostStatus(void) { return sync_data.defrost_status; }
bool ProtocolStatus_IsManualDefrost(void)
{
    return ((sync_data.defrost_status & PROTOCOL_DEFROST_MANUAL) != 0U);
}
bool ProtocolStatus_IsAbnormalDefrost(void)
{
    return ((sync_data.defrost_status & PROTOCOL_DEFROST_ABNORMAL) != 0U);
}
bool ProtocolStatus_IsNormalDefrost(void)
{
    return ((sync_data.defrost_status &
             (PROTOCOL_DEFROST_PULLDOWN_AUTO | PROTOCOL_DEFROST_SURVIVAL)) != 0U);
}
bool ProtocolStatus_IsAnyDefrost(void)
{
    return ((sync_data.defrost_status & 0x0FU) != 0U);
}

bool ProtocolStatus_IsSelfDiagnosisActive(void)
{
    return ((sync_data.self_diag & PROTOCOL_SELFDIAG_TRIGGERED) != 0U);
}
uint8_t ProtocolStatus_GetSelfDiagnosisTest(void)
{
    return (uint8_t)(sync_data.self_diag >> PROTOCOL_SELFDIAG_INDEX_SHIFT);
}
uint8_t ProtocolStatus_GetSelfDiagnosisSeconds(void) { return sync_data.self_diag_seconds; }

bool    ProtocolStatus_IsProductionMode(void)
{
    return ((sync_data.production_mode & PROTOCOL_PRODUCTION_MODE_ON) != 0U);
}
bool    ProtocolStatus_IsCommError(void)           { return (sync_data.comm_error != 0U); }
uint8_t ProtocolStatus_GetSystemState(void)        { return sync_data.system_state; }
uint8_t ProtocolStatus_GetInverterSpeed(void)      { return sync_data.ins; }
uint8_t ProtocolStatus_GetPacketCount(void)        { return sync_data.packet_count; }
bool    ProtocolStatus_IsSystemResetTriggered(void){ return (sync_data.system_reset != 0U); }

uint8_t ProtocolStatus_GetFanErrorBits(void) { return sync_data.periph_fan_error; }
uint8_t ProtocolStatus_GetNtcErrorBits(void) { return sync_data.periph_ntc_error; }

bool ProtocolStatus_IsEvF1Fault(void)
{
    return ((sync_data.periph_fan_error & PROTOCOL_PERIPH_FAN_EVF1) != 0U);
}
bool ProtocolStatus_IsCaS1Error(void)
{
    return ((sync_data.periph_ntc_error & PROTOCOL_PERIPH_NTC_CAS1) != 0U);
}
bool ProtocolStatus_IsCaS2Error(void)
{
    return ((sync_data.periph_ntc_error & PROTOCOL_PERIPH_NTC_CAS2) != 0U);
}
bool ProtocolStatus_IsDeS1Error(void)
{
    return ((sync_data.periph_ntc_error & PROTOCOL_PERIPH_NTC_DES1) != 0U);
}
bool ProtocolStatus_IsAmSError(void)
{
    return ((sync_data.periph_ntc_error & PROTOCOL_PERIPH_NTC_AMS) != 0U);
}

uint32_t ProtocolStatus_GetCbFirmwareCrc(void)  { return sync_data.cb_firmware_crc; }
uint16_t ProtocolStatus_GetCbParameterCrc(void) { return sync_data.cb_parameter_crc; }

/* ============================================================
 * Query status
 * ============================================================ */

bool ProtocolQuery_IsReady(uint8_t cabinet)
{
    return (cabinet < PROTOCOL_QUERY_CABINET_COUNT) && query_valid[cabinet];
}

uint8_t ProtocolQuery_GetArrayLen(uint8_t cabinet)
{
    return ProtocolQuery_IsReady(cabinet) ? query_data[cabinet].array_len : 0U;
}

bool ProtocolQuery_GetValueQ8(uint8_t cabinet, uint8_t index, int16_t *q8)
{
    if ((q8 == 0) || !ProtocolQuery_IsReady(cabinet) ||
        (index >= query_data[cabinet].array_len))
    {
        return false;
    }

    *q8 = query_data[cabinet].value_q8[index];
    return true;
}
