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
void Protocol_Process(void);

/* Frames dropped by Protocol_Process() because of a bad CheckSum / CRC16. */
bool Protocol_GetRxErrorCounts(uint16_t *checksum_errors, uint16_t *crc_errors);

bool Protocol_BuildPacket(
    uint8_t         command,
    const uint8_t  *payload,
    uint8_t         payload_length,
    uint8_t        *frame,
    uint16_t        frame_capacity,
    uint16_t       *frame_length
);

/* Returns the most recently built TX frame; pointer remains valid until next send. */
bool Protocol_GetLastTxFrame(const uint8_t **frame, uint16_t *frame_length);

bool Protocol_SendSetIO(const Protocol_SetIO_t *set_io);

bool Protocol_SendPacket(
    uint8_t        command,
    const uint8_t *payload,
    uint8_t        payload_length
);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_H */
