#ifndef TIMECORE_HAL_HOST_H
#define TIMECORE_HAL_HOST_H
#include <stdint.h>
void TimeCore_HAL_Init(void);
void TimeCore_HAL_Deinit(void);
uint32_t TimeCore_HAL_GetTick(void);
#endif
