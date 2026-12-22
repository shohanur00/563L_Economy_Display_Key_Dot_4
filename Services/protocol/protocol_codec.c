#include "protocol_codec.h"

#include "protocol_parser.h"
#include "protocol_commands.h"

static Protocol_Heartbeat_t protocol_status;
static bool                 protocol_status_valid;
static uint32_t             protocol_heartbeat_count;

/* --------------------------------------------------------------------------
 * Big Endian helpers
 * ------------------------------------------------------------------------ */

static uint16_t ProtocolCodec_GetU16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8U) | (uint16_t)p[1]);
}

static uint32_t ProtocolCodec_GetU32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24U) |
           ((uint32_t)p[1] << 16U) |
           ((uint32_t)p[2] << 8U)  |
            (uint32_t)p[3];
}

/* --------------------------------------------------------------------------
 * Decoding
 * ------------------------------------------------------------------------ */

bool ProtocolCodec_DecodeHeartbeat(
    const uint8_t        *frame,
    uint16_t              frame_length,
    Protocol_Heartbeat_t *out
)
{
    if ((frame == 0) || (out == 0))
    {
        return false;
    }

    if ((frame_length != PROTOCOL_HEARTBEAT_FRAME_LENGTH) ||
        (frame[0] != PROTOCOL_HEADER_SLAVE_TO_MASTER) ||
        (frame[1] != PROTOCOL_HEARTBEAT_FRAME_LENGTH) ||
        (frame[3] != PROTOCOL_CMD_SET_IO))   /* heartbeat uses CMD 0x03 */
    {
        return false;
    }

    out->cas2_q8 = (int16_t)ProtocolCodec_GetU16(&frame[4]);
    out->cas3_q8 = (int16_t)ProtocolCodec_GetU16(&frame[6]);
    out->des2_q8 = (int16_t)ProtocolCodec_GetU16(&frame[8]);
    out->ams_q8  = (int16_t)ProtocolCodec_GetU16(&frame[10]);
    out->cas1_q8 = (int16_t)ProtocolCodec_GetU16(&frame[12]);
    out->des1_q8 = (int16_t)ProtocolCodec_GetU16(&frame[14]);

    /* Byte16..17 unused. */
    out->gpio_in             = ProtocolCodec_GetU16(&frame[18]);
    out->display_config_flag = frame[20];

    out->inverter_freq_ave      = frame[21];
    out->inverter_freq          = frame[22];
    out->inverter_board_type    = frame[23];
    out->inverter_comp_type     = frame[24];
    out->inverter_command_speed = ProtocolCodec_GetU16(&frame[25]);
    out->inverter_real_speed    = ProtocolCodec_GetU16(&frame[27]);
    out->inverter_power         = ProtocolCodec_GetU16(&frame[29]);
    out->inverter_voltage       = ProtocolCodec_GetU16(&frame[31]);
    out->inverter_error_type    = ProtocolCodec_GetU32(&frame[33]);
    out->inverter_version       = ProtocolCodec_GetU32(&frame[37]);
    out->inverter_fct_status_flag       = frame[41];
    out->inverter_fct_status_flag_ever  = frame[42];
    out->inverter_fct_status_clear_cnt  = frame[43];
    out->inverter_swdio_short_fault_cnt = frame[44];

    out->power_meter_current    = ProtocolCodec_GetU16(&frame[45]);
    out->power_meter_f_current  = ProtocolCodec_GetU16(&frame[47]);
    out->power_meter_voltage    = ProtocolCodec_GetU16(&frame[49]);
    out->power_meter_power      = ProtocolCodec_GetU16(&frame[51]);
    out->power_meter_energy_kwh = ProtocolCodec_GetU16(&frame[53]);
    out->power_meter_freq       = ProtocolCodec_GetU16(&frame[55]);

    return true;
}

bool ProtocolCodec_OnFrame(const uint8_t *frame, uint16_t frame_length)
{
    Protocol_Heartbeat_t decoded;

    if (!ProtocolCodec_DecodeHeartbeat(frame, frame_length, &decoded))
    {
        return false;
    }

    protocol_status = decoded;
    protocol_status_valid = true;
    protocol_heartbeat_count++;
    return true;
}

bool ProtocolStatus_GetSnapshot(Protocol_Heartbeat_t *out)
{
    if ((out == 0) || !protocol_status_valid)
    {
        return false;
    }

    *out = protocol_status;
    return true;
}

bool ProtocolStatus_IsValid(void)
{
    return protocol_status_valid;
}

uint32_t ProtocolStatus_GetHeartbeatCount(void)
{
    return protocol_heartbeat_count;
}

int16_t ProtocolCodec_Q8ToDeciC(int16_t q8)
{
    return (int16_t)(((int32_t)q8 * 10) / 256);
}

/* --------------------------------------------------------------------------
 * Getters. Before the first heartbeat every getter returns 0 / false.
 * ------------------------------------------------------------------------ */

int16_t ProtocolStatus_GetCaS1Q8(void)
{
    return protocol_status.cas1_q8;
}

int16_t ProtocolStatus_GetCaS1DeciC(void)
{
    return ProtocolCodec_Q8ToDeciC(protocol_status.cas1_q8);
}

int16_t ProtocolStatus_GetCaS2Q8(void)
{
    return protocol_status.cas2_q8;
}

int16_t ProtocolStatus_GetCaS2DeciC(void)
{
    return ProtocolCodec_Q8ToDeciC(protocol_status.cas2_q8);
}

int16_t ProtocolStatus_GetCaS3Q8(void)
{
    return protocol_status.cas3_q8;
}

int16_t ProtocolStatus_GetCaS3DeciC(void)
{
    return ProtocolCodec_Q8ToDeciC(protocol_status.cas3_q8);
}

int16_t ProtocolStatus_GetDeS1Q8(void)
{
    return protocol_status.des1_q8;
}

int16_t ProtocolStatus_GetDeS1DeciC(void)
{
    return ProtocolCodec_Q8ToDeciC(protocol_status.des1_q8);
}

int16_t ProtocolStatus_GetDeS2Q8(void)
{
    return protocol_status.des2_q8;
}

int16_t ProtocolStatus_GetDeS2DeciC(void)
{
    return ProtocolCodec_Q8ToDeciC(protocol_status.des2_q8);
}

int16_t ProtocolStatus_GetAmSQ8(void)
{
    return protocol_status.ams_q8;
}

int16_t ProtocolStatus_GetAmSDeciC(void)
{
    return ProtocolCodec_Q8ToDeciC(protocol_status.ams_q8);
}

bool ProtocolStatus_IsCondenserFanFault(void)
{
    return (protocol_status.gpio_in & PROTOCOL_GPIO_IN_FAN_CONDENSER_FAULT) != 0U;
}

bool ProtocolStatus_IsDisplayComError(void)
{
    return (protocol_status.gpio_in & PROTOCOL_GPIO_IN_DISPLAY_COM_ERROR) != 0U;
}

bool ProtocolStatus_IsInverterComError(void)
{
    return (protocol_status.gpio_in & PROTOCOL_GPIO_IN_INVERTER_COM_ERROR) != 0U;
}

bool ProtocolStatus_IsOvpFault(void)
{
    return (protocol_status.gpio_in & PROTOCOL_GPIO_IN_OVP_FAULT) != 0U;
}

bool ProtocolStatus_IsFridgeFanFault(void)
{
    return (protocol_status.gpio_in & PROTOCOL_GPIO_IN_FAN_FRIDGE_FAULT) != 0U;
}

bool ProtocolStatus_IsFreezerFanFault(void)
{
    return (protocol_status.gpio_in & PROTOCOL_GPIO_IN_FAN_FREEZER_FAULT) != 0U;
}

bool ProtocolStatus_IsDoS1(void)
{
    return (protocol_status.gpio_in & PROTOCOL_GPIO_IN_DOS1) != 0U;
}

bool ProtocolStatus_IsDoS2(void)
{
    return (protocol_status.gpio_in & PROTOCOL_GPIO_IN_DOS2) != 0U;
}

uint8_t ProtocolStatus_GetInverterFreqAve(void)
{
    return protocol_status.inverter_freq_ave;
}

uint8_t ProtocolStatus_GetInverterFreq(void)
{
    return protocol_status.inverter_freq;
}

uint8_t ProtocolStatus_GetInverterBoardType(void)
{
    return protocol_status.inverter_board_type;
}

uint8_t ProtocolStatus_GetInverterCompType(void)
{
    return protocol_status.inverter_comp_type;
}

uint8_t ProtocolStatus_GetInverterFctStatusFlag(void)
{
    return protocol_status.inverter_fct_status_flag;
}

uint8_t ProtocolStatus_GetInverterFctStatusFlagEver(void)
{
    return protocol_status.inverter_fct_status_flag_ever;
}

uint8_t ProtocolStatus_GetInverterFctStatusClearCnt(void)
{
    return protocol_status.inverter_fct_status_clear_cnt;
}

uint8_t ProtocolStatus_GetInverterSwdioShortFaultCnt(void)
{
    return protocol_status.inverter_swdio_short_fault_cnt;
}

uint8_t ProtocolStatus_GetDisplayConfigFlag(void)
{
    return protocol_status.display_config_flag;
}

uint16_t ProtocolStatus_GetInverterCommandSpeed(void)
{
    return protocol_status.inverter_command_speed;
}

uint16_t ProtocolStatus_GetInverterRealSpeed(void)
{
    return protocol_status.inverter_real_speed;
}

uint16_t ProtocolStatus_GetInverterPower(void)
{
    return protocol_status.inverter_power;
}

uint16_t ProtocolStatus_GetInverterVoltage(void)
{
    return protocol_status.inverter_voltage;
}

uint16_t ProtocolStatus_GetPowerMeterCurrent(void)
{
    return protocol_status.power_meter_current;
}

uint16_t ProtocolStatus_GetPowerMeterFCurrent(void)
{
    return protocol_status.power_meter_f_current;
}

uint16_t ProtocolStatus_GetPowerMeterVoltage(void)
{
    return protocol_status.power_meter_voltage;
}

uint16_t ProtocolStatus_GetPowerMeterPower(void)
{
    return protocol_status.power_meter_power;
}

uint16_t ProtocolStatus_GetPowerMeterEnergyKwh(void)
{
    return protocol_status.power_meter_energy_kwh;
}

uint16_t ProtocolStatus_GetPowerMeterFreq(void)
{
    return protocol_status.power_meter_freq;
}

uint16_t ProtocolStatus_GetGpioIn(void)
{
    return protocol_status.gpio_in;
}

uint32_t ProtocolStatus_GetInverterErrorType(void)
{
    return protocol_status.inverter_error_type;
}

uint32_t ProtocolStatus_GetInverterVersion(void)
{
    return protocol_status.inverter_version;
}
