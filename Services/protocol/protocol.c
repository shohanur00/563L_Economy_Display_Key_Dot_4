#include "protocol.h"
#include "protocol_parser.h"
#include "uart/uart_driver.h"
#include "board.h"

#define PROTOCOL_TX_MAX_FRAME_SIZE    255U
#define PROTOCOL_TX_MIN_FRAME_SIZE    6U

#ifndef PROTOCOL_RX_VALIDATION_ENABLE
#define PROTOCOL_RX_VALIDATION_ENABLE 1U
#endif

static Protocol_FrameHandler_t protocol_frame_handler;
static uint8_t protocol_tx_frame[PROTOCOL_TX_MAX_FRAME_SIZE];
static uint16_t protocol_tx_frame_length;
static bool protocol_tx_frame_valid;
static uint16_t protocol_rx_checksum_error_count;
static uint16_t protocol_rx_crc_error_count;

static uint16_t Protocol_CalculateCRC16(
    const uint8_t *data,
    uint16_t length
)
{
    static const uint16_t crc_table[16] =
    {
        0x0000U, 0xCC01U, 0xD801U, 0x1400U,
        0xF001U, 0x3C00U, 0x2800U, 0xE401U,
        0xA001U, 0x6C00U, 0x7800U, 0xB401U,
        0x5000U, 0x9C01U, 0x8801U, 0x4400U
    };

    uint16_t crc = 0xFFFFU;
    uint16_t index;
    uint8_t value;

    for (index = 0U; index < length; index++)
    {
        value = (index == 2U) ? 0U : data[index];
        crc = crc_table[(value ^ crc) & 0x0FU] ^ (crc >> 4U);
        crc = crc_table[((value >> 4U) ^ crc) & 0x0FU] ^ (crc >> 4U);
    }

    return (uint16_t)(((crc & 0x00FFU) << 8U) | (crc >> 8U));
}

static uint8_t Protocol_CalculateChecksum(
    const uint8_t *frame,
    uint16_t frame_length
)
{
    uint16_t index;
    uint8_t sum = 0U;

    for (index = 0U; index < frame_length; index++)
    {
        if (index != 2U)
        {
            sum = (uint8_t)(sum + frame[index]);
        }
    }

    return (uint8_t)(0x100U - sum);
}

static bool Protocol_ValidateChecksum(
    const uint8_t *frame,
    uint16_t frame_length
)
{
    if ((frame == 0) ||
        (frame_length < PROTOCOL_TX_MIN_FRAME_SIZE) ||
        (frame_length > PROTOCOL_TX_MAX_FRAME_SIZE))
    {
        return false;
    }

    return (frame[2] == Protocol_CalculateChecksum(frame, frame_length));
}

static bool Protocol_ValidateCRC16(
    const uint8_t *frame,
    uint16_t frame_length
)
{
    uint16_t calculated_crc;
    uint16_t received_crc;

    if ((frame == 0) || (frame_length < PROTOCOL_TX_MIN_FRAME_SIZE))
    {
        return false;
    }

    calculated_crc = Protocol_CalculateCRC16(frame, frame_length - 2U);
    received_crc = (uint16_t)(((uint16_t)frame[frame_length - 2U] << 8U) |
                              frame[frame_length - 1U]);

    return (calculated_crc == received_crc);
}


void Protocol_Init(void)
{
    protocol_frame_handler = 0;
    Protocol_Parser_Init();
}

void Protocol_SetFrameHandler(Protocol_FrameHandler_t handler)
{
    protocol_frame_handler = handler;
}

bool Protocol_BuildPacket(
    uint8_t         command,
    const uint8_t  *payload,
    uint8_t         payload_length,
    uint8_t        *frame,
    uint16_t        frame_capacity,
    uint16_t       *frame_length
)
{
    uint16_t total_length;
    uint16_t crc;

    if ((frame == 0) || (frame_length == 0))
    {
        return false;
    }

    *frame_length = 0U;

    if ((payload_length > 0U) && (payload == 0))
    {
        return false;
    }

    total_length = (uint16_t)payload_length + PROTOCOL_TX_MIN_FRAME_SIZE;

    if ((total_length > PROTOCOL_TX_MAX_FRAME_SIZE) ||
        (frame_capacity < total_length))
    {
        return false;
    }

    frame[0] = PROTOCOL_HEADER_MASTER_TO_SLAVE;
    frame[1] = (uint8_t)total_length;
    frame[2] = 0U;
    frame[3] = command;

    for (uint16_t index = 0U; index < payload_length; index++)
    {
        frame[4U + index] = payload[index];
    }

    crc = Protocol_CalculateCRC16(frame, total_length - 2U);
    frame[total_length - 2U] = (uint8_t)(crc >> 8U);
    frame[total_length - 1U] = (uint8_t)crc;

    frame[2] = Protocol_CalculateChecksum(frame, total_length);
    *frame_length = total_length;

    return true;
}


static bool Protocol_IsValidValveMode(Protocol_ValveMode_t valve)
{
    switch (valve)
    {
        case PROTOCOL_VALVE_OFF:
        case PROTOCOL_VALVE_OO_MODE:
        case PROTOCOL_VALVE_OL_MODE:
        case PROTOCOL_VALVE_OC_MODE:
        case PROTOCOL_VALVE_LC_MODE:
        case PROTOCOL_VALVE_CC_MODE:
        case PROTOCOL_VALVE_CO_MODE:
        case PROTOCOL_VALVE_RESET:
            return true;

        default:
            return false;
    }
}

static bool Protocol_IsValidDamperMode(Protocol_DamperMode_t damper)
{
    return ((damper == PROTOCOL_DAMPER_OFF) ||
            (damper == PROTOCOL_DAMPER_DUAL_AB_CLOSE) ||
            (damper == PROTOCOL_DAMPER_DUAL_A_OPEN) ||
            (damper == PROTOCOL_DAMPER_DUAL_B_OPEN) ||
            (damper == PROTOCOL_DAMPER_DUAL_AB_OPEN) ||
            (damper == PROTOCOL_DAMPER_RESET));
}

static bool Protocol_IsValidBuzzerID(Protocol_BuzzerID_t beep_id)
{
    switch (beep_id)
    {
        case PROTOCOL_BUZZER_ID_NONE:
        case PROTOCOL_BUZZER_ID_ONCE:
        case PROTOCOL_BUZZER_ID_TWICE:
        case PROTOCOL_BUZZER_ID_THRICE:
        case PROTOCOL_BUZZER_ID_POWER_ON:
            return true;

        default:
            return false;
    }
}

bool Protocol_SendSetIO(const Protocol_SetIO_t *set_io)
{
    uint8_t payload[12];

    if (set_io == 0)
    {
        return false;
    }

    if ((set_io->inverter_pwm_rps < PROTOCOL_SETIO_INVERTER_RPS_MIN) ||
        (set_io->inverter_pwm_rps > PROTOCOL_SETIO_INVERTER_RPS_MAX) ||
        (set_io->evf2_duty > PROTOCOL_SETIO_DUTY_MAX) ||
        (set_io->evf1_duty > PROTOCOL_SETIO_DUTY_MAX) ||
        (set_io->cof_duty > PROTOCOL_SETIO_DUTY_MAX) ||
        (set_io->reserved != 0U) ||
        (set_io->status_flags > PROTOCOL_SETIO_STATUS_FLAG_MAX) ||
        !Protocol_IsValidValveMode(set_io->valve) ||
        !Protocol_IsValidDamperMode(set_io->damper) ||
        !Protocol_IsValidBuzzerID(set_io->beep_id))
    {
        return false;
    }

    payload[0]  = set_io->inverter_pwm_rps;
    payload[1]  = set_io->evf2_duty;
    payload[2]  = set_io->evf1_duty;
    payload[3]  = 0U;
    payload[4]  = set_io->cof_duty;
    payload[5]  = (uint8_t)set_io->valve;
    payload[6]  = (uint8_t)set_io->damper;
    payload[7]  = set_io->load1;
    payload[8]  = set_io->load2;
    payload[9]  = set_io->load3;
    payload[10] = (uint8_t)set_io->beep_id;
    payload[11] = set_io->status_flags;

    return Protocol_SendPacket(
        PROTOCOL_CMD_SET_IO,
        payload,
        (uint8_t)sizeof(payload)
    );
}

bool Protocol_SendConfigureLed(
    bool freezer_led_enable,
    bool fridge_led_enable,
    bool uv_led_enable
)
{
    uint8_t payload[4];

    payload[0] = PROTOCOL_CONFIG_ID_LED;
    payload[1] = freezer_led_enable ? 1U : 0U;
    payload[2] = fridge_led_enable ? 1U : 0U;
    payload[3] = uv_led_enable ? 1U : 0U;

    return Protocol_SendPacket(
        PROTOCOL_CMD_CONFIGURE,
        payload,
        (uint8_t)sizeof(payload)
    );
}

static void Protocol_PutU16BE(uint8_t *dest, uint16_t value)
{
    dest[0] = (uint8_t)(value >> 8U);
    dest[1] = (uint8_t)value;
}

bool Protocol_SendConfigureSingleDamper(bool enable)
{
    uint8_t payload[20];

    payload[0] = PROTOCOL_CONFIG_ID_DAMPER;
    payload[1] = enable ? 1U : 0U;

    Protocol_PutU16BE(&payload[2],  PROTOCOL_DAMPER_SINGLE_START_MS);
    Protocol_PutU16BE(&payload[4],  PROTOCOL_DAMPER_SINGLE_STEP_MS);
    Protocol_PutU16BE(&payload[6],  PROTOCOL_DAMPER_SINGLE_STOP_MS);
    Protocol_PutU16BE(&payload[8],  PROTOCOL_DAMPER_SINGLE_TOTAL_STEPS);
    Protocol_PutU16BE(&payload[10], PROTOCOL_DAMPER_SINGLE_EXTRA_CLOSE);
    Protocol_PutU16BE(&payload[12], PROTOCOL_DAMPER_SINGLE_NONE_STEP);
    Protocol_PutU16BE(&payload[14], PROTOCOL_DAMPER_SINGLE_A_STEP);
    Protocol_PutU16BE(&payload[16], PROTOCOL_DAMPER_SINGLE_B_STEP);
    Protocol_PutU16BE(&payload[18], PROTOCOL_DAMPER_SINGLE_AB_STEP);

    return Protocol_SendPacket(
        PROTOCOL_CMD_CONFIGURE,
        payload,
        (uint8_t)sizeof(payload)
    );
}

bool Protocol_GetLastTxFrame(const uint8_t **frame, uint16_t *frame_length)
{
    if ((frame == 0) || (frame_length == 0) || !protocol_tx_frame_valid)
    {
        return false;
    }

    *frame = protocol_tx_frame;
    *frame_length = protocol_tx_frame_length;
    return true;
}

bool Protocol_SendPacket(
    uint8_t        command,
    const uint8_t *payload,
    uint8_t        payload_length
)
{
    uint16_t frame_length;

    protocol_tx_frame_valid = false;
    protocol_tx_frame_length = 0U;

    if (!Protocol_BuildPacket(
            command,
            payload,
            payload_length,
            protocol_tx_frame,
            sizeof(protocol_tx_frame),
            &frame_length))
    {
        return false;
    }

    protocol_tx_frame_length = frame_length;
    protocol_tx_frame_valid = true;

    UART_Driver_Write(
        COMM_UART_INSTANCE,
        protocol_tx_frame,
        frame_length
    );

    return true;
}

bool Protocol_GetRxErrorCounts(uint16_t *checksum_errors, uint16_t *crc_errors)
{
    if ((checksum_errors == 0) || (crc_errors == 0))
    {
        return false;
    }

    *checksum_errors = protocol_rx_checksum_error_count;
    *crc_errors = protocol_rx_crc_error_count;
    return true;
}

void Protocol_Process(void)
{
    uint8_t data;
    const uint8_t *frame;
    uint16_t frame_length;

    while (UART_Driver_ReadByte(COMM_UART_INSTANCE, &data))
    {
        if (Protocol_Parser_PushByte(data, &frame, &frame_length))
        {
#if (PROTOCOL_RX_VALIDATION_ENABLE == 1U)
            /*
             * Only frames that pass CheckSum and CRC16 reach the handler.
             * The same CheckSum/CRC ranges as the TX path are used (see
             * Protocol_BuildPacket). Confirm them against a real Mainboard
             * frame; build with PROTOCOL_RX_VALIDATION_ENABLE=0 to bypass.
             */
            if (!Protocol_ValidateChecksum(frame, frame_length))
            {
                protocol_rx_checksum_error_count++;
                continue;
            }

            if (!Protocol_ValidateCRC16(frame, frame_length))
            {
                protocol_rx_crc_error_count++;
                continue;
            }
#endif

            if (protocol_frame_handler != 0)
            {
                protocol_frame_handler(frame, frame_length);
            }
        }
    }
}
