#include <stdint.h>
#include "touch_button.h"
#include "touch_button_config.h"
#include "captouch/captouch.h"
#include "logger/frontend/logger.h"

/* ============================================================
 * Actions (fill in the product behaviour here)
 * ============================================================ */

static void TouchButton_OnSetFreezer(void)
{
    LOG_INFO(LOG_MODULE_SYSTEM, "Set-Freezer pressed");
}

static void TouchButton_OnSetFridge(void)
{
    LOG_INFO(LOG_MODULE_SYSTEM, "Set-Fridge pressed");
}

static void TouchButton_OnDefrost(void)
{
    LOG_INFO(LOG_MODULE_SYSTEM, "Defrost pressed");
}

static void TouchButton_OnDiagnosis(void)
{
    LOG_INFO(LOG_MODULE_SYSTEM, "Diagnosis pressed");
}

static void TouchButton_OnReset(void)
{
    LOG_INFO(LOG_MODULE_SYSTEM, "Reset pressed");
}

/* ============================================================
 * Private Data
 * ============================================================ */

/* Set once a 3 s hold fired, cleared when the button is released */
static uint8_t freezer_fired;
static uint8_t fridge_fired;
static uint8_t reset_fired;

/* ============================================================
 * Private Functions
 * ============================================================ */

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
 * Public Functions
 * ============================================================ */

void TouchButton_Init(void)
{
    freezer_fired = 0U;
    fridge_fired  = 0U;
    reset_fired   = 0U;
}

void TouchButton_Process(void)
{
    uint8_t freezer_touched = TouchButton_IsTouched(TOUCH_BUTTON_CH_FREEZER);
    uint8_t fridge_touched  = TouchButton_IsTouched(TOUCH_BUTTON_CH_FRIDGE);
    uint8_t both_touched    = ((CapTouch_Multi_Touch_Latch_Flag_Get() != 0U));

    /* Re-arm when the buttons are released */
    if (!freezer_touched) { freezer_fired = 0U; }
    if (!fridge_touched)  { fridge_fired  = 0U; }
    if (!freezer_touched && !fridge_touched) { reset_fired = 0U; }

    /* Both buttons held: Reset */
    if (!reset_fired &&
        TouchButton_IsHeld(TOUCH_BUTTON_CH_FREEZER) &&
        TouchButton_IsHeld(TOUCH_BUTTON_CH_FRIDGE))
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
