

/* 
 * File          : captouch_hal.h
 * Author        : Md. Faridul Islam
 * Title         : HAL for PIC16F18346 CVD based CapTouch Library
 * Created       : Aug 10, 2026, 02:20 PM
 * Last Modified : Aug 18, 2026, 11:00 AM
 */

#ifndef  _CAPTOUCH_HAL_H_
#define	 _CAPTOUCH_HAL_H_

//must be included to get CapTouch data type
#include "captouch.h"


/*
 * set to 1 when dedicated touch IC is used and raw sample output is digital
 * when internal or external ADC is used to sample and result is analog, set it to 0
 */

#define         CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER      (   1U)


//function names must not be changed
void            CapTouch_HAL_ADC_Config_Backup(void);
void            CapTouch_HAL_ADC_Config_Restore(void);
void            CapTouch_HAL_Interrupt_State_Backup_Disable(void);
void            CapTouch_HAL_Interrupt_State_Restore(void);
captouch_data_t CapTouch_HAL_Analog_Sample_Channel(uint8_t channel);
void 						CapTouch_HAL_Digital_Sample_Once_Per_Loop(void);
uint8_t         CapTouch_HAL_Digital_Sample_Channel(uint8_t channel);
void            CapTouch_HAL_Init(void);

#endif	





