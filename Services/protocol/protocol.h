#ifndef PROTOCOL_H
#define PROTOCOL_H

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
void Protocol_Process(void);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_H */
