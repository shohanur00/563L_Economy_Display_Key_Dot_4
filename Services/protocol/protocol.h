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

/*
 * Configure commands (CMD 0x02). The Mainboard echoes each one back (S->M).
 * LED: enables the Freezer / Fridge / UV cabinet LED outputs.
 * Damper: enables the damper and sets the single-damper motion parameters.
 */
bool Protocol_SendConfigureLed(
    bool freezer_led_enable,
    bool fridge_led_enable,
    bool uv_led_enable
);

bool Protocol_SendConfigureSingleDamper(bool enable);

bool Protocol_SendPacket(
    uint8_t        command,
    const uint8_t *payload,
    uint8_t        payload_length
);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_H */
