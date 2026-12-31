#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdbool.h>
#include <stdint.h>

#include "protocol_types.h"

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

/* Frames dropped by Protocol_Process() because of a bad Length, CheckSum or CRC16. */
uint16_t Protocol_GetRxErrorCount(void);

/*
 * Frame layout: Header | Length | CheckSum | Type | Data... | CRC_H | CRC_L
 *   Length   = total frame bytes.
 *   CheckSum = 0x100 - sum(Byte0, Byte1, Byte3 .. last data byte)
 *              (CheckSum and CRC_H/CRC_L excluded; avoids CRC/checksum cycle)
 *   CRC16    = over Byte0 .. ByteN (CheckSum byte included), CRC_H first.
 */
bool Protocol_BuildPacket(
    uint8_t         packet_type,
    const uint8_t  *data,
    uint8_t         data_length,
    uint8_t        *frame,
    uint16_t        frame_capacity,
    uint16_t       *frame_length
);

/* Same check as Protocol_Process() applies to received frames. */
bool Protocol_IsFrameValid(const uint8_t *frame, uint16_t frame_length);

/* Build and transmit one Master -> Slave frame. */
bool Protocol_SendPacket(
    uint8_t        packet_type,
    const uint8_t *data,
    uint8_t        data_length
);

/* Transmit a frame built earlier (used for retries). */
bool Protocol_SendRaw(const uint8_t *frame, uint16_t frame_length);

/* Most recently built TX frame; pointer remains valid until the next send. */
bool Protocol_GetLastTxFrame(const uint8_t **frame, uint16_t *frame_length);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_H */
