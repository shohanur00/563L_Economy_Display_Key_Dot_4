#ifndef DOOR_H
#define DOOR_H

#include <stdbool.h>

void Door_Init(void);

/* Call once per main loop, after ProtocolControl_Process() */
void Door_Process(void);

/*
 * true while the Fridge door is open (Cabinet LED CaL2 is ON). The Display
 * and the touch buttons only work while this is true (manual p.6 / p.7).
 */
bool Door_IsFridgeOpen(void);

#endif /* DOOR_H */
