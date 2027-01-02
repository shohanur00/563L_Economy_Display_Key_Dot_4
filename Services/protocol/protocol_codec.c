#include "protocol_codec.h"
#include "protocol_commands.h"

#define HEADER_SLAVE_TO_MASTER  0x5AU

static int16_t ReadS16(const uint8_t *p)
{
    return (int16_t)(uint16_t)(((uint16_t)p[0] << 8U) | p[1]);
}

bool ProtocolCodec_DecodeSync(const uint8_t *frame, uint16_t frame_length, Protocol_SyncData_t *out)
{
    if ((frame == 0) || (out == 0) ||
        (frame_length != PROTOCOL_SYNC_REPLY_LENGTH) ||
        (frame[0] != HEADER_SLAVE_TO_MASTER) ||
        (frame[3] != PROTOCOL_PKT_SYNC))
    {
        return false;
    }

    out->fc_set_index      = frame[4];
    out->rc_set_index      = frame[5];
    out->fc_temp_q8        = ReadS16(&frame[6]);
    out->rc_temp_q8        = ReadS16(&frame[8]);
    out->df_temp_q8        = ReadS16(&frame[10]);
    out->ams_temp_q8       = ReadS16(&frame[12]);
    out->door_status       = frame[14];
    out->defrost_status    = frame[15];
    out->system_reset      = frame[16];
    out->self_diag         = frame[17];
    out->self_diag_seconds = frame[18];
    out->ins               = frame[19];
    out->periph_fan_error  = frame[20];
    out->periph_ntc_error  = frame[21];
    out->production_mode   = (uint8_t)(frame[22] & 0x01U);
    out->comm_error        = frame[23];
    out->system_state      = frame[24];
    out->packet_count      = frame[25];
    out->cb_firmware_crc   = ((uint32_t)frame[26] << 24U) | ((uint32_t)frame[27] << 16U) |
                             ((uint32_t)frame[28] << 8U)  |  (uint32_t)frame[29];
    out->cb_parameter_crc  = (uint16_t)(((uint16_t)frame[30] << 8U) | frame[31]);
    return true;
}

int16_t ProtocolCodec_Q8ToDeciC(int16_t q8)
{
    int32_t v = (int32_t)q8 * 10;
    v += (v >= 0) ? 128 : -128;
    return (int16_t)(v / 256);
}
