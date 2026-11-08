
#include "tm1648a.h"
#include "softserial/soft_serial.h"
#include "stm32g030xx.h"


#define  TM1648A_DISP_MODE_REG       0xBD
#define  TM1648A_DISP_MODE_4D13S     0x00
#define  TM1648A_DISP_MODE_5D12S     0x01
#define  TM1648A_DISP_MODE_6D11S     0x02
#define  TM1648A_DISP_MODE_7D10S     0x03

#define  TM1648A_WRITE_DATA_REG      0xBE
#define  TM1648A_WRITE_DATA_WRITE    0x40
#define  TM1648A_WRITE_DATA_READ     0x42
#define  TM1648A_WRITE_DATA_INC_ADDR 0x40
#define  TM1648A_WRITE_DATA_FXD_ADDR 0x44
#define  TM1648A_WRITE_DATA_NRML     0x40
#define  TM1648A_WRITE_DATA_TST_MODE 0x48

#define  TM1648A_DISP_ADDR_REG       0xC0
#define  TM1648A_DISP_ADDR_MSK       0x0F

#define  TM1648A_DISP_BRIGHTNESS_REG 0xBF
#define  TM1648A_DISP_BRIGHTNESS_MSK 0x07
#define  TM1648A_DISP_BRIGHTNESS_OFF 0x80
#define  TM1648A_DISP_BRIGHTNESS_ON  0x88

//KeyVal = KEYx (bit pos started from 1)
#define  TM1648A_CAPTOUCH_REG        0xF0
#define  TM1648A_CAPTOUCH_KEY1_BIT   0x05
#define  TM1648A_CAPTOUCH_KEY2_BIT   0x01
#define  TM1648A_CAPTOUCH_KEY3_BIT   0x02
#define  TM1648A_CAPTOUCH_KEY4_BIT   0x03
#define  TM1648A_CAPTOUCH_KEY5_BIT   0x04

#define  TM1648A_CHAR_VALUE_COUNT    23U



enum{
	TM1648A_ERROR_REG_WRITE_VALUE_OUTSIDE_BOUNDARY        = 0x01,
	TM1648A_ERROR_RAM_WRITE_VALUE_OUTSIDE_BOUNDARY        = 0x02,
	TM1648A_ERROR_RAM_READ_VALUE_OUTSIDE_BOUNDARY         = 0x03,
	TM1648A_ERROR_DIGIT_WRITE_VALUE_OUTSIDE_BOUNDARY      = 0x04,
	TM1648A_ERROR_DIGIT_READ_VALUE_OUTSIDE_BOUNDARY       = 0x05,
	TM1648A_ERROR_BRIGHTNESS_WRITE_VALUE_OUTSIDE_BOUNDARY = 0x06,
	TM1648A_ERROR_BRIGHTNESS_READ_VALUE_OUTSIDE_BOUNDARY  = 0x07,
	TM1648A_ERROR_CAPTOUCH_CHANNEL_OUTSIDE_BOUNDARY       = 0x08
};
	

typedef struct tm1648a_t{
	uint8_t RAMValRequested[8];
	uint8_t RAMValCurrent[8];
	uint8_t RAMValBackup[8];
	uint8_t CharVal[30];
	uint8_t Error;
}tm1648a_t;

static tm1648a_t TM1648A;


static uint8_t tm1648a_seg_val[23] = {
	
	
  //Binary integer generates warnings
  0b00111111, //0           Index 0
  0b00000110, //1           Index 1
  0b01011011, //2           Index 2
  0b01001111, //3           Index 3
  0b01100110, //4           Index 4
  0b01101101, //5           Index 5
  0b01111101, //6           Index 6
  0b00000111, //7           Index 7
  0b01111111, //8           Index 8
  0b01101111, //9           Index 9
  0b00000000, //Null        Index 10
  0b01000000, //'-'         Index 11
  0b01110111, //'A'         Index 12
  0b01111100, //'b'         Index 13
  0b00111001, //'C'         Index 14
  0b01011110, //'d'         Index 15
  0b01111001, //'E'         Index 16
  0b01110001, //'F'         Index 17
  0b00111000, //'L'         Index 18
  0b00111110, //'U'         Index 19
  0b01110110, //'H'         Index 20
  0b00000000, //Customized1 Index 21
  0b00000000  //Customized2 Index 22
	
	
	
//   0x3F,       //0           Index 0
//   0x06,       //1           Index 1
//   0x5B,       //2           Index 2
//   0x4F,       //3           Index 3
//   0x66,       //4           Index 4
//   0x6D,       //5           Index 5
//   0x7D,       //6           Index 6
//   0x07,       //7           Index 7
//   0x7F,       //8           Index 8
//   0x6F,       //9           Index 9
//   0x00,       //Null        Index 10
//   0x40,       //'-'         Index 11
//   0x77,       //'A'         Index 12
//   0x7C,       //'b'         Index 13
//   0x39,       //'C'         Index 14
//   0x5E,       //'d'         Index 15
//   0x79,       //'E'         Index 16
//   0x71,       //'F'         Index 17
//   0x38,       //'L'         Index 18
//   0x3E,       //'U'         Index 19
//   0x76,       //'H'         Index 20
//   0x00,       //Customized1 Index 21
//   0x00        //Customized2 Index 22
	
	
};







void TM1648A_Struct_Init(void){
	
	
  for(uint8_t i=0; i<8; i++){
		TM1648A.RAMValRequested[i] = 0x00;
		TM1648A.RAMValCurrent[i] = 0x00;
		TM1648A.RAMValBackup[i] = 0x00;
	}
	
  
  for(uint8_t i=0; i<TM1648A_CHAR_VALUE_COUNT; i++){
		TM1648A.CharVal[i] = tm1648a_seg_val[i];
	}
}






/////////////////////////////////////////Base Reg Write Functions Start//////////////////////////////////////////////////////


void TM1648A_Write_Digit_Reg(uint8_t digit, uint8_t val){
	if( digit <= 0x0F ){
    SoftSerial_Write_Byte(TM1648A_DISP_ADDR_REG+(digit*2), val);
  }
	else{
		TM1648A.Error = TM1648A_ERROR_REG_WRITE_VALUE_OUTSIDE_BOUNDARY;
	}
}

void TM1648A_Write_Brightness_Reg(uint8_t val){
	if( val <= 7 ){
	  SoftSerial_Write_Byte(TM1648A_DISP_BRIGHTNESS_REG, (val & TM1648A_DISP_BRIGHTNESS_MSK)|TM1648A_DISP_BRIGHTNESS_ON);
  }
  else{
		TM1648A.Error = TM1648A_ERROR_REG_WRITE_VALUE_OUTSIDE_BOUNDARY;
	}
}

void TM1648A_Write_Digit_Val(uint8_t digit, uint8_t val){
	//Reg Started from 0, Schematic & Pinout Started from 1
	TM1648A_Write_Digit_Reg(digit - 1, val);
}

/////////////////////////////////////////Base Reg Write Functions End//////////////////////////////////////////////////////



static void TM1648A_Delay_Ms(uint32_t delay_ms)
{
    while (delay_ms--)
    {
        for (volatile uint32_t i = 0U; i < 4000U; i++)
        {
            __NOP();
        }
    }
}




/////////////////////////////////////////RAM Request Val Functions Start/////////////////////////////////////////////////
//Requested RAM related functions, Cannot Directly write I2C

void TM1648A_Set_Requested_Val_To_RAM(uint8_t index, uint8_t val){
	if( index <= 7 ){
		TM1648A.RAMValRequested[index] = val;
	}
	else{
		TM1648A.Error = TM1648A_ERROR_RAM_WRITE_VALUE_OUTSIDE_BOUNDARY;
	}
}

uint8_t TM1648A_Get_Requested_Val_From_RAM(uint8_t index){
	if( index <= 7 ){
		return TM1648A.RAMValRequested[index];
	}
	else{
		TM1648A.Error = TM1648A_ERROR_RAM_READ_VALUE_OUTSIDE_BOUNDARY;
		return 0;
	}
}

/////////////////////////////////////////RAM Request Val Functions End/////////////////////////////////////////////////








/////////////////////////////////////////RAM Current Val Functions Start///////////////////////////////////////////////
//Current RAM related functions, Cannot Directly write I2C

void TM1648A_Set_Current_Val_To_RAM(uint8_t index, uint8_t val){
	if( index <= 7 ){
		TM1648A.RAMValCurrent[index] = val;
	}
	else{
		TM1648A.Error = TM1648A_ERROR_RAM_WRITE_VALUE_OUTSIDE_BOUNDARY;
	}
}

uint8_t TM1648A_Get_Current_Val_From_RAM(uint8_t index){
	if( index <= 7 ){
		return TM1648A.RAMValCurrent[index];
	}
	else{
		TM1648A.Error = TM1648A_ERROR_RAM_READ_VALUE_OUTSIDE_BOUNDARY;
		return 0;
	}
}

/////////////////////////////////////////RAM Current Val Functions End///////////////////////////////////////////////




//Backup RAM related functions, Cannot Directly write I2C

void TM1648A_Set_Backup_Val_To_RAM(uint8_t index, uint8_t val){
	if( index <= 7 ){
		TM1648A.RAMValBackup[index] = val;
	}
	else{
		TM1648A.Error = TM1648A_ERROR_RAM_WRITE_VALUE_OUTSIDE_BOUNDARY;
	}
}

uint8_t TM1648A_Get_Backup_Val_From_RAM(uint8_t index){
	if( index <= 7 ){
		return TM1648A.RAMValBackup[index];
	}
	else{
		TM1648A.Error = TM1648A_ERROR_RAM_READ_VALUE_OUTSIDE_BOUNDARY;
		return 0;
	}
}






//Write to requested RAM region
void TM1648A_Set_Reqested_Digit_Val(uint8_t digit, uint8_t val){
	if((digit >= 1) && (digit <= 7)){
	  TM1648A_Set_Requested_Val_To_RAM(digit-1, val);
	}
	else{
		TM1648A.Error = TM1648A_ERROR_DIGIT_WRITE_VALUE_OUTSIDE_BOUNDARY;
	}
}

//Read From Requested RAM region
uint8_t TM1648A_Get_Requested_Digit_Val(uint8_t digit){
	if((digit >= 1) && (digit <= 7)){
	  return TM1648A_Get_Requested_Val_From_RAM(digit-1);
	}
	else{
		TM1648A.Error = TM1648A_ERROR_DIGIT_READ_VALUE_OUTSIDE_BOUNDARY;
		return 0;
	}
}

//Read From Current Running RAM region

void TM1648A_Set_Current_Digit_Val(uint8_t digit, uint8_t val){
	if((digit >= 1) && (digit <= 7)){
	  TM1648A_Set_Current_Val_To_RAM(digit-1, val);
	}
	else{
		TM1648A.Error = TM1648A_ERROR_DIGIT_WRITE_VALUE_OUTSIDE_BOUNDARY;
	}
}

uint8_t TM1648A_Get_Current_Digit_Val(uint8_t digit){
	if((digit >= 1) && (digit <= 7)){
	  return TM1648A_Get_Current_Val_From_RAM(digit-1);
	}
	else{
		TM1648A.Error = TM1648A_ERROR_DIGIT_READ_VALUE_OUTSIDE_BOUNDARY;
		return 0;
	}
}




//Write to requested Brightness RAM region
void TM1648A_Set_Requested_Brightness_Val(uint8_t val){
	if( val <= 7 ){
	  TM1648A_Set_Requested_Val_To_RAM(7, val);
	}
	else{
		TM1648A.Error = TM1648A_ERROR_BRIGHTNESS_WRITE_VALUE_OUTSIDE_BOUNDARY;
	}
}

//Read From requested Brightness RAM region
uint8_t TM1648A_Get_Requested_Brightness_Val(void){
	uint8_t val = TM1648A_Get_Requested_Val_From_RAM(7);
	if( val <= 7 ){
		return val;
	}
	else{
		TM1648A.Error = TM1648A_ERROR_BRIGHTNESS_READ_VALUE_OUTSIDE_BOUNDARY;
		return 0;
	}
}

//Write to Current Brightness RAM region
void TM1648A_Set_Current_Brightness_Val(uint8_t val){
	if( val <= 7 ){
	  TM1648A_Set_Current_Val_To_RAM(7, val);
	}
	else{
		TM1648A.Error = TM1648A_ERROR_BRIGHTNESS_WRITE_VALUE_OUTSIDE_BOUNDARY;
	}
}

//Read From Current Running RAM region
uint8_t TM1648A_Get_Current_Brightness_Val(void){
	uint8_t val = TM1648A_Get_Current_Val_From_RAM(7);
	if( val <= 7 ){
		return val;
	}
	else{
		TM1648A.Error = TM1648A_ERROR_BRIGHTNESS_READ_VALUE_OUTSIDE_BOUNDARY;
		return 0;
	}
}





//Backup RAM value
//--------------------------------------->>>>>>>>>>>>>>>>>>>>>>>  Add functions instead of direct buf access
void TM1648A_Backup_RAM(uint8_t index){
	if( index <= 7 ){
		TM1648A_Set_Backup_Val_To_RAM(index, TM1648A_Get_Current_Val_From_RAM(index));
  }
  else{
	  TM1648A.Error = TM1648A_ERROR_RAM_WRITE_VALUE_OUTSIDE_BOUNDARY;
	}
}

void TM1648A_Backup_RAM_Digit(uint8_t digit){
	TM1648A_Backup_RAM(digit-1);
}

void TM1648A_Backup_RAM_All(void){
	for(uint8_t i=0; i<8; i++){
		TM1648A_Backup_RAM(i);
	}
}



//Restore RAM value
void TM1648A_Restore_RAM(uint8_t index){
	if( index <= 7 ){
		TM1648A_Set_Requested_Val_To_RAM(index, TM1648A_Get_Backup_Val_From_RAM(index));
  }
  else{
	  TM1648A.Error = TM1648A_ERROR_RAM_WRITE_VALUE_OUTSIDE_BOUNDARY;
	}
}

void TM1648A_Restore_RAM_Digit(uint8_t digit){
	TM1648A_Restore_RAM(digit-1);
}

void TM1648A_Restore_RAM_All(void){
	for(uint8_t i=0; i<8; i++){
		TM1648A_Restore_RAM(i);
	}
}






//-------------------------------------------------------------------------//


void TM1648A_Write_Character(uint8_t digit, uint8_t val){
	TM1648A_Set_Reqested_Digit_Val(digit, TM1648A.CharVal[val]);
}


void TM1648A_Write_FC_Display(int16_t val){
	uint8_t temp, dig1, dig2;
	if((val>=-99) && (val<=99)){
    if(val<0){
		  val   = -val;
			//Negative sign LD11, Dig5-Seg1(B)
		  temp  = TM1648A_Get_Current_Digit_Val(5);
		  temp |= (1<<1);
	  }
	  else{
		  temp  = TM1648A_Get_Current_Digit_Val(5);
		  temp &=~(1<<1);
	  }
		//DegC symbol, LD21, Dig5-Seg3(D)
		temp |= (1<<3);
		TM1648A_Set_Reqested_Digit_Val(5, temp);
	  dig1 =  (uint8_t) ((val/10)%10);
	  dig2 =  (uint8_t) (val%10);
		TM1648A_Write_Character(1,dig1);
		TM1648A_Write_Character(2,dig2);
  }
	else{
		TM1648A.Error = 5;
	}
}


void TM1648A_Write_PC_Display(int16_t val){
	uint8_t dig1, dig2;
	if((val>=0) && (val <= 99)){
	  dig1 =  (uint8_t) ((val/10)%10);
	  dig2 =  (uint8_t) (val%10);
		TM1648A_Write_Character(3,dig1);
		TM1648A_Write_Character(4,dig2);
	}
}





void TM1648A_Update_Display(void){
	//Dig1-Dig7 mentioned in schematic & pinout
	for(uint8_t i = 1; i <= 7; i++){
		if( TM1648A_Get_Requested_Digit_Val(i) != TM1648A_Get_Current_Digit_Val(i) ){
			//Write Data To I2C
			TM1648A_Write_Digit_Val(i, TM1648A_Get_Requested_Digit_Val(i));
			//Update RAM Buffer
			TM1648A_Set_Current_Digit_Val(i, TM1648A_Get_Requested_Digit_Val(i));
		}
	}
	
	if(TM1648A_Get_Requested_Brightness_Val() != TM1648A_Get_Current_Brightness_Val()){
		TM1648A_Write_Brightness_Reg(TM1648A_Get_Requested_Brightness_Val());
		TM1648A_Set_Current_Brightness_Val(TM1648A_Get_Requested_Brightness_Val());
	}
}



void TM1648A_Init(void){
	TM1648A_Struct_Init();
	SoftSerial_Init();
	SoftSerial_Write_Byte(TM1648A_DISP_MODE_REG, TM1648A_DISP_MODE_7D10S);
	TM1648A_Delay_Ms(2);
	for(uint8_t i = 1; i < 8; i++){
		TM1648A_Write_Digit_Val(i , 0);
	}
	TM1648A_Delay_Ms(2);
	SoftSerial_Write_Byte(TM1648A_DISP_BRIGHTNESS_REG, TM1648A_DISP_BRIGHTNESS_ON | (TM1648A_DISP_BRIGHTNESS_MSK & 0x07));
}











void TM1648_Display_Assign_Bit_Val(uint8_t *reg, uint8_t bp, uint8_t bv){
	if(bv == 1){
		*reg |= (1<<bp);
	}
	else if(bv == 0){
		*reg &=~(1<<bp);
	}
}







void TM1648A_Display_FC_Degree_C_LED_Set(uint8_t val){
	//LD21, Dig5-SegD, bit pos 3
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(5);
	TM1648_Display_Assign_Bit_Val(&temp, 3, val);
  TM1648A_Set_Reqested_Digit_Val(5, temp);
}

void TM1648A_Display_FC_Degree_F_LED_Set(uint8_t val){
	//LD26, Dig5-SegE, bit pos 4
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(5);
	TM1648_Display_Assign_Bit_Val(&temp, 4, val);
  TM1648A_Set_Reqested_Digit_Val(5, temp);
}

void TM1648A_Display_PC_Degree_C_LED_Set(uint8_t val){
	//LD47, Dig6-SegF, bit pos 5
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(6);
	TM1648_Display_Assign_Bit_Val(&temp, 5, val);
  TM1648A_Set_Reqested_Digit_Val(6, temp);
}

void TM1648A_Display_PC_Degree_F_LED_Set(uint8_t val){
	//LD49, Dig6-SegG, bit pos 6
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(6);
	TM1648_Display_Assign_Bit_Val(&temp, 6, val);
  TM1648A_Set_Reqested_Digit_Val(6, temp);
}






void TM1648A_Display_Door_Open_LED_Set(uint8_t val){
	//LD36, Dig5-SegG, bit pos 6
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(5);
	TM1648_Display_Assign_Bit_Val(&temp, 6, val);
  TM1648A_Set_Reqested_Digit_Val(5, temp);
}

uint8_t TM1648A_Display_Door_Open_LED_Get(void){
	//LD36, Dig5-SegG, bit pos 6
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(5);
	if(temp & (1<<6)){
		return 1;
	}
	else{
		return 0;
	}
}

void TM1648A_Display_Door_Open_LED_Toggle(void){
	//LD36, Dig5-SegG, bit pos 6
	if(TM1648A_Display_Door_Open_LED_Get()){
		TM1648A_Display_Door_Open_LED_Set(0);
	}
	else{
		TM1648A_Display_Door_Open_LED_Set(1);
	}
}







void TM1648A_Display_Freezer_LED_Set(uint8_t val){
	//LD16, Dig5-SegC, bit pos 2
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(5);
	TM1648_Display_Assign_Bit_Val(&temp, 2, val);
  TM1648A_Set_Reqested_Digit_Val(5, temp);
}

uint8_t TM1648A_Display_Freezer_LED_Get(void){
	//LD16, Dig5-SegC, bit pos 2
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(5);
	if(temp & (1<<2)){
		return 1;
	}
	else{
		return 0;
	}
}

void TM1648A_Display_Freezer_LED_Toggle(void){
	//LD16, Dig5-SegC, bit pos 2
	if(TM1648A_Display_Freezer_LED_Get()){
		TM1648A_Display_Freezer_LED_Set(0);
	}
	else{
		TM1648A_Display_Freezer_LED_Set(1);
	}
}







void TM1648A_Display_Turbo_LED_Set(uint8_t val){
	//LD31, Dig5-SegF, bit pos 5
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(5);
	TM1648_Display_Assign_Bit_Val(&temp, 5, val);
  TM1648A_Set_Reqested_Digit_Val(5, temp);
}

uint8_t TM1648A_Display_Turbo_LED_Get(void){
	//LD31, Dig5-SegF, bit pos 5
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(5);
	if(temp & (1<<5)){
		return 1;
	}
	else{
		return 0;
	}
}

void TM1648A_Display_Turbo_LED_Toggle(void){
	//LD31, Dig5-SegF, bit pos 5
	if(TM1648A_Display_Turbo_LED_Get()){
		TM1648A_Display_Turbo_LED_Set(0);
	}
	else{
		TM1648A_Display_Turbo_LED_Set(1);
	}
}







void TM1648A_Display_Lock_LED_Set(uint8_t val){
	//LD39, Dig6-SegB, bit pos 1
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(6);
	TM1648_Display_Assign_Bit_Val(&temp, 1, val);
  TM1648A_Set_Reqested_Digit_Val(6, temp);
}

uint8_t TM1648A_Display_Lock_LED_Get(void){
	//LD39, Dig6-SegB, bit pos 1
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(6);
	if(temp & (1<<1)){
		return 1;
	}
	else{
		return 0;
	}
}

void TM1648A_Display_Lock_LED_Toggle(void){
	//LD39, Dig6-SegB, bit pos 1
	if(TM1648A_Display_Lock_LED_Get()){
		TM1648A_Display_Lock_LED_Set(0);
	}
	else{
		TM1648A_Display_Lock_LED_Set(1);
	}
}







void TM1648A_Display_Esave_LED_Set(uint8_t val){
	//LD43, Dig6-SegD, bit pos 3
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(6);
	TM1648_Display_Assign_Bit_Val(&temp, 3, val);
  TM1648A_Set_Reqested_Digit_Val(6, temp);
}

uint8_t TM1648A_Display_Esave_LED_Get(void){
	//LD43, Dig6-SegD, bit pos 3
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(6);
	if(temp & (1<<3)){
		return 1;
	}
	else{
		return 0;
	}
}

void TM1648A_Display_Esave_LED_Toggle(void){
	//LD43, Dig6-SegD, bit pos 3
	if(TM1648A_Display_Esave_LED_Get()){
		TM1648A_Display_Esave_LED_Set(0);
	}
	else{
		TM1648A_Display_Esave_LED_Set(1);
	}
}







void TM1648A_Display_Fridge_LED_Set(uint8_t val){
	//LD38, Dig7-SegA, bit pos 0
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(7);
	TM1648_Display_Assign_Bit_Val(&temp, 0, val);
  TM1648A_Set_Reqested_Digit_Val(7, temp);
}

uint8_t TM1648A_Display_Fridge_LED_Get(void){
	//LD38, Dig7-SegA, bit pos 0
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(7);
	if(temp & (1<<0)){
		return 1;
	}
	else{
		return 0;
	}
}

void TM1648A_Display_Fridge_LED_Toggle(void){
	//LD38, Dig7-SegA, bit pos 0
	if(TM1648A_Display_Fridge_LED_Get()){
		TM1648A_Display_Fridge_LED_Set(0);
	}
	else{
		TM1648A_Display_Fridge_LED_Set(1);
	}
}








void TM1648A_Display_Indicator_LED_Set(uint8_t val){
	//LD41, Dig6-SegC, bit pos 2
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(6);
	TM1648_Display_Assign_Bit_Val(&temp, 2, val);
  TM1648A_Set_Reqested_Digit_Val(6, temp);
}

uint8_t TM1648A_Display_Indicator_LED_Get(void){
	//LD41, Dig6-SegC, bit pos 2
	uint8_t temp;
	temp  = TM1648A_Get_Current_Digit_Val(6);
	if(temp & (1<<2)){
		return 1;
	}
	else{
		return 0;
	}
}

void TM1648A_Display_Indicator_LED_Toggle(void){
	//LD41, Dig6-SegC, bit pos 2
	if(TM1648A_Display_Indicator_LED_Get()){
		TM1648A_Display_Indicator_LED_Set(0);
	}
	else{
		TM1648A_Display_Indicator_LED_Set(1);
	}
}








void TM1648A_Display_All_Segments_On(void){
	TM1648A_Set_Reqested_Digit_Val(1, 0xFF);
	TM1648A_Set_Reqested_Digit_Val(2, 0xFF);
	TM1648A_Set_Reqested_Digit_Val(3, 0xFF);
	TM1648A_Set_Reqested_Digit_Val(4, 0xFF);
	TM1648A_Set_Reqested_Digit_Val(5, 0xFF);
	TM1648A_Set_Reqested_Digit_Val(6, 0xFF);
	TM1648A_Set_Reqested_Digit_Val(7, 0xFF);
}

void TM1648A_Display_All_Segments_Off(void){
	TM1648A_Set_Reqested_Digit_Val(1, 0x00);
	TM1648A_Set_Reqested_Digit_Val(2, 0x00);
	TM1648A_Set_Reqested_Digit_Val(3, 0x00);
	TM1648A_Set_Reqested_Digit_Val(4, 0x00);
	TM1648A_Set_Reqested_Digit_Val(5, 0x00);
	TM1648A_Set_Reqested_Digit_Val(6, 0x00);
	TM1648A_Set_Reqested_Digit_Val(7, 0x00);
}

void TM1648A_Display_FC_Segments_Off(void){
	TM1648A_Set_Reqested_Digit_Val(1, 0x00);
	TM1648A_Set_Reqested_Digit_Val(2, 0x00);
	TM1648A_Display_FC_Degree_C_LED_Set(0);
}

void TM1648A_Display_PC_Segments_Off(void){
	TM1648A_Set_Reqested_Digit_Val(3, 0x00);
	TM1648A_Set_Reqested_Digit_Val(4, 0x00);
}











typedef struct tm1648a_captouch_t{
	uint8_t  RawValue;
	uint8_t  CurrentTouchState[TM1648A_CAPTOUCH_CHANNELS];
  uint8_t  LastTouchState[TM1648A_CAPTOUCH_CHANNELS];
	uint8_t  Reserved;
  uint32_t TouchDuration[TM1648A_CAPTOUCH_CHANNELS];
  uint32_t TouchDurationTemp[TM1648A_CAPTOUCH_CHANNELS];
  uint8_t  LongTouchFlag[TM1648A_CAPTOUCH_CHANNELS];
  uint8_t  TriggerMethod[TM1648A_CAPTOUCH_CHANNELS];
  uint8_t  ReferenceTimerUse;
	uint8_t  Error;
}tm1648a_captouch_t;

static tm1648a_captouch_t TM1648A_CapTouch;





void TM1648A_CapTouch_Struct_Init(void){
	TM1648A_CapTouch.RawValue = 0;
	for(uint8_t i=0;i<5;i++){
    TM1648A_CapTouch.CurrentTouchState[i] = 0;
		TM1648A_CapTouch.LastTouchState[i] = 0;
		TM1648A_CapTouch.TouchDuration[i] = 0;
		TM1648A_CapTouch.TouchDurationTemp[i] = 0;
		TM1648A_CapTouch.LongTouchFlag[i] = 0;
		TM1648A_CapTouch.TriggerMethod[i] = 0;
	}
	TM1648A_CapTouch.ReferenceTimerUse = 0;
	TM1648A_CapTouch.Error = 0;
}



uint8_t TM1648A_CapTouch_Read_Touch_Reg(void){
	uint8_t temp = 0, val = 0;
	if(SoftSerial_Read_Byte(TM1648A_CAPTOUCH_REG, &temp)){
		val = temp;
	}
  return val;
}

uint8_t TM1648A_CapTouch_Process_Touch_Val(void){
	uint8_t temp = 0, val = 0;
	temp = TM1648A_CapTouch_Read_Touch_Reg();
		if(temp & (1<<TM1648A_CAPTOUCH_KEY1_BIT)){
			val |= 0x01;
		}
		if(temp & (1<<TM1648A_CAPTOUCH_KEY2_BIT)){
			val |= 0x02;
		}
		if(temp & (1<<TM1648A_CAPTOUCH_KEY3_BIT)){
			val |= 0x04;
		}
		if(temp & (1<<TM1648A_CAPTOUCH_KEY4_BIT)){
			val |= 0x08;
		}
		if(temp & (1<<TM1648A_CAPTOUCH_KEY5_BIT)){
			val |= 0x10;
		}
  return val;
}

uint8_t TM1648A_CapTouch_Get_Touch_Button_States(void){
	uint8_t sts = 0;
  sts = TM1648A_CapTouch_Process_Touch_Val();
	TM1648A_CapTouch.RawValue = sts;
	return sts;
}


//Touch button channel 0 - 4
uint8_t TM1648A_CapTouch_Get_Single_Button_State(uint8_t button){
	uint8_t sts = 0;
	if( button < TM1648A_CAPTOUCH_CHANNELS ){
	  if(TM1648A_CapTouch.RawValue &  (1 << button)){
		  sts = 1;
	  }
  }
	else{
		TM1648A_CapTouch.Error = TM1648A_ERROR_CAPTOUCH_CHANNEL_OUTSIDE_BOUNDARY;
	}
	return sts;
}

//Touch button channel 0 - 4
void TM1648A_CapTouch_Check_Trigger(uint8_t channel){
  uint8_t current_state=0;
  current_state = TM1648A_CapTouch_Get_Single_Button_State(channel);
  if((TM1648A_CapTouch.LastTouchState[channel]==0) && (current_state==1)){
    //Rising Edge
    TM1648A_CapTouch.LongTouchFlag[channel]=0;
    TM1648A_CapTouch.TriggerMethod[channel]=0x01;
    TM1648A_CapTouch.ReferenceTimerUse=0x01;
  }else if((TM1648A_CapTouch.LastTouchState[channel]==1) && (current_state==0)){
    //Falling Edge
    TM1648A_CapTouch.TriggerMethod[channel]=0x04;
    TM1648A_CapTouch.ReferenceTimerUse=0x00;
  }else if((TM1648A_CapTouch.LastTouchState[channel]==1) && (current_state==1)){
    //Constant Touched
    TM1648A_CapTouch.TriggerMethod[channel]=0x02;
  }else{
    TM1648A_CapTouch.TriggerMethod[channel]=0x00;
  }
  TM1648A_CapTouch.LastTouchState[channel]=current_state;
}


void TM1648A_CapTouch_Check_Touch_Duration(uint8_t channel, uint32_t refernce_time){
  uint32_t duration=0;
  TM1648A_CapTouch_Check_Trigger(channel);
  if(TM1648A_CapTouch.TriggerMethod[channel]==0x01){
    TM1648A_CapTouch.TouchDurationTemp[channel]=refernce_time;
  }else if(TM1648A_CapTouch.TriggerMethod[channel]==0x04 || TM1648A_CapTouch.TriggerMethod[channel]==0x02){
    duration=refernce_time;
    duration-=TM1648A_CapTouch.TouchDurationTemp[channel];
    if(duration>0){
      TM1648A_CapTouch.TouchDuration[channel]=duration;
    }
    if(TM1648A_CapTouch.TriggerMethod[channel]==0x04){
      TM1648A_CapTouch.TouchDurationTemp[channel]=refernce_time;
    }
  }
  else{
    TM1648A_CapTouch.TouchDuration[channel]=0;
    TM1648A_CapTouch.TouchDurationTemp[channel]=0;
  }
}

void TM1648A_CapTouch_Scan_Sensors(uint32_t refernce_time){
	TM1648A_CapTouch_Get_Touch_Button_States();
  for(uint8_t channel=0; channel<TM1648A_CAPTOUCH_CHANNELS; channel++){
    TM1648A_CapTouch_Check_Touch_Duration(channel, refernce_time);
  }
}

uint8_t TM1648A_CapTouch_Short_Pressed(uint8_t channel){
    uint8_t sts=0;
    if((TM1648A_CapTouch.TriggerMethod[channel] == 0x04) && (TM1648A_CapTouch.TouchDuration[channel]>TM1648A_CAPTOUCH_SHORT_PRESS_TIME_MIN) && (TM1648A_CapTouch.TouchDuration[channel]<TM1648A_CAPTOUCH_SHORT_PRESS_TIME_MAX)){
        sts=1;
    }
    return sts;
}

uint8_t TM1648A_CapTouch_Long_Pressed(uint8_t channel){
    uint8_t sts = 0;
    if((TM1648A_CapTouch.TouchDuration[channel]>TM1648A_CAPTOUCH_LONG_PRESS_TIME) && (TM1648A_CapTouch.LongTouchFlag[channel] == 0)){
        TM1648A_CapTouch.LongTouchFlag[channel] = 1;
        sts = 1;
    }
    return sts;
}

uint32_t TM1648A_CapTouch_Press_Duration_Get(uint8_t channel){
    return TM1648A_CapTouch.TouchDuration[channel];
}

uint8_t TM1648A_CapTouch_Reference_Timer_Use_Get(void){
    return TM1648A_CapTouch.ReferenceTimerUse;
}






void TM1648A_Display_Init(void){
	TM1648A_Init();
	TM1648A_CapTouch_Struct_Init();
	TM1648A_Set_Requested_Brightness_Val(7);
	TM1648A_Display_All_Segments_On();
	TM1648A_Update_Display();
	TM1648A_Delay_Ms(1000);
	TM1648A_Display_All_Segments_Off();
	TM1648A_Update_Display();
	TM1648A_Delay_Ms(200);
	
	
}

