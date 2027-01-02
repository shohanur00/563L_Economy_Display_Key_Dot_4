#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*Protocol_FrameHandler_t)(
    const uint8_t *frame,
    uint16_t       frame_length
);

void Protocol_Init(void);
void Protocol_SetFrameHandler(Protocol_FrameHandler_t handler);

/* Drain the UART RX buffer; only frames with a valid CheckSum and CRC16 reach the handler. */
void Protocol_Process(void);

/* Frames dropped by Protocol_Process() because of a bad CheckSum / CRC16. */
bool Protocol_GetRxErrorCounts(uint16_t *checksum_errors, uint16_t *crc_errors);

/*
 * Frame: Header | Length | CheckSum | Type | Data... | CRC_H | CRC_L
 *   Length   = total frame bytes.
 *   CRC16    = over the frame without the CRC bytes, with Byte2 taken as 0.
 *   CheckSum = 0x100 - sum(all bytes except Byte2), CRC bytes included.
 * A Sync request built this way is A5 07 7E 00 00 69 6D (verified on the board).
 */
bool Protocol_BuildPacket(
    uint8_t         packet_type,
    const uint8_t  *data,
    uint8_t         data_length,
    uint8_t        *frame,
    uint16_t        frame_capacity,
    uint16_t       *frame_length
);

/* Build and transmit one Master -> Slave frame. */
bool Protocol_SendPacket(
    uint8_t        packet_type,
    const uint8_t *data,
    uint8_t        data_length
);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_H */
