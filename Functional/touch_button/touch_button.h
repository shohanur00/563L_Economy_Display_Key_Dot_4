#ifndef TOUCH_BUTTON_H
#define TOUCH_BUTTON_H

void TouchButton_Init(void);

/* Call once per main loop, before CapTouch_Scan_Sensors() */
void TouchButton_Process(void);

#endif /* TOUCH_BUTTON_H */
