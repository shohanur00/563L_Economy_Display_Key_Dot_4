#ifndef TOUCH_BUTTON_H
#define TOUCH_BUTTON_H

#include <stdbool.h>

void TouchButton_Init(void);

/* Call once per main loop, before CapTouch_Scan_Sensors() */
void TouchButton_Process(void);

/* true while a set-temperature (Freezer or Fridge) is shown on the display */
bool TouchButton_IsSetWindowActive(void);

#endif /* TOUCH_BUTTON_H */
