

/* 
 * File          : captouch.c
 * Author        : Md. Faridul Islam
 * Title         : Generic CVD based CapTouch Library
 * Created       : Jun 15, 2026, 05:13 PM
 * Last Modified : Aug 18, 2026, 04:25 PM
 */


#include "captouch.h"
#include "captouch_hal.h"



#define     CAPTOUCH_RELEASE_THRESHOLD_HYST_VAL (CAPTOUCH_DETECTION_THRESHOLD >> CAPTOUCH_THRESHOLD_HYST_RSHIFT)
#if defined(CAPTOUCH_USE_MEDIAN5_FILTER) && (CAPTOUCH_USE_MEDIAN5_FILTER == 1U)
#define     CAPTOUCH_RAW_DIFF_SMPL_CNT ( 5U)
#else
#define     CAPTOUCH_RAW_DIFF_SMPL_CNT ( 3U)
#endif




typedef struct captouch_t{
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
    captouch_data_t   RawSample[CAPTOUCH_NUMBER_OF_CHANNELS];
    captouch_data_t   AccSample[CAPTOUCH_NUMBER_OF_CHANNELS];
    #if defined(CAPTOUCH_USE_PKT_NOISE_MEASUREMENT) && (CAPTOUCH_USE_PKT_NOISE_MEASUREMENT == 1U)
    captouch_data_t   RawSampleLast[CAPTOUCH_NUMBER_OF_CHANNELS];
    captouch_data_t   PktNoise[CAPTOUCH_NUMBER_OF_CHANNELS];
    #endif
    //median5 needs max 5 slots, data buffer size is limited by 5
	captouch_data_t   MedianDataBuf[5];
	captouch_data_t   MedianResBuf[CAPTOUCH_NUMBER_OF_CHANNELS];
	captouch_data_t   MedianRes;
    uint8_t           MedianSmpleCount;
	captouch_data_t   IIRLPFRes[CAPTOUCH_NUMBER_OF_CHANNELS];
	captouch_data_t   BaseLine[CAPTOUCH_NUMBER_OF_CHANNELS];
    #if defined(CAPTOUCH_USE_DEVIATION_VAL_LIMIT) && (CAPTOUCH_USE_DEVIATION_VAL_LIMIT == 1U)
    captouch_data_t   BaseLineLast[CAPTOUCH_NUMBER_OF_CHANNELS];
    #endif
	captouch_data_t   PressThreshold[CAPTOUCH_NUMBER_OF_CHANNELS];
	captouch_data_t   ReleaseThreshold[CAPTOUCH_NUMBER_OF_CHANNELS];
    #endif
	uint8_t           Confidence[CAPTOUCH_NUMBER_OF_CHANNELS];
	uint8_t           RawResBuf[CAPTOUCH_NUMBER_OF_CHANNELS];
	int16_t           ShiftBuf[16];
    uint8_t           TriggerMethod[CAPTOUCH_NUMBER_OF_CHANNELS];
    uint8_t           LastTouchState[CAPTOUCH_NUMBER_OF_CHANNELS];
    uint16_t          TouchDuration[CAPTOUCH_NUMBER_OF_CHANNELS];
    int32_t           TouchDurationTemp[CAPTOUCH_NUMBER_OF_CHANNELS];
    uint8_t           MultiTouchCnt;
    uint8_t           MultiTouchFlag;
    uint8_t           MultiTouchLatchFlag;
    uint8_t           LongSingleTouchEventFlag;
    uint8_t           LongMultiTouchEventFlag;
    uint8_t           ReferenceTimerUse;
    uint8_t           CurrentChannel;
    uint8_t           ChannelMask[8];
    uint8_t           SampleDone;
    uint8_t           ShortPressReg;
    uint8_t           LongPressReg;
    int32_t           MainLoopCntr;
    #if defined(CAPTOUCH_USE_TOUCH_EVENT_COUNTERS) && (CAPTOUCH_USE_TOUCH_EVENT_COUNTERS == 1U)
    uint16_t          ShortPressCounter[CAPTOUCH_NUMBER_OF_CHANNELS];
    uint16_t          LongPressCounter[CAPTOUCH_NUMBER_OF_CHANNELS];
    #endif
}captouch_t;


captouch_t CapTouch;


enum captouch_state{
    TOUCH_STATE_NOT_TOUCHED          = 0x00U,
    TOUCH_STATE_TOUCHED              = 0x01U,
    TRIGGER_METHOD_NOT_TOUCHED       = 0x00U,
    TRIGGER_METHOD_JUST_TOUCHED      = 0x01U,
    TRIGGER_METHOD_CONSTANT_TOUCHED  = 0x02U,
    TRIGGER_METHOD_TOUCH_RELEASED    = 0x04U,
};


void CapTouch_Struct_Init(void){
    uint8_t cnt;
    int16_t tmp;
    
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
    CapTouch.MedianDataBuf[0] = 0;
	CapTouch.MedianResBuf[0] = 0;
	CapTouch.MedianRes = 0;
    #endif
    
    //fill shift buffer
    tmp = 2;
    CapTouch.ShiftBuf[0] = 0;
    for(cnt = 1; cnt < 15; cnt++){
        CapTouch.ShiftBuf[cnt] = tmp;
        tmp <<= 1;
    }
    //fill channel mask values
    for(cnt = 0; cnt < 8; cnt++){
        CapTouch.ChannelMask[cnt] = (uint8_t) (1 << cnt);
    }
    CapTouch.MainLoopCntr = 0;
}



#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
#if defined(CAPTOUCH_USE_MEDIAN5_FILTER) && (CAPTOUCH_USE_MEDIAN5_FILTER == 0U)
static inline void CapTouch_Median3_Filter(void){
	captouch_data_t tmp;
    
	if( CapTouch.MedianDataBuf[0] > CapTouch.MedianDataBuf[1]){
		tmp = CapTouch.MedianDataBuf[0];
		CapTouch.MedianDataBuf[0] = CapTouch.MedianDataBuf[1];
		CapTouch.MedianDataBuf[1] = tmp;
	}
		
	if( CapTouch.MedianDataBuf[1] > CapTouch.MedianDataBuf[2]){
		tmp = CapTouch.MedianDataBuf[1];
		CapTouch.MedianDataBuf[1] = CapTouch.MedianDataBuf[2];
		CapTouch.MedianDataBuf[2] = tmp;
	}
		
	if( CapTouch.MedianDataBuf[0] > CapTouch.MedianDataBuf[1]){
		tmp = CapTouch.MedianDataBuf[0];
		CapTouch.MedianDataBuf[0] = CapTouch.MedianDataBuf[1];
		CapTouch.MedianDataBuf[1] = tmp;
	}
	CapTouch.MedianRes = CapTouch.MedianDataBuf[1];
}
#endif
#endif



#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
#if defined(CAPTOUCH_USE_MEDIAN5_FILTER) && (CAPTOUCH_USE_MEDIAN5_FILTER == 1U)
static inline void CapTouch_Median5_Filter(void){
	uint8_t i, j;
	captouch_data_t tmp;
	  
	for(i = 0; i < 4; i++){
        for(j = i + 1; j < 5; j++){
            if(CapTouch.MedianDataBuf[j] < CapTouch.MedianDataBuf[i]){
                tmp = CapTouch.MedianDataBuf[i];
                CapTouch.MedianDataBuf[i] = CapTouch.MedianDataBuf[j];
                CapTouch.MedianDataBuf[j] = tmp;
            }
        }
    }
	CapTouch.MedianRes = CapTouch.MedianDataBuf[2];
}
#endif
#endif



#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
static inline void CapTouch_Sample_Channel(uint8_t channel){
    uint8_t cnt;
    
    #if defined(CAPTOUCH_USE_PKT_NOISE_MEASUREMENT) && (CAPTOUCH_USE_PKT_NOISE_MEASUREMENT == 1U)
    captouch_data_t tmp;
    #endif
    
    //backup hardware ADC configuration registers
    CapTouch_HAL_ADC_Config_Backup();
    //clear accumulated result
    CapTouch.AccSample[channel] = 0;
    //accumulated noise in burst packet
    #if defined(CAPTOUCH_USE_PKT_NOISE_MEASUREMENT) && (CAPTOUCH_USE_PKT_NOISE_MEASUREMENT == 1U)
    CapTouch.RawSampleLast[channel] = 0;
    CapTouch.PktNoise[channel] = 0;
    #endif
    
    //take single sample (dummy sample)
    CapTouch_HAL_Analog_Sample_Channel(channel);
    
    //if no interrupts are allowed among burst samples, increases interrupt latency
    #if defined(CAPTOUCH_USE_UNINTERRUPTED_BURST_SMPL) && (CAPTOUCH_USE_UNINTERRUPTED_BURST_SMPL == 1U)
    CapTouch_HAL_Interrupt_State_Backup_Disable();
    #endif
    
    
    for(cnt = 0; cnt < CAPTOUCH_NUMBER_OF_RAW_SAMPLES; cnt++){
        
        //save interrupt state and disable interrupt
        #if defined(CAPTOUCH_USE_UNINTERRUPTED_BURST_SMPL) && (CAPTOUCH_USE_UNINTERRUPTED_BURST_SMPL == 0U)
        CapTouch_HAL_Interrupt_State_Backup_Disable();
        #endif
        
        //take single sample
        CapTouch.RawSample[channel] = CapTouch_HAL_Analog_Sample_Channel(channel);
        
        //restore interrupt state
        #if defined(CAPTOUCH_USE_UNINTERRUPTED_BURST_SMPL) && (CAPTOUCH_USE_UNINTERRUPTED_BURST_SMPL == 0U)
        CapTouch_HAL_Interrupt_State_Restore();
        #endif
        
        //accumulate sample data
        CapTouch.AccSample[channel] += CapTouch.RawSample[channel];
        
        //measure noise and accumulate as packet noise
        #if defined(CAPTOUCH_USE_PKT_NOISE_MEASUREMENT) && (CAPTOUCH_USE_PKT_NOISE_MEASUREMENT == 1U)
        tmp = CapTouch.RawSample[channel] - CapTouch.RawSampleLast[channel];
        if(tmp < 0){
            tmp = -tmp;
        }
        CapTouch.PktNoise[channel] += tmp;
        CapTouch.RawSampleLast[channel] = CapTouch.RawSample[channel];
        #endif
    }
    
    #if defined(CAPTOUCH_USE_UNINTERRUPTED_BURST_SMPL) && (CAPTOUCH_USE_UNINTERRUPTED_BURST_SMPL == 1U)
    CapTouch_HAL_Interrupt_State_Restore();
    #endif
    
    //restore hardware ADC configuration registers
    CapTouch_HAL_ADC_Config_Restore();
}
#endif


#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
static inline void CapTouch_Sample(void){
    captouch_data_t tmp;
    
    //burst sample and return accumulated raw result
    CapTouch_Sample_Channel(CapTouch.CurrentChannel);
    //update data to median filter buffer
    CapTouch.MedianDataBuf[CapTouch.MedianSmpleCount] = CapTouch.AccSample[CapTouch.CurrentChannel];
    //increment median sample buffer index
    CapTouch.MedianSmpleCount++;
    //if sample count reaches median3 or median5, proceed for median filter
    if(CapTouch.MedianSmpleCount >= CAPTOUCH_RAW_DIFF_SMPL_CNT){
        //reset median sample counter
        CapTouch.MedianSmpleCount = 0;
        
        //depending on configuration, use median3 or median5 filter
        #if defined(CAPTOUCH_USE_MEDIAN5_FILTER) && (CAPTOUCH_USE_MEDIAN5_FILTER == 1U)
        CapTouch_Median5_Filter();
        #else
        CapTouch_Median3_Filter();
        #endif
        
        CapTouch.MedianResBuf[CapTouch.CurrentChannel] = CapTouch.MedianRes;
        //proceed for IIR Butterworth filter
        tmp = CapTouch.MedianResBuf[CapTouch.CurrentChannel] - CapTouch.IIRLPFRes[CapTouch.CurrentChannel];
        tmp >>= CAPTOUCH_SAMPLE_FILTER_RSHIFT;
        CapTouch.IIRLPFRes[CapTouch.CurrentChannel] += tmp;
        
        //limit touch detection phase differential result
        #if defined(CAPTOUCH_USE_DEVIATION_VAL_LIMIT) && (CAPTOUCH_USE_DEVIATION_VAL_LIMIT == 1U)
        #if defined(CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH) && (CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH == 1U)
        if( (CapTouch.IIRLPFRes[CapTouch.CurrentChannel] - CapTouch.BaseLine[CapTouch.CurrentChannel]) > CAPTOUCH_MAX_DEVIATION_FROM_BASELINE ){
            if(CapTouch.BaseLineLast[CapTouch.CurrentChannel] != 0){
                CapTouch.IIRLPFRes[CapTouch.CurrentChannel] = CapTouch.BaseLineLast[CapTouch.CurrentChannel] + CAPTOUCH_MAX_DEVIATION_FROM_BASELINE;
            }
            else{
                CapTouch.IIRLPFRes[CapTouch.CurrentChannel] = CapTouch.BaseLine[CapTouch.CurrentChannel] + CAPTOUCH_MAX_DEVIATION_FROM_BASELINE;
            }
        }
        #else
        if( (CapTouch.IIRLPFRes[CapTouch.CurrentChannel] - CapTouch.BaseLine[CapTouch.CurrentChannel]) < -CAPTOUCH_MAX_DEVIATION_FROM_BASELINE){
            if(CapTouch.BaseLineLast[CapTouch.CurrentChannel] != 0){
                CapTouch.IIRLPFRes[CapTouch.CurrentChannel] = CapTouch.BaseLineLast[CapTouch.CurrentChannel] - CAPTOUCH_MAX_DEVIATION_FROM_BASELINE;
            }
            else{
                CapTouch.IIRLPFRes[CapTouch.CurrentChannel] = CapTouch.BaseLine[CapTouch.CurrentChannel] - CAPTOUCH_MAX_DEVIATION_FROM_BASELINE;
            }
        }
        #endif
        #endif
        
        
        //move to next channel
        CapTouch.CurrentChannel++;
        //if channel is out of boundary, return with sample done to proceed for calibration
        if(CapTouch.CurrentChannel >= CAPTOUCH_NUMBER_OF_CHANNELS){
            CapTouch.SampleDone = 1;
            CapTouch.CurrentChannel = 0;
            return;
        }
    }
}
#endif


#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
static inline void CapTouch_Startup_Calibrate(void){
	uint16_t cnt;
    
    //clear variables
    CapTouch.SampleDone = 0;
    CapTouch.CurrentChannel = 0;
    CapTouch.MedianSmpleCount = 0;
    //Sample all channels
	for(cnt = 0; cnt < (CAPTOUCH_NUMBER_OF_CHANNELS+1)*CAPTOUCH_STARTUP_CALIBRATION_SAMPLES; cnt++){
		CapTouch_Sample();
	}
    //update values
    for(cnt = 0; cnt < CAPTOUCH_NUMBER_OF_CHANNELS; cnt++){
		CapTouch.BaseLine[cnt] = CapTouch.IIRLPFRes[cnt];
        #if defined(CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH) && (CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH == 1U)
        CapTouch.PressThreshold[cnt] = CapTouch.BaseLine[cnt] + CAPTOUCH_DETECTION_THRESHOLD;
        CapTouch.ReleaseThreshold[cnt] = CapTouch.BaseLine[cnt] + CAPTOUCH_RELEASE_THRESHOLD_HYST_VAL;
        #else
        CapTouch.PressThreshold[cnt] = CapTouch.BaseLine[cnt] - CAPTOUCH_DETECTION_THRESHOLD;
        CapTouch.ReleaseThreshold[cnt] = CapTouch.BaseLine[cnt] - CAPTOUCH_RELEASE_THRESHOLD_HYST_VAL;
        #endif
	}
    //clear variables
    CapTouch.SampleDone = 0;
    CapTouch.CurrentChannel = 0;
    CapTouch.MedianSmpleCount = 0;
}
#endif


#if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
static inline void CapTouch_Runtime_Calibrate(void){
	uint8_t cnt, filter_rshift;
	int32_t tmp;
	
	for( cnt = 0; cnt < CAPTOUCH_NUMBER_OF_CHANNELS; cnt++){
		if(CapTouch.IIRLPFRes[cnt] < CapTouch.BaseLine[cnt]){
            #if defined(CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH) && (CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH == 1U)
            filter_rshift = CAPTOUCH_BASELINE_FAST_FILTER_RSHIFT;
            #else
			filter_rshift = CAPTOUCH_BASELINE_SLOW_FILTER_RSHIFT;
            #endif
		}
		else{
            #if defined(CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH) && (CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH == 1U)
            filter_rshift = CAPTOUCH_BASELINE_SLOW_FILTER_RSHIFT;
            #else
			filter_rshift = CAPTOUCH_BASELINE_FAST_FILTER_RSHIFT;
            #endif
		}
		tmp = CapTouch.IIRLPFRes[cnt] - CapTouch.BaseLine[cnt];
		if( (tmp > -CapTouch.ShiftBuf[filter_rshift]) && 
			(tmp <  CapTouch.ShiftBuf[filter_rshift])
			){
			if (tmp < 0){
				tmp = -1;
			}
			else{
				tmp = 1;
			}
		}
		else{
			tmp >>= filter_rshift;
		}
		CapTouch.BaseLine[cnt] += tmp;
        
        #if defined(CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH) && (CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH == 1U)
        CapTouch.PressThreshold[cnt] = CapTouch.BaseLine[cnt] + CAPTOUCH_DETECTION_THRESHOLD;
        CapTouch.ReleaseThreshold[cnt] = CapTouch.BaseLine[cnt] + CAPTOUCH_RELEASE_THRESHOLD_HYST_VAL;
        #else
        CapTouch.PressThreshold[cnt] = CapTouch.BaseLine[cnt] - CAPTOUCH_DETECTION_THRESHOLD;
        CapTouch.ReleaseThreshold[cnt] = CapTouch.BaseLine[cnt] - CAPTOUCH_RELEASE_THRESHOLD_HYST_VAL;
        #endif
	}
}
#endif



void CapTouch_Scan_Sensors(int32_t ref_time){
    uint8_t  channel, current_state;
    int32_t  duration;
    
    CapTouch_HAL_Digital_Sample_Once_Per_Loop();
    
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
    
    /*
     * this segment is for analog reading based CVD CapTouch implementation
     */
    
    #if defined(CAPTOUCH_USE_THREADED_MODE_SCAN) && (CAPTOUCH_USE_THREADED_MODE_SCAN == 1U)
    CapTouch_Sample();
    #else
    while(CapTouch.SampleDone != 1){
        CapTouch_Sample();
    }
    #endif
    
    if(CapTouch.SampleDone == 1){
        //calibrate runtime, update baseline
        CapTouch_Runtime_Calibrate();
        
        //update raw results
        for( channel = 0; channel < CAPTOUCH_NUMBER_OF_CHANNELS; channel++){
            #if defined(CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH) && (CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH == 1U)
            if(CapTouch.IIRLPFRes[channel] > CapTouch.PressThreshold[channel]){
            #else
            if(CapTouch.IIRLPFRes[channel] < CapTouch.PressThreshold[channel]){
            #endif
                if(CapTouch.Confidence[channel] < CAPTOUCH_CONFIDENCE_COUNTER_THRESHOLD){
                    CapTouch.Confidence[channel]++;
                    if(CapTouch.Confidence[channel] == CAPTOUCH_CONFIDENCE_COUNTER_THRESHOLD){
                        CapTouch.RawResBuf[channel] = TOUCH_STATE_TOUCHED;
                        
                        
                        //store current baseline
                        #if defined(CAPTOUCH_USE_DEVIATION_VAL_LIMIT) && (CAPTOUCH_USE_DEVIATION_VAL_LIMIT == 1U)
                        if(CapTouch.BaseLineLast[channel] == 0){
                            CapTouch.BaseLineLast[channel] = CapTouch.BaseLine[channel];
                        }
                        #endif
                    }
                }
            }
            #if defined(CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH) && (CAPTOUCH_USE_TOUCH_DETECT_POSITIVE_TH == 1U)
            else if(CapTouch.IIRLPFRes[channel] < CapTouch.ReleaseThreshold[channel]){
            #else
            else if(CapTouch.IIRLPFRes[channel] > CapTouch.ReleaseThreshold[channel]){
            #endif
                if(CapTouch.Confidence[channel] > 0){
                    CapTouch.Confidence[channel]--;
                    if(CapTouch.Confidence[channel] == 0){
                        CapTouch.RawResBuf[channel] = TOUCH_STATE_NOT_TOUCHED;
                        
                        //clear baseline memory
                        #if defined(CAPTOUCH_USE_DEVIATION_VAL_LIMIT) && (CAPTOUCH_USE_DEVIATION_VAL_LIMIT == 1U)
                        CapTouch.BaseLineLast[channel] = 0;
                        #endif
                    }
                }
            }
        }
        //clear flag
        CapTouch.SampleDone = 0;
    }
    #endif

            
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 1U)
    
    /*
     * this segment is for digital reading based CapTouch implementation
     * usually driven by dedicated touch ICs
     */
    
    //update raw results
    for( channel = 0; channel < CAPTOUCH_NUMBER_OF_CHANNELS; channel++){
        if(CapTouch_HAL_Digital_Sample_Channel(channel) == TOUCH_STATE_TOUCHED){
            if(CapTouch.Confidence[channel] < CAPTOUCH_CONFIDENCE_COUNTER_THRESHOLD){
                CapTouch.Confidence[channel]++;
                if(CapTouch.Confidence[channel] == CAPTOUCH_CONFIDENCE_COUNTER_THRESHOLD){
                    CapTouch.RawResBuf[channel] = TOUCH_STATE_TOUCHED;
                }
            }
        }
        else if(CapTouch_HAL_Digital_Sample_Channel(channel) == TOUCH_STATE_NOT_TOUCHED){
            if(CapTouch.Confidence[channel] > 0){
                CapTouch.Confidence[channel]--;
                if(CapTouch.Confidence[channel] == 0){
                    CapTouch.RawResBuf[channel] = TOUCH_STATE_NOT_TOUCHED;
                }
            }
        }
    }
    #endif
    
            
    //clear multi touch flag
    CapTouch.MultiTouchCnt = 0;
    //update events & touch duration
    for(channel = 0; channel < CAPTOUCH_NUMBER_OF_CHANNELS; channel++){
        current_state = CapTouch.RawResBuf[channel];
        //just touched
        if((CapTouch.LastTouchState[channel] == TOUCH_STATE_NOT_TOUCHED) && 
            (current_state == TOUCH_STATE_TOUCHED)){
            CapTouch.TriggerMethod[channel] = TRIGGER_METHOD_JUST_TOUCHED;
            CapTouch.ReferenceTimerUse |= (1 << channel);
            CapTouch.TouchDurationTemp[channel] = ref_time;
            CapTouch.MultiTouchCnt++;
        }
        //touch released
        else if((CapTouch.LastTouchState[channel] == TOUCH_STATE_TOUCHED) && 
                (current_state == TOUCH_STATE_NOT_TOUCHED)){
            CapTouch.TriggerMethod[channel] = TRIGGER_METHOD_TOUCH_RELEASED;
            CapTouch.ReferenceTimerUse &=~ (1 << channel);
            duration = ref_time;
            duration -= CapTouch.TouchDurationTemp[channel];
            if(duration > 0){
                CapTouch.TouchDuration[channel] = (uint16_t)duration;
            }
            CapTouch.TouchDurationTemp[channel] = ref_time;
        }
        //constant touched
        else if((CapTouch.LastTouchState[channel] == TOUCH_STATE_TOUCHED) && 
                (current_state == TOUCH_STATE_TOUCHED) ){
            CapTouch.TriggerMethod[channel] = TRIGGER_METHOD_CONSTANT_TOUCHED;
            duration = ref_time;
            duration -= CapTouch.TouchDurationTemp[channel];
            if(duration > 0){
                CapTouch.TouchDuration[channel] = (uint16_t)duration;
            }
            CapTouch.MultiTouchCnt++;
        }
        //not touched
        else{
            CapTouch.TriggerMethod[channel] = TRIGGER_METHOD_NOT_TOUCHED;
            CapTouch.TouchDuration[channel] = 0;
            CapTouch.TouchDurationTemp[channel] = 0;
        }
        CapTouch.LastTouchState[channel] = current_state;
        
    }
    
    //update events & touch duration
    for(channel = 0; channel < CAPTOUCH_NUMBER_OF_CHANNELS; channel++){
        //update short press register
        if( (CapTouch.TriggerMethod[channel] == TRIGGER_METHOD_TOUCH_RELEASED) && 
            (CapTouch.TouchDuration[channel] > CAPTOUCH_SHORT_PRESS_TIME_MIN) && 
            (CapTouch.TouchDuration[channel] < CAPTOUCH_SHORT_PRESS_TIME_MAX) &&
            (CapTouch.MultiTouchLatchFlag == TOUCH_STATE_NOT_TOUCHED) ){
            
            //set bit to indicate touch event
            CapTouch.ShortPressReg |=  (1 << channel);
            
            //increment short press counter for corresponding channel
            #if defined(CAPTOUCH_USE_TOUCH_EVENT_COUNTERS) && (CAPTOUCH_USE_TOUCH_EVENT_COUNTERS == 1U)
            if(CapTouch.ShortPressCounter[channel] < UINT16_MAX){
                CapTouch.ShortPressCounter[channel]++;
            }
            #endif
        }
        else{
            CapTouch.ShortPressReg &=~ (1 << channel);
        }
        
        //update long press register
        if( (CapTouch.TouchDuration[channel] > CAPTOUCH_LONG_PRESS_TIME) ){
            CapTouch.LongPressReg |=  (1 << channel);
        }
        else{
            CapTouch.LongPressReg &=~ (1 << channel);
        }
    }
    
    //if more than 1 channel was active, raise multi-touch flag
    //MultiTouchFlag will set when two or more channels are touched
    //and cleared when one channel or none are touched
    //MultiTouchLatch will set when two or more channels are touched
    //and cleared when all touch channels are released
    if(CapTouch.MultiTouchCnt > 1){
        CapTouch.MultiTouchFlag = TOUCH_STATE_TOUCHED;
        CapTouch.MultiTouchLatchFlag = TOUCH_STATE_TOUCHED;
    }
    else if(CapTouch.MultiTouchCnt == 1){
        CapTouch.MultiTouchFlag = TOUCH_STATE_NOT_TOUCHED;
    }
    else if(CapTouch.MultiTouchCnt == 0){
        CapTouch.MultiTouchFlag = TOUCH_STATE_NOT_TOUCHED;
        CapTouch.MultiTouchLatchFlag = TOUCH_STATE_NOT_TOUCHED;
        CapTouch.LongSingleTouchEventFlag = TOUCH_STATE_NOT_TOUCHED;
        CapTouch.LongMultiTouchEventFlag = TOUCH_STATE_NOT_TOUCHED;
    }
    
}

void CapTouch_Scan_Sensors_Mainloop_Service(void){
    CapTouch_Scan_Sensors(CapTouch.MainLoopCntr);
    CapTouch.MainLoopCntr++;
    if(CapTouch.ReferenceTimerUse == 0){
        CapTouch.MainLoopCntr = 0;
    }
}

uint8_t CapTouch_Short_Pressed_Single_Channel(uint8_t channel){
    uint8_t sts = TOUCH_STATE_NOT_TOUCHED;
    
    if( CapTouch.ShortPressReg & CapTouch.ChannelMask[channel] ){
        sts = TOUCH_STATE_TOUCHED;
    }
    return sts;
}

uint8_t CapTouch_Short_Pressed_Any_Channel(void){
    uint8_t sts = TOUCH_STATE_NOT_TOUCHED;
    
    if( CapTouch.ShortPressReg != 0 ){
        sts = TOUCH_STATE_TOUCHED;
    }
    return sts;
}


//not tested
uint8_t CapTouch_Constant_Pressed_Single_Channel(uint8_t channel){
    uint8_t sts = TOUCH_STATE_NOT_TOUCHED;
    
    if( (CapTouch.TriggerMethod[channel] == TRIGGER_METHOD_CONSTANT_TOUCHED) && 
        (CapTouch.TouchDuration[channel] > CAPTOUCH_SHORT_PRESS_TIME_MIN) &&
        (CapTouch.MultiTouchFlag == TOUCH_STATE_NOT_TOUCHED) ){
        sts = TOUCH_STATE_TOUCHED;
    }
    return sts;
}


//not tested
uint8_t CapTouch_Constant_Pressed_Any_Channel(void){
    uint8_t channel, sts;
    
    sts = TOUCH_STATE_NOT_TOUCHED;
    for(channel = 0; channel < CAPTOUCH_NUMBER_OF_CHANNELS; channel++){
        sts |= CapTouch_Constant_Pressed_Single_Channel(channel);
    }
    return sts;
}

uint8_t CapTouch_Long_Pressed_Single_Channel(uint8_t channel){
    uint8_t sts = TOUCH_STATE_NOT_TOUCHED;
    
    if( (CapTouch.MultiTouchFlag == TOUCH_STATE_NOT_TOUCHED) &&
        (CapTouch.LongPressReg == CapTouch.ChannelMask[channel]) && 
        (CapTouch.TriggerMethod[channel] == TRIGGER_METHOD_CONSTANT_TOUCHED) &&    
        (CapTouch.LongSingleTouchEventFlag == TOUCH_STATE_NOT_TOUCHED) && 
        (CapTouch.LongMultiTouchEventFlag == TOUCH_STATE_NOT_TOUCHED) ) {
        //set flag to prevent multiple event in each session
        CapTouch.LongSingleTouchEventFlag = TOUCH_STATE_TOUCHED;
        #if defined(CAPTOUCH_USE_TOUCH_EVENT_COUNTERS) && (CAPTOUCH_USE_TOUCH_EVENT_COUNTERS == 1U)
        if(CapTouch.LongPressCounter[channel] < UINT16_MAX){
            CapTouch.LongPressCounter[channel]++;
        }
        #endif
        sts = TOUCH_STATE_TOUCHED;
    }
    return sts;
}

uint8_t CapTouch_Long_Pressed_Two_Channels(uint8_t channel1, uint8_t channel2){
    uint8_t sts = TOUCH_STATE_NOT_TOUCHED;
    uint8_t channel_mask = CapTouch.ChannelMask[channel1] | CapTouch.ChannelMask[channel2];
    
    if( (CapTouch.MultiTouchFlag == TOUCH_STATE_TOUCHED) &&
        (CapTouch.MultiTouchCnt == 2) &&
        (CapTouch.LongPressReg == channel_mask) && 
        (CapTouch.TriggerMethod[channel1] == TRIGGER_METHOD_CONSTANT_TOUCHED) &&   
        (CapTouch.TriggerMethod[channel2] == TRIGGER_METHOD_CONSTANT_TOUCHED) &&   
        (CapTouch.LongSingleTouchEventFlag == TOUCH_STATE_NOT_TOUCHED) && 
        (CapTouch.LongMultiTouchEventFlag == TOUCH_STATE_NOT_TOUCHED) ) {
        //set flag to prevent multiple event in each session
        CapTouch.LongMultiTouchEventFlag = TOUCH_STATE_TOUCHED;
        sts = TOUCH_STATE_TOUCHED;
    }
    return sts;
}

uint8_t CapTouch_Long_Pressed_Three_Channels(uint8_t channel1, uint8_t channel2, uint8_t channel3){
    uint8_t sts = TOUCH_STATE_NOT_TOUCHED;
    uint8_t channel_mask = CapTouch.ChannelMask[channel1] | CapTouch.ChannelMask[channel2] | CapTouch.ChannelMask[channel3];
    
    if( (CapTouch.MultiTouchFlag == TOUCH_STATE_TOUCHED) &&
        (CapTouch.MultiTouchCnt == 3) &&
        (CapTouch.LongPressReg == channel_mask) && 
        (CapTouch.TriggerMethod[channel1] == TRIGGER_METHOD_CONSTANT_TOUCHED) &&   
        (CapTouch.TriggerMethod[channel2] == TRIGGER_METHOD_CONSTANT_TOUCHED) && 
        (CapTouch.TriggerMethod[channel3] == TRIGGER_METHOD_CONSTANT_TOUCHED) &&   
        (CapTouch.LongSingleTouchEventFlag == TOUCH_STATE_NOT_TOUCHED) && 
        (CapTouch.LongMultiTouchEventFlag == TOUCH_STATE_NOT_TOUCHED) ) {
        //set flag to prevent multiple event in each session
        CapTouch.LongMultiTouchEventFlag = TOUCH_STATE_TOUCHED;
        sts = TOUCH_STATE_TOUCHED;
    }
    return sts;
}


captouch_data_t CapTouch_Raw_Val_Get(uint8_t index){
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
    return CapTouch.RawSample[index];
    #else
    return 0;
    #endif
}

captouch_data_t CapTouch_Acc_Val_Get(uint8_t index){
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
    return CapTouch.AccSample[index];
    #else
    return 0;
    #endif
}

captouch_data_t CapTouch_Median_Res_Get(uint8_t index){
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
    return CapTouch.MedianResBuf[index];
    #else
    return 0;
    #endif
}

captouch_data_t CapTouch_LPF_Res_Get(uint8_t index){
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
    return CapTouch.IIRLPFRes[index];
    #else
    return 0;
    #endif
}

captouch_data_t CapTouch_Baseline_Get(uint8_t index){
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
    return CapTouch.BaseLine[index];
    #else
    return 0;
    #endif
}

captouch_data_t CapTouch_Press_Threshold_Get(uint8_t index){
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
    return CapTouch.PressThreshold[index];
    #else
    return 0;
    #endif
}

captouch_data_t CapTouch_Release_Threshold_Get(uint8_t index){
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
    return CapTouch.ReleaseThreshold[index];
    #else
    return 0;
    #endif
}

captouch_data_t CapTouch_Packet_Noise_Get(uint8_t index){
    #if defined(CAPTOUCH_USE_PKT_NOISE_MEASUREMENT) && (CAPTOUCH_USE_PKT_NOISE_MEASUREMENT == 1U)
    return CapTouch.PktNoise[index];
    #else
    return 0;
    #endif
}

uint8_t CapTouch_Result_Get(uint8_t index){
    return CapTouch.RawResBuf[index];
}

uint16_t CapTouch_Touch_Duration_Get(uint8_t index){
    return CapTouch.TouchDuration[index];
}

uint8_t CapTouch_Trigger_Method_Get(uint8_t index){
    return CapTouch.TriggerMethod[index];
}

uint8_t CapTouch_Short_Press_Reg_Get(void){
    return CapTouch.ShortPressReg;
}

uint8_t CapTouch_Long_Press_Reg_Get(void){
    return CapTouch.LongPressReg;
}

uint8_t CapTouch_Multi_Touch_Flag_Get(void){
    return CapTouch.MultiTouchFlag;
}

uint8_t CapTouch_Multi_Touch_Latch_Flag_Get(void){
    return CapTouch.MultiTouchLatchFlag;
}

uint8_t CapTouch_Long_Single_Touch_Event_Flag_Get(void){
    return CapTouch.LongSingleTouchEventFlag;
}

uint8_t CapTouch_Long_Multi_Touch_Event_Flag_Get(void){
    return CapTouch.LongMultiTouchEventFlag;
}

uint16_t CapTouch_Short_Press_Counter_Get(uint8_t index){
    #if defined(CAPTOUCH_USE_TOUCH_EVENT_COUNTERS) && (CAPTOUCH_USE_TOUCH_EVENT_COUNTERS == 1U)
    return CapTouch.ShortPressCounter[index];
    #else
    return 0;
    #endif
}

uint16_t CapTouch_Long_Press_Counter_Get(uint8_t index){
    #if defined(CAPTOUCH_USE_TOUCH_EVENT_COUNTERS) && (CAPTOUCH_USE_TOUCH_EVENT_COUNTERS == 1U)
    return CapTouch.ShortPressCounter[index];
    #else
    return 0;
    #endif
}

uint8_t CapTouch_Reference_Timer_Use_Flag_Get(void){
    return CapTouch.ReferenceTimerUse;
}


void CapTouch_Init(void){
    CapTouch_Struct_Init();
    CapTouch_HAL_Init();
    
    #if defined(CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER) && (CAPTOUCH_HAL_USE_DIGITAL_OUTPUT_TOUCH_DRIVER == 0U)
    CapTouch_Startup_Calibrate();
    #endif
}



