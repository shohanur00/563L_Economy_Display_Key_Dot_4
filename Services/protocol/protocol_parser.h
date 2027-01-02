#ifndef PROTOCOL_PARSER_H
#define PROTOCOL_PARSER_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define PROTOCOL_HEADER_MASTER_TO_SLAVE    0xA5U
#define PROTOCOL_HEADER_SLAVE_TO_MASTER    0x5AU

/*
 * The Length field is the total frame size in bytes (Header .. CRC_L):
 * Sync request = 7, Sync response = 34. The smallest valid frame has no data:
 * Header, Length, CheckSum, Type, CRC_H, CRC_L = 6 bytes.
 */
#define PROTOCOL_MIN_LENGTH_FIELD          6U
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
