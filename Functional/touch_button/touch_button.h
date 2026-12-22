#ifndef TOUCH_BUTTON_H
#define TOUCH_BUTTON_H

#include <stdint.h>

/* Product-level events generated from the Freezer/Fridge touch buttons */
typedef enum
{
    TOUCH_BUTTON_EVENT_NONE = 0,
    TOUCH_BUTTON_EVENT_SET_FREEZER,     /* Freezer short press       */
    TOUCH_BUTTON_EVENT_DEFROST,         /* Freezer long press        */
    TOUCH_BUTTON_EVENT_SET_FRIDGE,      /* Fridge short press        */
    TOUCH_BUTTON_EVENT_DIAGNOSIS,       /* Fridge long press         */
    TOUCH_BUTTON_EVENT_RESET            /* Both buttons, long press  */
} TouchButton_Event_t;

void                TouchButton_Init(void);

/* Call once per main loop, before CapTouch_Scan_Sensors() */
void                TouchButton_Process(void);

/* Returns the pending event once, then TOUCH_BUTTON_EVENT_NONE */
TouchButton_Event_t TouchButton_GetEvent(void);

#endif /* TOUCH_BUTTON_H */
