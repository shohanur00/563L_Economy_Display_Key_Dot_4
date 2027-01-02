#ifndef PROTOCOL_CODEC_H
#define PROTOCOL_CODEC_H

#include "protocol_types.h"

/* Decode a valid (CheckSum/CRC ok) Sync reply frame. Returns false if header/type/length do not match. */
bool ProtocolCodec_DecodeSync(const uint8_t *frame, uint16_t frame_length, Protocol_SyncData_t *out);

/* S16 Q8 -> tenths of a degree, rounded half away from zero (e.g. 0x0640 -> 250) */
int16_t ProtocolCodec_Q8ToDeciC(int16_t q8);

#endif
