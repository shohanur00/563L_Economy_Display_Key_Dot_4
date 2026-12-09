#include "protocol.h"
#include "protocol_parser.h"
#include "uart/uart_driver.h"
#include "board.h"

static Protocol_FrameHandler_t protocol_frame_handler;

void Protocol_Init(void)
{
    protocol_frame_handler = 0;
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
