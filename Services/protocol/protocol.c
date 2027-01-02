#include "protocol.h"
#include "protocol_parser.h"
#include "uart/uart_driver.h"
#include "board.h"

#define PROTOCOL_TX_MAX_FRAME_SIZE    64U
#define PROTOCOL_FRAME_MIN_SIZE       6U

static Protocol_FrameHandler_t protocol_frame_handler;
static uint16_t protocol_rx_checksum_error_count;
static uint16_t protocol_rx_crc_error_count;

/* CRC16 over a frame without its CRC bytes; Byte2 (CheckSum) is taken as 0. */
static uint16_t Protocol_CalculateCRC16(const uint8_t *frame, uint16_t length)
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
        value = (index == 2U) ? 0U : frame[index];
        crc = crc_table[(value ^ crc) & 0x0FU] ^ (crc >> 4U);
        crc = crc_table[((value >> 4U) ^ crc) & 0x0FU] ^ (crc >> 4U);
    }

    return (uint16_t)(((crc & 0x00FFU) << 8U) | (crc >> 8U));
}

/* 0x100 - sum of every byte except Byte2 (the CRC bytes are included). */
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

void Protocol_Init(void)
{
    protocol_frame_handler           = 0;
    protocol_rx_checksum_error_count = 0U;
    protocol_rx_crc_error_count      = 0U;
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

    if ((data_length > 0U) && (data == 0))
    {
        return false;
    }

    total_length = (uint16_t)data_length + PROTOCOL_FRAME_MIN_SIZE;

    if ((total_length > PROTOCOL_TX_MAX_FRAME_SIZE) || (frame_capacity < total_length))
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

    /* CRC first (CheckSum taken as 0), then CheckSum over the whole frame */
    crc = Protocol_CalculateCRC16(frame, (uint16_t)(total_length - 2U));
    frame[total_length - 2U] = (uint8_t)(crc >> 8U);
    frame[total_length - 1U] = (uint8_t)crc;
    frame[2] = Protocol_CalculateChecksum(frame, total_length);

    *frame_length = total_length;
    return true;
}

bool Protocol_SendPacket(
    uint8_t        packet_type,
    const uint8_t *data,
    uint8_t        data_length
)
{
    uint8_t  frame[PROTOCOL_TX_MAX_FRAME_SIZE];
    uint16_t frame_length;

    if (!Protocol_BuildPacket(packet_type, data, data_length,
                              frame, sizeof(frame), &frame_length))
    {
        return false;
    }

    UART_Driver_Write(COMM_UART_INSTANCE, frame, frame_length);
    return true;
}

bool Protocol_GetRxErrorCounts(uint16_t *checksum_errors, uint16_t *crc_errors)
{
    if ((checksum_errors == 0) || (crc_errors == 0))
    {
        return false;
    }

    *checksum_errors = protocol_rx_checksum_error_count;
    *crc_errors      = protocol_rx_crc_error_count;
    return true;
}

void Protocol_Process(void)
{
    uint8_t        data;
    const uint8_t *frame;
    uint16_t       frame_length;
    uint16_t       received_crc;

    while (UART_Driver_ReadByte(COMM_UART_INSTANCE, &data))
    {
        if (!Protocol_Parser_PushByte(data, &frame, &frame_length))
        {
            continue;
        }

        if (frame[2] != Protocol_CalculateChecksum(frame, frame_length))
        {
            protocol_rx_checksum_error_count++;
            continue;
        }

        received_crc = (uint16_t)(((uint16_t)frame[frame_length - 2U] << 8U) |
                                  frame[frame_length - 1U]);

        if (received_crc != Protocol_CalculateCRC16(frame, (uint16_t)(frame_length - 2U)))
        {
            protocol_rx_crc_error_count++;
            continue;
        }

        if (protocol_frame_handler != 0)
        {
            protocol_frame_handler(frame, frame_length);
        }
    }
}
