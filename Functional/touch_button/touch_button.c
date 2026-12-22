#include "touch_button.h"
#include "touch_button_config.h"
#include "captouch/captouch.h"

/* ============================================================
 * Private Data
 * ============================================================ */

static TouchButton_Event_t touch_button_event;
static uint8_t             touch_button_freezer_latched;
static uint8_t             touch_button_fridge_latched;
static uint8_t             touch_button_reset_latched;

/* ============================================================
 * Private Functions
 * ============================================================ */

static void TouchButton_SetEvent(TouchButton_Event_t event)
{
    /* Reset always wins; other events never overwrite a pending one */
    if ((touch_button_event == TOUCH_BUTTON_EVENT_NONE) ||
        (event == TOUCH_BUTTON_EVENT_RESET))
    {
        touch_button_event = event;
    }
}

static uint8_t TouchButton_IsHeld(uint8_t channel)
{
    return (CapTouch_Result_Get(channel) != 0U) &&
           (CapTouch_Touch_Duration_Get(channel) >= TOUCH_BUTTON_LONG_PRESS_MS);
}

static void TouchButton_ProcessReset(void)
{
    uint8_t freezer_touched = (CapTouch_Result_Get(TOUCH_BUTTON_CH_FREEZER) != 0U);
    uint8_t fridge_touched  = (CapTouch_Result_Get(TOUCH_BUTTON_CH_FRIDGE) != 0U);

    if (!freezer_touched && !fridge_touched)
    {
        touch_button_reset_latched = 0U;
    }
    else if (!touch_button_reset_latched &&
             TouchButton_IsHeld(TOUCH_BUTTON_CH_FREEZER) &&
             TouchButton_IsHeld(TOUCH_BUTTON_CH_FRIDGE))
    {
        touch_button_reset_latched = 1U;
        TouchButton_SetEvent(TOUCH_BUTTON_EVENT_RESET);
    }
}

static void TouchButton_ProcessLong(uint8_t channel,
                                    uint8_t *latched,
                                    TouchButton_Event_t event)
{
    if (CapTouch_Result_Get(channel) == 0U)
    {
        *latched = 0U;
    }
    else if (!(*latched) &&
             (CapTouch_Multi_Touch_Latch_Flag_Get() == 0U) &&
             TouchButton_IsHeld(channel))
    {
        *latched = 1U;
        TouchButton_SetEvent(event);
    }
}

static void TouchButton_ProcessShort(void)
{
    /* CapTouch suppresses short presses while a multi-touch is active */
    if (CapTouch_Short_Pressed_Single_Channel(TOUCH_BUTTON_CH_FREEZER))
    {
        TouchButton_SetEvent(TOUCH_BUTTON_EVENT_SET_FREEZER);
    }

    if (CapTouch_Short_Pressed_Single_Channel(TOUCH_BUTTON_CH_FRIDGE))
    {
        TouchButton_SetEvent(TOUCH_BUTTON_EVENT_SET_FRIDGE);
    }
}

/* ============================================================
 * Public Functions
 * ============================================================ */

void TouchButton_Init(void)
{
    touch_button_event           = TOUCH_BUTTON_EVENT_NONE;
    touch_button_freezer_latched = 0U;
    touch_button_fridge_latched  = 0U;
    touch_button_reset_latched   = 0U;
}

void TouchButton_Process(void)
{
    TouchButton_ProcessReset();
    TouchButton_ProcessLong(TOUCH_BUTTON_CH_FREEZER,
                            &touch_button_freezer_latched,
                            TOUCH_BUTTON_EVENT_DEFROST);
    TouchButton_ProcessLong(TOUCH_BUTTON_CH_FRIDGE,
                            &touch_button_fridge_latched,
                            TOUCH_BUTTON_EVENT_DIAGNOSIS);
    TouchButton_ProcessShort();
}

TouchButton_Event_t TouchButton_GetEvent(void)
{
    TouchButton_Event_t event = touch_button_event;

    touch_button_event = TOUCH_BUTTON_EVENT_NONE;
    return event;
}
