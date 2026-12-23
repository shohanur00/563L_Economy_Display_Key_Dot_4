#include <stdbool.h>
#include <stdint.h>
#include "door.h"
#include "door_parameters.h"
#include "display/display.h"
#include "protocol/protocol_commands.h"
#include "protocol/protocol_codec.h"
#include "protocol/protocol_control.h"
#include "timecore/timecore.h"

#define DOOR_ALARM_CYCLE_MS   (((uint32_t)DOOR_ALARM_ON_S + DOOR_ALARM_OFF_S) * 1000UL)
#define DOOR_ALARM_DELAY_MS   ((uint32_t)DOOR_ALARM_START_DELAY_S * 1000UL)

/* ============================================================
 * Private Data
 * ============================================================ */

static bool    door_freezer_open;
static bool    door_fridge_open;
static bool    door_any_open;

/* What was last sent / shown (Cabinet LEDs and Display start off) */
static bool    door_freezer_led_on;
static bool    door_fridge_led_on;
static bool    door_display_on;

static bool    door_alarm_active;
static bool    door_alarm_delay_done;
static uint8_t door_delay_timer;
static uint8_t door_cycle_timer;

/* ============================================================
 * Private Functions
 * ============================================================ */

static bool Door_IsOpenLevel(bool raw)
{
    return (((raw != false) ? 1U : 0U) == DOOR_SWITCH_OPEN_LEVEL);
}

static void Door_UpdateCabinetLeds(void)
{
    /* Freezer door = DoS1 = CaL1, Fridge door = DoS2 = CaL2 */
    if ((door_freezer_open != door_freezer_led_on) &&
        ProtocolControl_SetLoad1LedCal1(door_freezer_open))
    {
        door_freezer_led_on = door_freezer_open;
    }

    if ((door_fridge_open != door_fridge_led_on) &&
        ProtocolControl_SetLoad1LedCal2(door_fridge_open))
    {
        door_fridge_led_on = door_fridge_open;
    }
}

static void Door_UpdateDisplay(void)
{
    /* The temperature text is written by the caller while a door is open */
    if (door_any_open)
    {
        door_display_on = true;
    }
    else if (door_display_on)
    {
        Display_Clear();
        door_display_on = false;
    }
}

static void Door_ProcessAlarm(void)
{
    if (!door_any_open)
    {
        if (door_alarm_active)
        {
            door_alarm_active     = false;
            door_alarm_delay_done = false;
            TimeCore_ResetTimer(door_delay_timer);
            TimeCore_ResetTimer(door_cycle_timer);
        }
        return;
    }

    door_alarm_active = true;

    if (!door_alarm_delay_done)
    {
        if (TimeCore_OneShotExpiredEvent(door_delay_timer))
        {
            door_alarm_delay_done = true;
            TimeCore_ResetTimer(door_cycle_timer);
            (void)ProtocolControl_SetBuzzer(DOOR_ALARM_BUZZER_ID);
        }
    }
    else if (TimeCore_ContinousExpiredEvent(door_cycle_timer))
    {
        (void)ProtocolControl_SetBuzzer(DOOR_ALARM_BUZZER_ID);
    }
}

/* ============================================================
 * Public Functions
 * ============================================================ */

void Door_Init(void)
{
    door_freezer_open     = false;
    door_fridge_open      = false;
    door_any_open         = false;
    door_freezer_led_on   = false;
    door_fridge_led_on    = false;
    door_display_on       = false;
    door_alarm_active     = false;
    door_alarm_delay_done = false;

    door_delay_timer = TimeCore_CreateTimer(DOOR_ALARM_DELAY_MS);
    door_cycle_timer = TimeCore_CreateTimer(DOOR_ALARM_CYCLE_MS);
}

void Door_Process(void)
{
    door_freezer_open = Door_IsOpenLevel(ProtocolStatus_IsDoS1());
    door_fridge_open  = Door_IsOpenLevel(ProtocolStatus_IsDoS2());
    door_any_open     = door_freezer_open || door_fridge_open;

    Door_UpdateCabinetLeds();
    Door_UpdateDisplay();
    Door_ProcessAlarm();
}

bool Door_IsAnyOpen(void)
{
    return door_any_open;
}
