#include "protocol.h"
#include "protocol_parser.h"
#include "uart/uart_driver.h"
#include "board.h"
#include "logger/frontend/logger.h"

static Protocol_FrameHandler_t protocol_frame_handler;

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
        /* Supplier protocol calculates CRC with checksum byte [2] cleared. */
        value = (index == 2U) ? 0U : data[index];
        crc = crc_table[(value ^ crc) & 0x0FU] ^ (crc >> 4U);
        crc = crc_table[((value >> 4U) ^ crc) & 0x0FU] ^ (crc >> 4U);
    }

    return (uint16_t)(((crc & 0x00FFU) << 8U) | (crc >> 8U));
}

static bool Protocol_ValidateChecksum(
    const uint8_t *frame,
    uint16_t frame_length
)
{
    uint16_t index;
    uint16_t sum = 0U;
    uint8_t calculated_checksum;
    uint8_t received_checksum;

    if ((frame_length < 3U) ||
        (frame_length > PROTOCOL_MAX_FRAME_SIZE))
    {
        return false;
    }

    received_checksum = frame[2];

    /*
     * Checksum byte (index 2) is treated as zero.
     * Calculate over the complete frame, including CRC_H and CRC_L.
     */
    for (index = 0U; index < frame_length; index++)
    {
        if (index != 2U)
        {
            sum = (uint16_t)(sum + frame[index]);
        }
    }

    calculated_checksum = (uint8_t)(0x100U - (uint8_t)sum);

    return (received_checksum == calculated_checksum);
}

static bool Protocol_ValidateCRC16(
    const uint8_t *frame,
    uint16_t frame_length
)
{
    uint16_t calculated_crc;
    uint16_t received_crc;

    if (frame_length < 5U)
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
                protocol_frame_handler(frame, frame_length);
            }
        }
    }
}
