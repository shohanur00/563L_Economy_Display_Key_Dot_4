

/* 
 * File          : captouch.h
 * Author        : Md. Faridul Islam
 * Title         : Generic CVD based CapTouch Library
 * Created       : Jun 15, 2026, 05:13 PM
 * Last Modified : Aug 18, 2026, 06:43 PM
 */



#ifndef   _CAPTOUCH_H_
#define	  _CAPTOUCH_H_


#include  <stdint.h>



//define cap touch data type (variable length)
typedef           int16_t                       captouch_data_t;


/*
 * data acquisition and baseband filtering parameters
 * omitted if digital output touch driver/dedicated ic is used
 * check CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER in captouch_hal.h
 */
#define           CAPTOUCH_NUMBER_OF_CHANNELS            (    5U)	//changed 3 to 5
#define           CAPTOUCH_NUMBER_OF_RAW_SAMPLES         (   16U)
#define           CAPTOUCH_SAMPLE_FILTER_RSHIFT          (    1U)
#define           CAPTOUCH_DETECTION_THRESHOLD           (  200L)
#define           CAPTOUCH_MAX_DEVIATION_FROM_BASELINE   (  800L)
#define           CAPTOUCH_THRESHOLD_HYST_RSHIFT         (    1L)
#define           CAPTOUCH_BASELINE_SLOW_FILTER_RSHIFT   (    8L)
#define           CAPTOUCH_BASELINE_FAST_FILTER_RSHIFT   (    0L)
#define           CAPTOUCH_STARTUP_CALIBRATION_SAMPLES   (   50U)




/*
 * intermediate signal conditioning and timing parameters
 */
#define           CAPTOUCH_CONFIDENCE_COUNTER_THRESHOLD  (    1L)
#define           CAPTOUCH_SHORT_PRESS_TIME_MIN          (    5U)
#define           CAPTOUCH_SHORT_PRESS_TIME_MAX          (  700U)
#define           CAPTOUCH_LONG_PRESS_START_CNT_TIME     (  750L)
#define           CAPTOUCH_LONG_PRESS_TIME               ( 1800L)



/*
 * optional and fine tuning features (boolean inputs, 0 or 1)
 */
#define           CAPTOUCH_USE_MEDIAN5_FILTER            (    1U)
#define           CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH  (    0U)
#define           CAPTOUCH_USE_THREADED_MODE_SCAN        (    0U)
#define           CAPTOUCH_USE_UNINTERRUPTED_BURST_SMPL  (    0U)
#define           CAPTOUCH_USE_DEVIATION_VAL_LIMIT       (    1U)
#define           CAPTOUCH_USE_PKT_NOISE_MEASUREMENT     (    0U)
#define           CAPTOUCH_USE_TOUCH_EVENT_COUNTERS      (    1U)



void              CapTouch_Struct_Init(void);
void              CapTouch_Scan_Sensors(int32_t ref_time);
void              CapTouch_Scan_Sensors_Mainloop_Service(void);
captouch_data_t   CapTouch_Raw_Val_Get(uint8_t index);
captouch_data_t   CapTouch_Acc_Val_Get(uint8_t index);
captouch_data_t   CapTouch_Median_Res_Get(uint8_t index);
captouch_data_t   CapTouch_LPF_Res_Get(uint8_t index);
captouch_data_t   CapTouch_Baseline_Get(uint8_t index);
captouch_data_t   CapTouch_Press_Threshold_Get(uint8_t index);
captouch_data_t   CapTouch_Release_Threshold_Get(uint8_t index);
captouch_data_t   CapTouch_Packet_Noise_Get(uint8_t index);
uint8_t           CapTouch_Result_Get(uint8_t index);
uint16_t          CapTouch_Touch_Duration_Get(uint8_t index);
uint8_t           CapTouch_Trigger_Method_Get(uint8_t index);
uint8_t           CapTouch_Short_Pressed_Single_Channel(uint8_t channel);
uint8_t           CapTouch_Short_Pressed_Any_Channel(void);
uint8_t           CapTouch_Constant_Pressed_Single_Channel(uint8_t channel);
uint8_t           CapTouch_Constant_Pressed_Any_Channel(void);
uint8_t           CapTouch_Long_Pressed_Single_Channel(uint8_t channel);
uint8_t           CapTouch_Long_Pressed_Two_Channels(uint8_t channel1, uint8_t channel2);
uint8_t           CapTouch_Long_Pressed_Three_Channels(uint8_t channel1, uint8_t channel2, uint8_t channel3);
uint8_t           CapTouch_Short_Press_Reg_Get(void);
uint8_t           CapTouch_Long_Press_Reg_Get(void);
uint8_t           CapTouch_Multi_Touch_Flag_Get(void);
uint8_t           CapTouch_Multi_Touch_Latch_Flag_Get(void);
uint8_t           CapTouch_Long_Single_Touch_Event_Flag_Get(void);
uint8_t           CapTouch_Long_Multi_Touch_Event_Flag_Get(void);
uint16_t          CapTouch_Short_Press_Counter_Get(uint8_t index);
uint16_t          CapTouch_Long_Press_Counter_Get(uint8_t index);
uint8_t           CapTouch_Reference_Timer_Use_Flag_Get(void);
void              CapTouch_Init(void);


//disable warning for unused function call
#pragma           warning disable 2053

#endif	



