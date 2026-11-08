

/* 
 * File          : captouch_hal.c
 * Author        : Md. Faridul Islam
 * Title         : HAL for PIC16F18346 CVD based CapTouch Library
 * Created       : Aug 10, 2026, 02:20 PM
 * Last Modified : Aug 18, 2026, 11:00 AM
 */



#include "captouch.h"
#include "captouch_hal.h"

#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 1U)
	#include "tm1648a/tm1648a.h"
#endif



//include external symbols from .s or other header



typedef struct captouch_hal_t{
    //change array element number according to registers
    volatile uint8_t           RegBackup[3];
    volatile uint8_t           IntState;
	volatile uint8_t	       Raw;
}captouch_hal_t;


captouch_hal_t CapTouch_HAL;



#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
void CapTouch_HAL_ADC_Config_Backup(void){
    //backup necessary registers before modification
    CapTouch_HAL.RegBackup[0] = ADCON0;
    CapTouch_HAL.RegBackup[1] = ADCON1;
    CapTouch_HAL.RegBackup[2] = ADACT;
    ADCON0 = 0x00;
    ADCON1 = 0xA0;
    ADACT  = 0x00;
}
#endif


#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
void CapTouch_HAL_ADC_Config_Restore(void){
    //restore register values
    ADCON0 = CapTouch_HAL.RegBackup[0];
    ADCON1 = CapTouch_HAL.RegBackup[1];
    ADACT  = CapTouch_HAL.RegBackup[2];
}
#endif


#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
void CapTouch_HAL_Interrupt_State_Backup_Disable(void){
    //store global interrupt status
    CapTouch_HAL.IntState = INTCON;
    //disable global interrupt
    INTCON &= 0x7F;
}
#endif


#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
void CapTouch_HAL_Interrupt_State_Restore(void){
    if(CapTouch_HAL.IntState & 0x80){
        //enable global interrupt if enabled
        INTCON |= 0x80;
    }
}
#endif


#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
static inline captouch_data_t CapTouch_HAL_Raw_ADC_Reg_Get(void){
    return (captouch_data_t)ADRES;
}
#endif



//modify this function if touch hardware output analog results
#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
captouch_data_t CapTouch_HAL_Analog_Sample_Channel(uint8_t channel){
    captouch_data_t tmp;
    switch(channel){
        case 0:
            CTLL_KEY0_SMPL_A();
            tmp = CapTouch_HAL_Raw_ADC_Reg_Get();
            CTLL_KEY0_SMPL_B();
            tmp -= CapTouch_HAL_Raw_ADC_Reg_Get();
            break;
        case 1:
            CTLL_KEY1_SMPL_A();
            tmp = CapTouch_HAL_Raw_ADC_Reg_Get();
            CTLL_KEY1_SMPL_B();
            tmp -= CapTouch_HAL_Raw_ADC_Reg_Get();
            break;
        case 2:
            CTLL_KEY2_SMPL_A();
            tmp = CapTouch_HAL_Raw_ADC_Reg_Get();
            CTLL_KEY2_SMPL_B();
            tmp -= CapTouch_HAL_Raw_ADC_Reg_Get();
            break;
        //add more cases if more channel is used
        /*case x:
            //single ended channels must take two samples
            //if differential result is available, CapTouch.RawSample[x] = differential result
            break;  */
        
        default:
            //nothing to do
            break;
    }
    return tmp;
}
#endif



/*
 * below section is for digital touch sensor implementation
 * modify if dedicated touch driver IC or other devices that has 
 * built in filters and baseline tracking mechanisms for adaptive behavior
 * 
 */


#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 1U)
void CapTouch_HAL_Digital_Sample_Once_Per_Loop(void){
    
    /*
     * this function should be used to read sensor data and update it to global variables
     * and can be used later (inside CapTouch_HAL_Digital_Sample_Channel() function). 
     * this function is specifically needed if all sensor data is read once by i2c, spi or
     * any other communication protocol. 
     * E.g. when i2c read a register that contains 8 bits indicating 8 touch channel result.
     * so calling CapTouch_HAL_Digital_Sample_Channel() each time that contains i2c read function may slow down
     * the system. In this case i2c read functionality can be added this function and data can be passed
     * by using a global variable.
     * 
     */
	
		// I2C2_Status_t status;

    // status = I2C2_Read_Register(
    //             0x41,
    //             0x08,
    //             (uint8_t *)&CapTouch_HAL.Raw
    //          );

    // if (status != I2C2_OK)
    // {
    //     CapTouch_HAL.Raw = 0;
    // }

    CapTouch_HAL.Raw = TM1648A_CapTouch_Read_Touch_Reg();
		
    
}
#endif


#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 1U)
//modify this function if touch hardware output digital results (0/1)
uint8_t CapTouch_HAL_Digital_Sample_Channel(uint8_t channel){
    uint8_t tmp;
    
    /*
     * this function should return digital values 1 or 0 when
     * touched or released respectively according to the channel.
     * this function will be called as many times as defined by captouch.h -> CAPTOUCH_NUMBER_OF_CHANNELS
     * so, blocking serial communication is not recommended. Rather,run read operation inside
     * CapTouch_HAL_Digital_Sample_Once_Per_Loop() and pass by global variables
     * this function should only return by checking global variables
     * 
     */
    
		tmp = (CapTouch_HAL.Raw >> channel) & 0x01U;
    
    return tmp;
}
#endif



void CapTouch_HAL_Init(void){
	
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 1U)
			// I2C2_Init();
            TM1648A_Display_Init();
		#endif
	
}
