#include "protocol.h"
#include "protocol_parser.h"
#include "uart/uart_driver.h"
#include "board.h"
#include "logger/frontend/logger.h"

static Protocol_FrameHandler_t protocol_frame_handler;

static void Protocol_LogFrame(
    const uint8_t *frame,
    uint16_t frame_length
)
{
    static const char hex[] = "0123456789ABCDEF";
    char line[96];
    uint16_t index = 0U;

    LOG_INFO(
        LOG_MODULE_SYSTEM,
        "UART1 PACKET: length=%u, direction=%s",
        frame_length,
        (frame[0] == PROTOCOL_HEADER_SLAVE_TO_MASTER) ?
            "SLAVE->MASTER" : "MASTER->SLAVE"
    );

    while (index < frame_length)
    {
        uint16_t position = 0U;

        line[position++] = 'R';
        line[position++] = 'X';
        line[position++] = ':';
        line[position++] = ' ';

        while ((index < frame_length) &&
               ((position + 3U) < sizeof(line)))
        {
            line[position++] = hex[(frame[index] >> 4U) & 0x0FU];
            line[position++] = hex[frame[index] & 0x0FU];
            line[position++] = ' ';
            index++;
        }

        line[position] = 0;
        LOG_INFO(LOG_MODULE_SYSTEM, "%s", line);
    }
}

void Protocol_Init(void)
{
    protocol_frame_handler = Protocol_LogFrame;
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
