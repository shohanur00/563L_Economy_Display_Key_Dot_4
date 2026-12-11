#include "protocol.h"
#include "protocol_parser.h"
#include "uart/uart_driver.h"
#include "board.h"
#include "logger/frontend/logger.h"

#define PROTOCOL_TX_MAX_FRAME_SIZE    255U
#define PROTOCOL_TX_MIN_FRAME_SIZE    6U

static Protocol_FrameHandler_t protocol_frame_handler;
static uint8_t protocol_tx_frame[PROTOCOL_TX_MAX_FRAME_SIZE];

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

static void Protocol_LogFrame(
    const uint8_t *frame,
    uint16_t frame_length
)
{
    static const char hex[] = "0123456789ABCDEF";
    char line[96];
    uint16_t index = 0U;
    bool checksum_valid = Protocol_ValidateChecksum(frame, frame_length);
    bool crc_valid = Protocol_ValidateCRC16(frame, frame_length);

    LOG_INFO(
        LOG_MODULE_SYSTEM,
        "UART1 PACKET: length=%u, direction=%s, checksum=%s, crc=%s",
        frame_length,
        (frame[0] == PROTOCOL_HEADER_SLAVE_TO_MASTER) ?
            "SLAVE->MASTER" : "MASTER->SLAVE",
        checksum_valid ? "OK" : "FAIL",
        crc_valid ? "OK" : "FAIL"
    );

    while (index < frame_length)
    {
        uint16_t position = 0U;
        uint16_t chunk_offset = index;
        uint16_t chunk_end = (uint16_t)(index + 16U);

        if (chunk_end > frame_length)
        {
            chunk_end = frame_length;
        }

        while (index < chunk_end)
        {
            line[position++] = hex[(frame[index] >> 4U) & 0x0FU];
            line[position++] = hex[frame[index] & 0x0FU];
            line[position++] = ' ';
            index++;
        }

        line[position] = 0;
        LOG_INFO(
            LOG_MODULE_SYSTEM,
            "FRAME[%u]: %s",
            chunk_offset,
            line
        );
    }
}

void Protocol_Init(void)
{
    Protocol_SetFrameHandler(Protocol_LogFrame);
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

    if ((set_io->inverter_pwm_rps < 25U) ||
        (set_io->inverter_pwm_rps > 75U) ||
        (set_io->evf2_duty > 100U) ||
        (set_io->evf1_duty > 100U) ||
        (set_io->cof_duty > 100U) ||
        (set_io->reserved != 0U) ||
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

bool Protocol_SendPacket(
    uint8_t        command,
    const uint8_t *payload,
    uint8_t        payload_length
)
{
    uint16_t frame_length;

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

    Protocol_LogFrame(protocol_tx_frame, frame_length);

    UART_Driver_Write(
        COMM_UART_INSTANCE,
        protocol_tx_frame,
        frame_length
    );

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
            if (protocol_frame_handler != 0)
            {
                // protocol_frame_handler(frame, frame_length);
                if (Protocol_ValidateCRC16(frame, frame_length))
                {   
                    LOG_INFO(LOG_MODULE_SYSTEM, "CRC16 Validated");
                    if(Protocol_ValidateChecksum(frame, frame_length))
                    {
                        LOG_INFO(LOG_MODULE_SYSTEM, "Checksum Validated");
                    }
                }
                else {
                    LOG_INFO(LOG_MODULE_SYSTEM, "CRC16 Validation Failed");
                } 
            }
        }
    }
}
