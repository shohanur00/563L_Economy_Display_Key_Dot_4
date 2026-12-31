#include "protocol_control.h"
#include "protocol.h"
#include "protocol_codec.h"
#include "protocol_parser.h"
#include "protocol_commands.h"
#include "timecore/timecore.h"

typedef enum
{
    LINK_IDLE = 0,
    LINK_WAIT_SYNC,
    LINK_WAIT_QUERY,
    LINK_WAIT_COMMAND
} LinkState_t;

static LinkState_t link_state;
static uint32_t    request_time_ms;       /* when the request in flight was sent */
static uint32_t    last_sync_time_ms;
static uint32_t    last_reply_time_ms;
static bool        reply_seen;
static bool        sync_requested_once;
static bool        sync_request_pending;

static uint8_t     query_cabinet;         /* cabinet of the Query in flight */
static uint32_t    query_retry_time_ms;
static bool        query_retry_armed;

static Protocol_CommandData_t command_next;       /* being collected */
static bool                   command_pending;
static uint8_t                command_frame[PROTOCOL_LEN_COMMAND_REQ];
static uint8_t                command_tries;

static ProtocolControl_Stats_t stats;

/* ============================================================
 * Helpers
 * ============================================================ */

static void Control_ClearNextCommand(void)
{
    command_next.set_index_fridge  = PROTOCOL_CMD_INDEX_NO_CHANGE;
    command_next.set_index_freezer = PROTOCOL_CMD_INDEX_NO_CHANGE;
    command_next.manual_defrost    = PROTOCOL_ACTION_NONE;
    command_next.self_diagnosis    = PROTOCOL_ACTION_NONE;
    command_next.system_reset      = PROTOCOL_RESET_NONE;
    command_next.buzzer_id         = (uint8_t)PROTOCOL_BUZZER_ID_NONE;
}

static bool Control_HasNextCommand(void)
{
    return (command_next.set_index_fridge  != PROTOCOL_CMD_INDEX_NO_CHANGE) ||
           (command_next.set_index_freezer != PROTOCOL_CMD_INDEX_NO_CHANGE) ||
           (command_next.manual_defrost    != PROTOCOL_ACTION_NONE) ||
           (command_next.self_diagnosis    != PROTOCOL_ACTION_NONE) ||
           (command_next.system_reset      != PROTOCOL_RESET_NONE) ||
           (command_next.buzzer_id         != (uint8_t)PROTOCOL_BUZZER_ID_NONE);
}

static bool Control_IsElapsed(uint32_t since, uint32_t duration)
{
    return ((uint32_t)(TimeCore_GetTick() - since) >= duration);
}

static bool Control_NextQueryCabinet(uint8_t *cabinet)
{
    if (!ProtocolQuery_IsReady(PROTOCOL_QUERY_CABINET_FREEZER))
    {
        *cabinet = PROTOCOL_QUERY_CABINET_FREEZER;
        return true;
    }

    if (!ProtocolQuery_IsReady(PROTOCOL_QUERY_CABINET_FRIDGE))
    {
        *cabinet = PROTOCOL_QUERY_CABINET_FRIDGE;
        return true;
    }

    return false;
}

static void Control_StartWait(LinkState_t state)
{
    link_state      = state;
    request_time_ms = TimeCore_GetTick();
    stats.tx_count++;
}

static bool Control_SendCommand(void)
{
    uint16_t frame_length;
    uint8_t  data[PROTOCOL_LEN_COMMAND_REQ - 6U];

    if (command_tries == 0U)
    {
        /* Freeze the collected fields into a frame; later setters go to the next one */
        data[0] = command_next.set_index_fridge;
        data[1] = command_next.set_index_freezer;
        data[2] = command_next.manual_defrost;
        data[3] = command_next.self_diagnosis;
        data[4] = command_next.system_reset;
        data[5] = command_next.buzzer_id;

        if (!Protocol_BuildPacket(PROTOCOL_PKT_COMMAND, data, (uint8_t)sizeof(data),
                                  command_frame, sizeof(command_frame), &frame_length))
        {
            return false;
        }

    }

    if (!Protocol_SendRaw(command_frame, PROTOCOL_LEN_COMMAND_REQ))
    {
        return false;
    }

    if (command_tries == 0U)
    {
        Control_ClearNextCommand();
    }
    command_tries++;
    Control_StartWait(LINK_WAIT_COMMAND);
    return true;
}

static bool Control_SendSync(void)
{
    uint8_t dummy = 0x00U;

    if (!Protocol_SendPacket(PROTOCOL_PKT_SYNC, &dummy, 1U))
    {
        return false;
    }

    last_sync_time_ms   = TimeCore_GetTick();
    sync_requested_once = true;
    Control_StartWait(LINK_WAIT_SYNC);
    return true;
}

static bool Control_SendQuery(uint8_t cabinet)
{
    if (!Protocol_SendPacket(PROTOCOL_PKT_QUERY, &cabinet, 1U))
    {
        return false;
    }

    query_cabinet = cabinet;
    Control_StartWait(LINK_WAIT_QUERY);
    return true;
}

static void Control_OnTimeout(void)
{
    stats.timeout_count++;

    if (link_state == LINK_WAIT_COMMAND)
    {
        if (command_tries >= PROTOCOL_COMMAND_MAX_TRIES)
        {
            stats.command_dropped++;
            command_tries = 0U;
            /* give up: a still-pending newer command (if any) is sent next */
            command_pending = Control_HasNextCommand();
        }
        /* else: command_pending stays true and the same frame is retransmitted */
    }
    else if (link_state == LINK_WAIT_QUERY)
    {
        query_retry_time_ms = TimeCore_GetTick();
        query_retry_armed   = true;
    }

    link_state = LINK_IDLE;
}

/* ============================================================
 * Public: init / frames / process
 * ============================================================ */

void ProtocolControl_Init(void)
{
    ProtocolCodec_Init();
    Control_ClearNextCommand();

    link_state          = LINK_IDLE;
    request_time_ms     = 0U;
    last_sync_time_ms   = 0U;
    last_reply_time_ms  = 0U;
    reply_seen          = false;
    sync_requested_once = false;
    sync_request_pending = false;
    query_cabinet       = PROTOCOL_QUERY_CABINET_FRIDGE;
    query_retry_time_ms = 0U;
    query_retry_armed   = false;
    command_pending     = false;
    command_tries       = 0U;
    stats               = (ProtocolControl_Stats_t){0};
}

void ProtocolControl_OnFrame(const uint8_t *frame, uint16_t frame_length)
{
    Protocol_SyncData_t  sync;
    Protocol_QueryData_t query;
    bool                 accepted = false;

    if ((frame == 0) || (frame_length < 6U) ||
        (frame[0] != PROTOCOL_HEADER_SLAVE_TO_MASTER))
    {
        return;
    }

    switch (link_state)
    {
        case LINK_WAIT_SYNC:
            if ((frame[3] == PROTOCOL_PKT_SYNC) &&
                ProtocolCodec_DecodeSync(frame, frame_length, &sync))
            {
                ProtocolCodec_StoreSync(&sync);
                accepted = true;
            }
            break;

        case LINK_WAIT_COMMAND:
            if ((frame[3] == PROTOCOL_PKT_COMMAND) &&
                ProtocolCodec_DecodeSync(frame, frame_length, &sync))
            {
                ProtocolCodec_StoreSync(&sync);   /* reply carries the new state */
                command_tries = 0U;
                command_pending = Control_HasNextCommand();
                accepted = true;
            }
            break;

        case LINK_WAIT_QUERY:
            if ((frame[3] == PROTOCOL_PKT_QUERY) &&
                ProtocolCodec_DecodeQuery(frame, frame_length, &query) &&
                (query.array_len == ((query_cabinet == PROTOCOL_QUERY_CABINET_FRIDGE) ? 8U : 10U)))
            {
                ProtocolCodec_StoreQuery(query_cabinet, &query);
                accepted = true;
            }
            break;

        default:
            break;   /* nothing in flight: stray frame */
    }

    if (accepted)
    {
        stats.rx_count++;
        reply_seen         = true;
        last_reply_time_ms = TimeCore_GetTick();
        link_state         = LINK_IDLE;
    }
}

void ProtocolControl_Process(void)
{
    uint8_t cabinet;

    if (link_state != LINK_IDLE)
    {
        if (Control_IsElapsed(request_time_ms, PROTOCOL_REPLY_TIMEOUT_MS))
        {
            Control_OnTimeout();
        }
        return;
    }

    /* 1. Master must initiate the link with a Sync request. */
    if (!sync_requested_once)
    {
        (void)Control_SendSync();
        return;
    }

    /* 2. Command: user actions go first after the initial Sync handshake. */
    if (command_pending)
    {
        if (Control_SendCommand())
        {
            return;
        }
        return; /* Keep the queued command; retry after the transient TX/build failure. */
    }

    /* 3. Firmware timer requests Sync once per second. */
    if (sync_request_pending)
    {
        if (Control_SendSync())
        {
            sync_request_pending = false;
        }
        return;
    }

    /* 4. Query the set-temperature arrays until both are known */
    if (Control_NextQueryCabinet(&cabinet) &&
        (!query_retry_armed ||
         Control_IsElapsed(query_retry_time_ms, PROTOCOL_QUERY_RETRY_MS)))
    {
        query_retry_armed = false;
        (void)Control_SendQuery(cabinet);
    }
}

/* ============================================================
 * Public: commands
 * ============================================================ */

void ProtocolControl_RequestSync(void)
{
    sync_request_pending = true;
}


bool ProtocolControl_SetFridgeIndex(uint8_t index)
{
    if (index >= 8U) { return false; }
    command_next.set_index_fridge = index;
    command_pending = true;
    return true;
}

bool ProtocolControl_SetFreezerIndex(uint8_t index)
{
    if (index >= PROTOCOL_QUERY_ARRAY_MAX) { return false; }
    command_next.set_index_freezer = index;
    command_pending = true;
    return true;
}

bool ProtocolControl_SetManualDefrost(uint8_t action)
{
    if ((action != PROTOCOL_ACTION_START) && (action != PROTOCOL_ACTION_STOP)) { return false; }
    command_next.manual_defrost = action;
    command_pending = true;
    return true;
}

bool ProtocolControl_SetSelfDiagnosis(uint8_t action)
{
    if ((action != PROTOCOL_ACTION_START) && (action != PROTOCOL_ACTION_STOP)) { return false; }
    command_next.self_diagnosis = action;
    command_pending = true;
    return true;
}

bool ProtocolControl_SendSystemReset(void)
{
    command_next.system_reset = PROTOCOL_RESET_TRIGGER;
    command_pending = true;
    return true;
}

bool ProtocolControl_SetBuzzer(Protocol_BuzzerID_t id)
{
    if (id > PROTOCOL_BUZZER_ID_POWER_ON) { return false; }
    command_next.buzzer_id = (uint8_t)id;
    command_pending = true;
    return true;
}

bool ProtocolControl_IsCommandPending(void)
{
    return command_pending || (link_state == LINK_WAIT_COMMAND);
}

bool ProtocolControl_IsLinkAlive(void)
{
    return reply_seen && !Control_IsElapsed(last_reply_time_ms, PROTOCOL_LINK_TIMEOUT_MS);
}

void ProtocolControl_GetStats(ProtocolControl_Stats_t *out)
{
    if (out != 0)
    {
        *out = stats;
    }
}
