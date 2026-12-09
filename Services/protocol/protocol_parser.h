#ifndef PROTOCOL_PARSER_H
#define PROTOCOL_PARSER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PROTOCOL_HEADER_MASTER_TO_SLAVE    0xA5U
#define PROTOCOL_HEADER_SLAVE_TO_MASTER    0x5AU

#define PROTOCOL_MIN_LENGTH_FIELD          3U
#define PROTOCOL_MAX_FRAME_SIZE            258U

void Protocol_Parser_Init(void);

bool Protocol_Parser_PushByte(
    uint8_t         data,
    const uint8_t **frame,
    uint16_t       *frame_length
);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_PARSER_H */
