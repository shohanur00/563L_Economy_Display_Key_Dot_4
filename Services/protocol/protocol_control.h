/**
 * @file    protocol_control.h
 * @brief   Master side of the Display <-> Control Board link.
 *
 * Sends Sync every PROTOCOL_SYNC_PERIOD_MS, Query for each cabinet until its
 * set-temperature array is received, and Command when the application asks
 * for one. One request is in flight at a time; every reply is matched by
 * packet type. A Command is retransmitted if no reply arrives.
 *
 * Usage (main loop):
 *     Protocol_Process();          // UART -> frames -> ProtocolControl_OnFrame
 *     ProtocolControl_Process();   // decides what to transmit next
 */

#ifndef PROTOCOL_CONTROL_H
#define PROTOCOL_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

#include "protocol_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define PROTOCOL_SYNC_PERIOD_MS       1000U   /* workbook: Master sends Sync every 1 s */
#define PROTOCOL_REPLY_TIMEOUT_MS     300U    /* 34 bytes @ 9600 baud take ~36 ms */
#define PROTOCOL_QUERY_RETRY_MS       1000U
#define PROTOCOL_COMMAND_MAX_TRIES    3U
/* Display-side assumption (not in the workbook): link is "alive" if a reply came within this time */
#define PROTOCOL_LINK_TIMEOUT_MS      5000U

typedef struct
{
    uint32_t tx_count;        /* frames sent (retries included) */
    uint32_t rx_count;        /* replies accepted */
    uint32_t timeout_count;   /* requests that got no reply */
    uint32_t command_dropped; /* Commands given up after all retries */
} ProtocolControl_Stats_t;

void ProtocolControl_Init(void);

/* Register with Protocol_SetFrameHandler() */
void ProtocolControl_OnFrame(const uint8_t *frame, uint16_t frame_length);

void ProtocolControl_Process(void);

/* Request a Sync frame; transmitted when the link state machine is idle. */
void ProtocolControl_RequestSync(void);

/* ---- Commands (queued; sent as soon as the link is idle) ---- */
bool ProtocolControl_SetFridgeIndex(uint8_t index);
bool ProtocolControl_SetFreezerIndex(uint8_t index);
bool ProtocolControl_SetManualDefrost(uint8_t action);   /* PROTOCOL_ACTION_START / STOP */
bool ProtocolControl_SetSelfDiagnosis(uint8_t action);   /* PROTOCOL_ACTION_START / STOP */
bool ProtocolControl_SendSystemReset(void);
bool ProtocolControl_SetBuzzer(Protocol_BuzzerID_t id);

bool ProtocolControl_IsCommandPending(void);             /* queued or in flight */
bool ProtocolControl_IsLinkAlive(void);
void ProtocolControl_GetStats(ProtocolControl_Stats_t *out);

#ifdef __cplusplus
}
#endif

#endif /* PROTOCOL_CONTROL_H */
