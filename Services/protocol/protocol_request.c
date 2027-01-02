#include "protocol_request.h"

#include "protocol.h"
#include "protocol_commands.h"

/*
 * Command Data defaults:
 * Fridge/Freezer index = 0xFF (no change)
 * Defrost/Diagnosis/Reset/Buzzer = 0x00 (no action / no tone)
 */
#define PROTOCOL_REQUEST_COMMAND_DATA_LENGTH    6U

typedef enum
{
    PROTOCOL_COMMAND_INDEX_FRIDGE = 0U,
    PROTOCOL_COMMAND_INDEX_FREEZER,
    PROTOCOL_COMMAND_INDEX_MANUAL_DEFROST,
    PROTOCOL_COMMAND_INDEX_SELF_DIAGNOSIS,
    PROTOCOL_COMMAND_INDEX_SYSTEM_RESET,
    PROTOCOL_COMMAND_INDEX_BUZZER_TONE
} ProtocolRequest_CommandIndex_t;

static uint8_t protocol_request_command_data[PROTOCOL_REQUEST_COMMAND_DATA_LENGTH] =
{
    0xFFU, 0xFFU, 0x00U, 0x00U, 0x00U, 0x00U
};

/* Update one Command Data field and immediately send the full payload. */
static bool ProtocolRequest_UpdateCommandField(
    ProtocolRequest_CommandIndex_t field,
    uint8_t value
)
{
    uint8_t command_data[PROTOCOL_REQUEST_COMMAND_DATA_LENGTH];
    uint8_t index;

    for (index = 0U; index < PROTOCOL_REQUEST_COMMAND_DATA_LENGTH; index++)
    {
        command_data[index] = protocol_request_command_data[index];
    }

    command_data[field] = value;

    if (!Protocol_SendPacket(
            PROTOCOL_PKT_COMMAND,
            command_data,
            PROTOCOL_REQUEST_COMMAND_DATA_LENGTH))
    {
        return false;
    }

    for (index = 0U; index < PROTOCOL_REQUEST_COMMAND_DATA_LENGTH; index++)
    {
        protocol_request_command_data[index] = command_data[index];
    }

    return true;
}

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

bool ProtocolRequest_SetIndexFridge(uint8_t index)
{
    return ProtocolRequest_UpdateCommandField(PROTOCOL_COMMAND_INDEX_FRIDGE, index);
}

bool ProtocolRequest_SetIndexFreezer(uint8_t index)
{
    return ProtocolRequest_UpdateCommandField(PROTOCOL_COMMAND_INDEX_FREEZER, index);
}

bool ProtocolRequest_SetManualDefrost(uint8_t action)
{
    if (action > 2U)
    {
        return false;
    }

    return ProtocolRequest_UpdateCommandField(PROTOCOL_COMMAND_INDEX_MANUAL_DEFROST, action);
}

bool ProtocolRequest_SetSelfDiagnosis(uint8_t action)
{
    if (action > 2U)
    {
        return false;
    }

    return ProtocolRequest_UpdateCommandField(PROTOCOL_COMMAND_INDEX_SELF_DIAGNOSIS, action);
}

bool ProtocolRequest_SetSystemReset(uint8_t action)
{
    if (action > 1U)
    {
        return false;
    }

    return ProtocolRequest_UpdateCommandField(PROTOCOL_COMMAND_INDEX_SYSTEM_RESET, action);
}

bool ProtocolRequest_SetBuzzerTone(uint8_t tone)
{
    if (tone > 4U)
    {
        return false;
    }

    return ProtocolRequest_UpdateCommandField(PROTOCOL_COMMAND_INDEX_BUZZER_TONE, tone);
}

/* Named helpers for each supported buzzer tone. */
bool ProtocolRequest_SetBuzzerToneNone(void)
{
    return ProtocolRequest_SetBuzzerTone(PROTOCOL_BUZZER_TONE_NONE);
}

bool ProtocolRequest_SetBuzzerToneOnce(void)
{
    return ProtocolRequest_SetBuzzerTone(PROTOCOL_BUZZER_TONE_ONCE);
}

bool ProtocolRequest_SetBuzzerToneTwice(void)
{
    return ProtocolRequest_SetBuzzerTone(PROTOCOL_BUZZER_TONE_TWICE);
}

bool ProtocolRequest_SetBuzzerToneThrice(void)
{
    return ProtocolRequest_SetBuzzerTone(PROTOCOL_BUZZER_TONE_THRICE);
}

bool ProtocolRequest_SetBuzzerTonePowerOn(void)
{
    return ProtocolRequest_SetBuzzerTone(PROTOCOL_BUZZER_TONE_POWER_ON);
}
