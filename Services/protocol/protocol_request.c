#include "protocol_request.h"

#include "protocol.h"
#include "protocol_commands.h"

/* Sync request contains one reserved/dummy data byte (0x00). */
bool ProtocolRequest_SendSync(void)
{
    static const uint8_t sync_data = 0x00U;

    return Protocol_SendPacket(PROTOCOL_PKT_SYNC, &sync_data, 1U);
}

bool ProtocolRequest_QueryFridge(void)
{
    static const uint8_t query_data = PROTOCOL_REQUEST_QUERY_FRIDGE;

    return Protocol_SendPacket(PROTOCOL_PKT_QUERY, &query_data, 1U);
}

bool ProtocolRequest_QueryFreezer(void)
{
    static const uint8_t query_data = PROTOCOL_REQUEST_QUERY_FREEZER;

    return Protocol_SendPacket(PROTOCOL_PKT_QUERY, &query_data, 1U);
}

bool ProtocolRequest_SendCommand(const uint8_t *data, uint8_t data_length)
{
    if ((data == 0) || (data_length == 0U))
    {
        return false;
    }

    return Protocol_SendPacket(PROTOCOL_PKT_COMMAND, data, data_length);
}
