#include <stdbool.h>
#include <stdint.h>
#include "touch_button.h"
#include "touch_button_config.h"
#include "captouch/captouch.h"
#include "logger/frontend/logger.h"
#include "door/door.h"
#include "display/display.h"
#include "timecore/timecore.h"
#include "protocol/protocol_codec.h"
#include "protocol/protocol_commands.h"
#include "protocol/protocol_control.h"

/* ============================================================
 * Private Data
 * ============================================================ */

/* Set once a 3 s hold fired, cleared when the button is released */
static uint8_t freezer_fired;
static uint8_t fridge_fired;
static uint8_t reset_fired;

/* Set-temperature windows (6 s after a tap) */
static uint32_t freezer_window_until;
static uint32_t fridge_window_until;
static uint8_t  freezer_shown_index;
static uint8_t  fridge_shown_index;

/* ============================================================
 * Private Functions
 * ============================================================ */

/* Manual p.7: buttons work only if no abnormal state is active and CaL2 (Fridge door) is ON */
static bool TouchButton_IsAllowed(void)
{
    return Door_IsFridgeOpen() &&
           (ProtocolStatus_GetSystemState() == PROTOCOL_SYSTEM_STATE_NORMAL);
}

static bool TouchButton_IsWindowOpen(uint32_t until)
{
    return ((int32_t)(until - TimeCore_GetTick()) > 0);
}

static void TouchButton_ShowSetTemperature(bool freezer, int16_t deci_c)
{
    bool right = (freezer == (TOUCH_BUTTON_FREEZER_ON_RIGHT != 0U));

    if (right)
    {
        Display_WriteRightTemperature(deci_c);
    }
    else
    {
        Display_WriteLeftTemperature(deci_c);
    }
}

static uint8_t TouchButton_IsTouched(uint8_t channel)
{
    return (CapTouch_Result_Get(channel) != 0U);
}

static uint8_t TouchButton_IsHeld(uint8_t channel)
{
    return TouchButton_IsTouched(channel) &&
           (CapTouch_Touch_Duration_Get(channel) >= TOUCH_BUTTON_LONG_PRESS_MS);
}

/* ============================================================
 * Actions
 * ============================================================ */

/*
 * Set-Freezer / Set-Fridge (manual p.7):
 *   first tap  : show the current set temperature for 6 s
 *   next taps  : step to the next array index (wraps), send it, restart 6 s
 */
static void TouchButton_OnSetCabinet(uint8_t cabinet)
{
    bool    freezer = (cabinet == PROTOCOL_QUERY_CABINET_FREEZER);
    uint8_t len     = ProtocolQuery_GetArrayLen(cabinet);
    uint8_t *shown  = freezer ? &freezer_shown_index : &fridge_shown_index;
    uint32_t *until = freezer ? &freezer_window_until : &fridge_window_until;
    bool    active  = TouchButton_IsWindowOpen(*until);
    uint8_t index;
    int16_t q8;

    if (len == 0U)
    {
        return;   /* set-temperature array not received yet */
    }

    if (active)
    {
        index = (uint8_t)((*shown + 1U) % len);

        if (freezer ? ProtocolControl_SetFreezerIndex(index)
                    : ProtocolControl_SetFridgeIndex(index))
        {
            (void)ProtocolControl_SetBuzzer(TOUCH_BUTTON_BEEP_TAP);
        }
    }
    else
    {
        index = freezer ? ProtocolStatus_GetFreezerSetIndex()
                        : ProtocolStatus_GetFridgeSetIndex();
        if (index >= len)
        {
            index = 0U;
        }
        (void)ProtocolControl_SetBuzzer(TOUCH_BUTTON_BEEP_TAP);
    }

    *shown = index;
    *until = TimeCore_GetTick() + TOUCH_BUTTON_SET_WINDOW_MS;

    if (ProtocolQuery_GetValueQ8(cabinet, index, &q8))
    {
        TouchButton_ShowSetTemperature(freezer, ProtocolCodec_Q8ToDeciC(q8));
    }

    LOG_INFO(LOG_MODULE_SYSTEM, "Set %s index %u", freezer ? "Freezer" : "Fridge", index);
}

static void TouchButton_OnSetFreezer(void)
{
    TouchButton_OnSetCabinet(PROTOCOL_QUERY_CABINET_FREEZER);
}

static void TouchButton_OnSetFridge(void)
{
    TouchButton_OnSetCabinet(PROTOCOL_QUERY_CABINET_FRIDGE);
}

/* Defrost / Diagnosis are start/stop toggles (manual p.7) */
static void TouchButton_OnDefrost(void)
{
    bool running = ProtocolStatus_IsManualDefrost();

    (void)ProtocolControl_SetManualDefrost(running ? PROTOCOL_ACTION_STOP : PROTOCOL_ACTION_START);
    (void)ProtocolControl_SetBuzzer(running ? TOUCH_BUTTON_BEEP_STOP : TOUCH_BUTTON_BEEP_START);
    LOG_INFO(LOG_MODULE_SYSTEM, "Defrost %s", running ? "stop" : "start");
}

static void TouchButton_OnDiagnosis(void)
{
    bool running = ProtocolStatus_IsSelfDiagnosisActive();

    (void)ProtocolControl_SetSelfDiagnosis(running ? PROTOCOL_ACTION_STOP : PROTOCOL_ACTION_START);
    (void)ProtocolControl_SetBuzzer(running ? TOUCH_BUTTON_BEEP_STOP : TOUCH_BUTTON_BEEP_START);
    LOG_INFO(LOG_MODULE_SYSTEM, "Diagnosis %s", running ? "stop" : "start");
}

static void TouchButton_OnReset(void)
{
    (void)ProtocolControl_SendSystemReset();
    (void)ProtocolControl_SetBuzzer(TOUCH_BUTTON_BEEP_RESET);
    LOG_INFO(LOG_MODULE_SYSTEM, "System reset");
}

/* ============================================================
 * Public Functions
 * ============================================================ */

void TouchButton_Init(void)
{
    freezer_fired = 0U;
    fridge_fired  = 0U;
    reset_fired   = 0U;

    freezer_window_until = 0U;
    fridge_window_until  = 0U;
    freezer_shown_index  = 0U;
    fridge_shown_index   = 0U;
}

bool TouchButton_IsSetWindowActive(void)
{
    return TouchButton_IsWindowOpen(freezer_window_until) ||
           TouchButton_IsWindowOpen(fridge_window_until);
}

void TouchButton_Process(void)
{
    uint8_t freezer_touched = TouchButton_IsTouched(TOUCH_BUTTON_CH_FREEZER);
    uint8_t fridge_touched  = TouchButton_IsTouched(TOUCH_BUTTON_CH_FRIDGE);
    uint8_t both_touched    = ((CapTouch_Multi_Touch_Latch_Flag_Get() != 0U));

    /* Not allowed: swallow this touch so it does not fire when it becomes allowed */
    if (!TouchButton_IsAllowed())
    {
        uint8_t any = (uint8_t)(freezer_touched || fridge_touched);

        freezer_fired = any;
        fridge_fired  = any;
        reset_fired   = any;
        return;
    }

    /* Re-arm when the buttons are released */
    if (!freezer_touched) { freezer_fired = 0U; }
    if (!fridge_touched)  { fridge_fired  = 0U; }
    if (!freezer_touched && !fridge_touched) { reset_fired = 0U; }

    /* Both buttons touched together: Reset (no hold time) */
    if (!reset_fired && freezer_touched && fridge_touched)
    {
        reset_fired = 1U;
        TouchButton_OnReset();
        return;
    }

    /* Single long press (ignored while two buttons are involved) */
    if (!both_touched)
    {
        if (!freezer_fired && TouchButton_IsHeld(TOUCH_BUTTON_CH_FREEZER))
        {
            freezer_fired = 1U;
            TouchButton_OnDefrost();
        }

        if (!fridge_fired && TouchButton_IsHeld(TOUCH_BUTTON_CH_FRIDGE))
        {
            fridge_fired = 1U;
            TouchButton_OnDiagnosis();
        }
    }

    /* Short press (CapTouch already suppresses it during multi-touch) */
    if (CapTouch_Short_Pressed_Single_Channel(TOUCH_BUTTON_CH_FREEZER))
    {
        TouchButton_OnSetFreezer();
    }

    if (CapTouch_Short_Pressed_Single_Channel(TOUCH_BUTTON_CH_FRIDGE))
    {
        TouchButton_OnSetFridge();
    }
}
