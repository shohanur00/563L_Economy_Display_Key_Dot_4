

#ifndef  _TM1648A_H_
#define  _TM1648A_H_

#include "stm32g030xx.h"


#define  TM1648A_CAPTOUCH_CHANNELS             5U
#define  TM1648A_CAPTOUCH_SHORT_PRESS_TIME_MIN 10U
#define  TM1648A_CAPTOUCH_SHORT_PRESS_TIME_MAX 600L
#define  TM1648A_CAPTOUCH_LONG_PRESS_TIME      2500L


void     TM1648A_Struct_Init(void);

void     TM1648A_Write_Digit_Reg(uint8_t digit, uint8_t val);
void     TM1648A_Write_Brightness_Reg(uint8_t val);
void     TM1648A_Write_Digit_Val(uint8_t digit, uint8_t val);

void     TM1648A_Set_Requested_Val_To_RAM(uint8_t index, uint8_t val);
uint8_t  TM1648A_Get_Requested_Val_From_RAM(uint8_t index);

void     TM1648A_Set_Current_Val_To_RAM(uint8_t index, uint8_t val);
uint8_t  TM1648A_Get_Current_Val_From_RAM(uint8_t index);

void     TM1648A_Set_Backup_Val_To_RAM(uint8_t index, uint8_t val);
uint8_t  TM1648A_Get_Backup_Val_From_RAM(uint8_t index);


void     TM1648A_Set_Reqested_Digit_Val(uint8_t digit, uint8_t val);
uint8_t  TM1648A_Get_Requested_Digit_Val(uint8_t digit);

void     TM1648A_Set_Current_Digit_Val(uint8_t digit, uint8_t val);
uint8_t  TM1648A_Get_Current_Digit_Val(uint8_t digit);

void     TM1648A_Set_Requested_Brightness_Val(uint8_t val);
uint8_t  TM1648A_Get_Requested_Brightness_Val(void);

void     TM1648A_Set_Current_Brightness_Val(uint8_t val);
uint8_t  TM1648A_Get_Current_Brightness_Val(void);

void     TM1648A_Backup_RAM(uint8_t index);
void     TM1648A_Backup_RAM_Digit(uint8_t digit);
void     TM1648A_Backup_RAM_All(void);

void     TM1648A_Restore_RAM(uint8_t index);
void     TM1648A_Restore_RAM_Digit(uint8_t digit);
void     TM1648A_Restore_RAM_All(void);


void     TM1648A_Write_Character(uint8_t digit, uint8_t val);
void     TM1648A_Write_FC_Display(int16_t val);
void     TM1648A_Write_PC_Display(int16_t val);

void     TM1648A_Update_Display(void);

void     TM1648A_Init(void);

void     TM1648_Display_Assign_Bit_Val(uint8_t *reg, uint8_t bp, uint8_t bv);

void     TM1648A_Display_FC_Degree_C_LED_Set(uint8_t val);
void     TM1648A_Display_FC_Degree_F_LED_Set(uint8_t val);
void     TM1648A_Display_PC_Degree_C_LED_Set(uint8_t val);
void     TM1648A_Display_PC_Degree_F_LED_Set(uint8_t val);

void     TM1648A_Display_Door_Open_LED_Set(uint8_t val);
uint8_t  TM1648A_Display_Door_Open_LED_Get(void);
void     TM1648A_Display_Door_Open_LED_Toggle(void);

void     TM1648A_Display_Freezer_LED_Set(uint8_t val);
uint8_t  TM1648A_Display_Freezer_LED_Get(void);
void     TM1648A_Display_Freezer_LED_Toggle(void);


void     TM1648A_Display_Turbo_LED_Set(uint8_t val);
uint8_t  TM1648A_Display_Turbo_LED_Get(void);
void     TM1648A_Display_Turbo_LED_Toggle(void);


void     TM1648A_Display_Lock_LED_Set(uint8_t val);
uint8_t  TM1648A_Display_Lock_LED_Get(void);
void     TM1648A_Display_Lock_LED_Toggle(void);


void     TM1648A_Display_Esave_LED_Set(uint8_t val);
uint8_t  TM1648A_Display_Esave_LED_Get(void);
void     TM1648A_Display_Esave_LED_Toggle(void);


void     TM1648A_Display_Fridge_LED_Set(uint8_t val);
uint8_t  TM1648A_Display_Fridge_LED_Get(void);
void     TM1648A_Display_Fridge_LED_Toggle(void);


void     TM1648A_Display_Indicator_LED_Set(uint8_t val);
uint8_t  TM1648A_Display_Indicator_LED_Get(void);
void     TM1648A_Display_Indicator_LED_Toggle(void);


void     TM1648A_Display_All_Segments_On(void);
void     TM1648A_Display_All_Segments_Off(void);
void     TM1648A_Display_FC_Segments_Off(void);
void     TM1648A_Display_PC_Segments_Off(void);


void     TM1648A_CapTouch_Struct_Init(void);
uint8_t  TM1648A_CapTouch_Read_Touch_Reg(void);
uint8_t  TM1648A_CapTouch_Process_Touch_Val(void);
uint8_t  TM1648A_CapTouch_Get_Touch_Button_States(void);
uint8_t  TM1648A_CapTouch_Get_Single_Button_State(uint8_t button);
void     TM1648A_CapTouch_Check_Trigger(uint8_t channel);
void     TM1648A_CapTouch_Check_Touch_Duration(uint8_t channel, uint32_t refernce_time);
void     TM1648A_CapTouch_Scan_Sensors(uint32_t refernce_time);
uint8_t  TM1648A_CapTouch_Short_Pressed(uint8_t channel);
uint8_t  TM1648A_CapTouch_Long_Pressed(uint8_t channel);
uint32_t TM1648A_CapTouch_Press_Duration_Get(uint8_t channel);
uint8_t  TM1648A_CapTouch_Reference_Timer_Use_Get(void);

void     TM1648A_Display_Init(void);



#endif



