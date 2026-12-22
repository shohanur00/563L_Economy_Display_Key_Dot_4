/**
 * @file    protocol_codec.h
 * @brief   Decode the Mainboard heartbeat (S->M, CMD 0x03, every 500 ms)
 *          and give simple getters for every field.
 *
 * Layout source: S.B563ZBW.1 Board Communication Protocol V2, sheet
 * "SetIO&HeartBeat". All multi-byte fields are Big Endian. The frame is
 * 59 bytes (Byte0..Byte58).
 *
 * Usage:
 *     // in the Protocol frame handler (frames are already CheckSum/CRC valid)
 *     ProtocolCodec_OnFrame(frame, frame_length);
 *
 *     // anywhere in the main loop
 *     if (ProtocolStatus_IsValid())
 *     {
 *         int16_t fridge_deci_c = ProtocolStatus_GetCaS2DeciC();
 *     }
 *
 * UNCONFIRMED ASSUMPTIONS (verify on hardware):
 *   - "Q8" sensor values are signed 16-bit with 8 fractional bits
 *     (value / 256 = degC). The workbook only says "Q8".
 *   - GPIO IN is a 16-bit Big Endian word; BITn is bit n of that word.
 *   - Q8 -> deci-degC conversion truncates toward zero.
 */

#ifndef PROTOCOL_CODEC_H
#define PROTOCOL_CODEC_H

#include <stdbool.h>
#include <stdint.h>

#include "protocol_commands.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PROTOCOL_HEARTBEAT_FRAME_LENGTH   59U

/* GPIO IN bit masks (PROTOCOL_GPIO_IN_*) are in protocol_commands.h. */

typedef struct
{
    /* Sensors, raw Q8 (degC * 256). */
    int16_t  cas2_q8;                 /* Byte4..5   */
    int16_t  cas3_q8;                 /* Byte6..7   */
    int16_t  des2_q8;                 /* Byte8..9   */
    int16_t  ams_q8;                  /* Byte10..11 */
    int16_t  cas1_q8;                 /* Byte12..13 */
    int16_t  des1_q8;                 /* Byte14..15 */

    uint16_t gpio_in;                 /* Byte18..19 */
    uint8_t  display_config_flag;     /* Byte20     */

    uint8_t  inverter_freq_ave;       /* Byte21     */
    uint8_t  inverter_freq;           /* Byte22     */
    uint8_t  inverter_board_type;     /* Byte23     */
    uint8_t  inverter_comp_type;      /* Byte24     */
    uint16_t inverter_command_speed;  /* Byte25..26 */
    uint16_t inverter_real_speed;     /* Byte27..28 */
    uint16_t inverter_power;          /* Byte29..30 */
    uint16_t inverter_voltage;        /* Byte31..32 */
    uint32_t inverter_error_type;     /* Byte33..36 */
    uint32_t inverter_version;        /* Byte37..40 */
    uint8_t  inverter_fct_status_flag;        /* Byte41 */
    uint8_t  inverter_fct_status_flag_ever;   /* Byte42 */
    uint8_t  inverter_fct_status_clear_cnt;   /* Byte43 */
    uint8_t  inverter_swdio_short_fault_cnt;  /* Byte44 */

    uint16_t power_meter_current;     /* Byte45..46 */
    uint16_t power_meter_f_current;   /* Byte47..48 */
    uint16_t power_meter_voltage;     /* Byte49..50 */
    uint16_t power_meter_power;       /* Byte51..52 */
    uint16_t power_meter_energy_kwh;  /* Byte53..54 */
    uint16_t power_meter_freq;        /* Byte55..56 */
} Protocol_Heartbeat_t;

/* ---------------------------------------------------------------------------
 * Decoding
 * ------------------------------------------------------------------------ */

/* Pure decode of one heartbeat frame. false if header/CMD/length do not match. */
bool ProtocolCodec_DecodeHeartbeat(
    const uint8_t        *frame,
    uint16_t              frame_length,
    Protocol_Heartbeat_t *out
);

/*
 * Call from the protocol frame handler. Decodes heartbeat frames into the
 * internal snapshot used by the getters below, ignores every other frame.
 * Returns true when the frame was a heartbeat.
 */
bool ProtocolCodec_OnFrame(const uint8_t *frame, uint16_t frame_length);

/* Copy of the whole snapshot (false until the first heartbeat arrives). */
bool ProtocolStatus_GetSnapshot(Protocol_Heartbeat_t *out);

/* ---------------------------------------------------------------------------
 * Status
 * ------------------------------------------------------------------------ */

bool     ProtocolStatus_IsValid(void);          /* at least one heartbeat decoded */
uint32_t ProtocolStatus_GetHeartbeatCount(void);

/* Q8 (degC * 256) -> tenths of a degree, e.g. -27.5 degC -> -275. */
int16_t  ProtocolCodec_Q8ToDeciC(int16_t q8);

/* ---------------------------------------------------------------------------
 * Sensors. Raw Q8 and tenths-of-degC for each.
 * CaS = cabinet, DeS = defrost, AmS = ambient.
 * ------------------------------------------------------------------------ */

int16_t ProtocolStatus_GetCaS1Q8(void);
int16_t ProtocolStatus_GetCaS2Q8(void);
int16_t ProtocolStatus_GetCaS3Q8(void);
int16_t ProtocolStatus_GetDeS1Q8(void);
int16_t ProtocolStatus_GetDeS2Q8(void);
int16_t ProtocolStatus_GetAmSQ8(void);

int16_t ProtocolStatus_GetCaS1DeciC(void);
int16_t ProtocolStatus_GetCaS2DeciC(void);
int16_t ProtocolStatus_GetCaS3DeciC(void);
int16_t ProtocolStatus_GetDeS1DeciC(void);
int16_t ProtocolStatus_GetDeS2DeciC(void);
int16_t ProtocolStatus_GetAmSDeciC(void);

/* ---------------------------------------------------------------------------
 * GPIO IN flags
 * ------------------------------------------------------------------------ */

uint16_t ProtocolStatus_GetGpioIn(void);

bool ProtocolStatus_IsCondenserFanFault(void);
bool ProtocolStatus_IsDisplayComError(void);
bool ProtocolStatus_IsInverterComError(void);
bool ProtocolStatus_IsOvpFault(void);
bool ProtocolStatus_IsFridgeFanFault(void);
bool ProtocolStatus_IsFreezerFanFault(void);
bool ProtocolStatus_IsDoS1(void);
bool ProtocolStatus_IsDoS2(void);

uint8_t ProtocolStatus_GetDisplayConfigFlag(void);

/* ---------------------------------------------------------------------------
 * Inverter
 * ------------------------------------------------------------------------ */

uint8_t  ProtocolStatus_GetInverterFreqAve(void);
uint8_t  ProtocolStatus_GetInverterFreq(void);
uint8_t  ProtocolStatus_GetInverterBoardType(void);
uint8_t  ProtocolStatus_GetInverterCompType(void);
uint16_t ProtocolStatus_GetInverterCommandSpeed(void);
uint16_t ProtocolStatus_GetInverterRealSpeed(void);
uint16_t ProtocolStatus_GetInverterPower(void);
uint16_t ProtocolStatus_GetInverterVoltage(void);
uint32_t ProtocolStatus_GetInverterErrorType(void);
uint32_t ProtocolStatus_GetInverterVersion(void);
uint8_t  ProtocolStatus_GetInverterFctStatusFlag(void);
uint8_t  ProtocolStatus_GetInverterFctStatusFlagEver(void);
uint8_t  ProtocolStatus_GetInverterFctStatusClearCnt(void);
uint8_t  ProtocolStatus_GetInverterSwdioShortFaultCnt(void);

/* ---------------------------------------------------------------------------
 * Power meter (raw register values, units not given in the workbook)
 * ------------------------------------------------------------------------ */

uint16_t ProtocolStatus_GetPowerMeterCurrent(void);
uint16_t ProtocolStatus_GetPowerMeterFCurrent(void);
uint16_t ProtocolStatus_GetPowerMeterVoltage(void);
uint16_t ProtocolStatus_GetPowerMeterPower(void);
uint16_t ProtocolStatus_GetPowerMeterEnergyKwh(void);
uint16_t ProtocolStatus_GetPowerMeterFreq(void);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_CODEC_H */
