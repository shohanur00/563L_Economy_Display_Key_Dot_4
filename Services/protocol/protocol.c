#include "protocol.h"
#include "protocol_parser.h"
#include "uart/uart_driver.h"
#include "board.h"

#define PROTOCOL_TX_MAX_FRAME_SIZE    64U
#define PROTOCOL_FRAME_MIN_SIZE       6U

static Protocol_FrameHandler_t protocol_frame_handler;
static uint8_t  protocol_tx_frame[PROTOCOL_TX_MAX_FRAME_SIZE];
static uint16_t protocol_tx_frame_length;
static bool     protocol_tx_frame_valid;
static uint16_t protocol_rx_error_count;

static uint16_t Protocol_CalculateCRC16(const uint8_t *data, uint16_t length)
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
    uint8_t  value;

    for (index = 0U; index < length; index++)
    {
        value = data[index];
        crc = crc_table[(value ^ crc) & 0x0FU] ^ (crc >> 4U);
        crc = crc_table[((value >> 4U) ^ crc) & 0x0FU] ^ (crc >> 4U);
    }

    return (uint16_t)(((crc & 0x00FFU) << 8U) | (crc >> 8U));
}

/* Checksum covers the complete frame, including CRC bytes, except Byte 2. */
static uint8_t Protocol_CalculateChecksum(const uint8_t *frame, uint16_t frame_length)
{
    uint16_t index;
    uint8_t  sum = 0U;

    for (index = 0U; index < frame_length; index++)
    {
        if (index != 2U)
        {
            sum = (uint8_t)(sum + frame[index]);
        }
    }

    return (uint8_t)(0x100U - sum);
}

bool Protocol_IsFrameValid(const uint8_t *frame, uint16_t frame_length)
{
    uint16_t calculated_crc;
    uint16_t received_crc;
    uint16_t index;

    if ((frame == 0) ||
        (frame_length < PROTOCOL_FRAME_MIN_SIZE) ||
        (frame_length > PROTOCOL_TX_MAX_FRAME_SIZE) ||
        (frame[1] != (uint8_t)frame_length) ||
        ((frame[0] != PROTOCOL_HEADER_MASTER_TO_SLAVE) &&
         (frame[0] != PROTOCOL_HEADER_SLAVE_TO_MASTER)))
    {
        return false;
    }

    if (((frame[0] == PROTOCOL_HEADER_MASTER_TO_SLAVE) &&
         !(((frame[3] == PROTOCOL_PKT_SYNC) && (frame_length == PROTOCOL_LEN_SYNC_REQ)) ||
           ((frame[3] == PROTOCOL_PKT_QUERY) && (frame_length == PROTOCOL_LEN_QUERY_REQ)) ||
           ((frame[3] == PROTOCOL_PKT_COMMAND) && (frame_length == PROTOCOL_LEN_COMMAND_REQ)))) ||
        ((frame[0] == PROTOCOL_HEADER_SLAVE_TO_MASTER) &&
         !(((frame[3] == PROTOCOL_PKT_SYNC) && (frame_length == PROTOCOL_LEN_SYNC_RESP)) ||
           ((frame[3] == PROTOCOL_PKT_QUERY) && (frame_length == PROTOCOL_LEN_QUERY_RESP)) ||
           ((frame[3] == PROTOCOL_PKT_COMMAND) && (frame_length == PROTOCOL_LEN_COMMAND_RESP)))))
    {
        return false;
    }

    if (frame[2] != Protocol_CalculateChecksum(frame, frame_length))
    {
        return false;
    }

    {
        uint8_t crc_frame[PROTOCOL_TX_MAX_FRAME_SIZE];

        for (index = 0U; index < frame_length; index++)
        {
            crc_frame[index] = frame[index];
        }
        /* CRC is calculated with the CheckSum byte cleared. */
        crc_frame[2] = 0U;
        calculated_crc = Protocol_CalculateCRC16(crc_frame, (uint16_t)(frame_length - 2U));
    }

    received_crc = (uint16_t)(((uint16_t)frame[frame_length - 2U] << 8U) |
                              frame[frame_length - 1U]);

    return (calculated_crc == received_crc);
}

void Protocol_Init(void)
{
    protocol_frame_handler          = 0;
    protocol_tx_frame_valid         = false;
    protocol_tx_frame_length        = 0U;
    protocol_rx_error_count         = 0U;
    Protocol_Parser_Init();
}

void Protocol_SetFrameHandler(Protocol_FrameHandler_t handler)
{
    protocol_frame_handler = handler;
}

bool Protocol_BuildPacket(
    uint8_t         packet_type,
    const uint8_t  *data,
    uint8_t         data_length,
    uint8_t        *frame,
    uint16_t        frame_capacity,
    uint16_t       *frame_length
)
{
    uint16_t total_length;
    uint16_t crc;
    uint16_t index;

    if ((frame == 0) || (frame_length == 0))
    {
        return false;
    }

    *frame_length = 0U;

    if (((packet_type == PROTOCOL_PKT_SYNC) && (data_length != 1U)) ||
        ((packet_type == PROTOCOL_PKT_QUERY) && (data_length != 1U)) ||
        ((packet_type == PROTOCOL_PKT_COMMAND) && (data_length != 6U)) ||
        (packet_type > PROTOCOL_PKT_COMMAND))
    {
        return false;
    }

    if ((data_length > 0U) && (data == 0))
    {
        return false;
    }

    total_length = (uint16_t)data_length + PROTOCOL_FRAME_MIN_SIZE;

    if ((total_length > PROTOCOL_TX_MAX_FRAME_SIZE) ||
        (frame_capacity < total_length))
    {
        return false;
    }

    frame[0] = PROTOCOL_HEADER_MASTER_TO_SLAVE;
    frame[1] = (uint8_t)total_length;
    frame[2] = 0U;
    frame[3] = packet_type;

    for (index = 0U; index < data_length; index++)
    {
        frame[4U + index] = data[index];
    }

    /* Protocol order: CRC16 with CheckSum=0, then CheckSum over full frame
     * (including CRC bytes) while excluding only Byte 2. */
    frame[2] = 0U;
    crc = Protocol_CalculateCRC16(frame, (uint16_t)(total_length - 2U));
    frame[total_length - 2U] = (uint8_t)(crc >> 8U);
    frame[total_length - 1U] = (uint8_t)crc;
    frame[2] = Protocol_CalculateChecksum(frame, total_length);

    *frame_length = total_length;
    return true;
}

bool Protocol_SendRaw(const uint8_t *frame, uint16_t frame_length)
{
    if ((frame == 0) ||
        (frame_length < PROTOCOL_FRAME_MIN_SIZE) ||
        (frame_length > PROTOCOL_TX_MAX_FRAME_SIZE) ||
        (frame[1] != (uint8_t)frame_length) ||
        (frame[0] != PROTOCOL_HEADER_MASTER_TO_SLAVE) ||
        !Protocol_IsFrameValid(frame, frame_length))
    {
        return false;
    }

    UART_Driver_Write(COMM_UART_INSTANCE, frame, frame_length);
    return true;
}

bool Protocol_SendPacket(
    uint8_t        packet_type,
    const uint8_t *data,
    uint8_t        data_length
)
{
    uint16_t frame_length;

    protocol_tx_frame_valid  = false;
    protocol_tx_frame_length = 0U;

    if (!Protocol_BuildPacket(packet_type, data, data_length,
                              protocol_tx_frame, sizeof(protocol_tx_frame),
                              &frame_length))
    {
        return false;
    }

    protocol_tx_frame_length = frame_length;
    protocol_tx_frame_valid  = true;

    return Protocol_SendRaw(protocol_tx_frame, frame_length);
}

bool Protocol_GetLastTxFrame(const uint8_t **frame, uint16_t *frame_length)
{
    if ((frame == 0) || (frame_length == 0) || !protocol_tx_frame_valid)
    {
        return false;
    }

    *frame        = protocol_tx_frame;
    *frame_length = protocol_tx_frame_length;
    return true;
}

uint16_t Protocol_GetRxErrorCount(void)
{
    return protocol_rx_error_count;
}

void Protocol_Process(void)
{
    uint8_t        data;
    const uint8_t *frame;
    uint16_t       frame_length;

    while (UART_Driver_ReadByte(COMM_UART_INSTANCE, &data))
    {
        if (!Protocol_Parser_PushByte(data, &frame, &frame_length))
        {
            continue;
        }

        if (!Protocol_IsFrameValid(frame, frame_length))
        {
            protocol_rx_error_count++;
            continue;
        }

        if (protocol_frame_handler != 0)
        {
            protocol_frame_handler(frame, frame_length);
        }
    }
}
