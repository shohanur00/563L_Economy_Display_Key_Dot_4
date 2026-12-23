#ifndef DOOR_H
#define DOOR_H

#include <stdbool.h>

void Door_Init(void);

/* Call once per main loop */
void Door_Process(void);

/* true when the Freezer or the Fridge door is open */
bool Door_IsAnyOpen(void);

#endif /* DOOR_H */
