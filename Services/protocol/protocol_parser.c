#include "protocol_parser.h"

static uint8_t protocol_frame[PROTOCOL_MAX_FRAME_SIZE];
static uint16_t protocol_frame_index;
static uint16_t protocol_expected_frame_length;

static bool Protocol_Parser_IsHeader(uint8_t data)
{
    return ((data == PROTOCOL_HEADER_MASTER_TO_SLAVE) ||
            (data == PROTOCOL_HEADER_SLAVE_TO_MASTER));
}

void Protocol_Parser_Init(void)
{
    protocol_frame_index = 0U;
    protocol_expected_frame_length = 0U;
}

bool Protocol_Parser_PushByte(
    uint8_t         data,
    const uint8_t **frame,
    uint16_t       *frame_length
)
{
    uint8_t length_field;

    if ((frame == 0) || (frame_length == 0))
    {
        return false;
    }

    *frame = 0;
    *frame_length = 0U;

    if (protocol_frame_index == 0U)
    {
        if (Protocol_Parser_IsHeader(data))
        {
            protocol_frame[0] = data;
            protocol_frame_index = 1U;
        }

        return false;
    }

    if (protocol_frame_index == 1U)
    {
        length_field = data;

        if (length_field < PROTOCOL_MIN_LENGTH_FIELD)
        {
            protocol_frame_index = 0U;
            protocol_expected_frame_length = 0U;

            if (Protocol_Parser_IsHeader(data))
            {
                protocol_frame[0] = data;
                protocol_frame_index = 1U;
            }

            return false;
        }

        protocol_frame[1] = data;
        protocol_frame_index = 2U;
        protocol_expected_frame_length = (uint16_t)length_field + 3U;

        return false;
    }

    protocol_frame[protocol_frame_index] = data;
    protocol_frame_index++;

    if (protocol_frame_index >= protocol_expected_frame_length)
    {
        *frame = protocol_frame;
        *frame_length = protocol_expected_frame_length;

        protocol_frame_index = 0U;
        protocol_expected_frame_length = 0U;

        return true;
    }

    return false;
}
