#include <stdbool.h>
#include <stdint.h>
#include "door.h"
#include "door_parameters.h"
#include "display/display.h"
#include "protocol/protocol_codec.h"

static bool door_fridge_open;
static bool door_display_on;

void Door_Init(void)
{
    door_fridge_open = false;
    door_display_on  = false;
}

void Door_Process(void)
{
    uint8_t status = 0U;
    Protocol_SyncData_t sync;

    /* No valid Sync yet: treat the door as closed */
    if (ProtocolStatus_GetSnapshot(&sync))
    {
        status = sync.door_status;
    }

    door_fridge_open = ((status & DOOR_FRIDGE_STATUS_MASK) != 0U);

    /* The caller writes the text while the door is open; clear it once on close */
    if (door_fridge_open)
    {
        door_display_on = true;
    }
    else if (door_display_on)
    {
        Display_Clear();
        door_display_on = false;
    }
}

bool Door_IsFridgeOpen(void)
{
    return door_fridge_open;
}
