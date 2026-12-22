#include "firmware.h"
#include "protocol/protocol_commands.h"
#include "systemclock/systemclock.h"
#include "gpio/gpio.h"
#include "board.h"
#include "timecore/timecore.h"
#include "logger/frontend/logger.h"
#include <stdbool.h>
#include <stdint.h>
#include "captouch/captouch.h"
#include "display/display.h"
#include "uart/uart_driver.h"
#include "protocol/protocol.h"
#include "protocol/protocol_control.h"
#include "protocol/protocol_codec.h"

/* --------------------------------------------------------------------------
 * Test UI configuration
 * -------------------------------------------------------------------------- */

#define FIRMWARE_TEMP_DISPLAY_MIN        -500U
#define FIRMWARE_TEMP_DISPLAY_MAX        500U

#define FIRMWARE_TOUCH_CH_RIGHT_DISPLAY   2U   /* Right display number */
#define FIRMWARE_TOUCH_CH_LEFT_DISPLAY    3U   /* Left display number  */

/* Initial SetIO values sent to the Mainboard after start-up. */
#define FIRMWARE_INIT_INVERTER_RPS       PROTOCOL_SETIO_INVERTER_RPS_MIN
#define FIRMWARE_INIT_EVF2_DUTY          0U
#define FIRMWARE_INIT_EVF1_DUTY          25U
#define FIRMWARE_INIT_COF_DUTY           25U

/* --------------------------------------------------------------------------
 * State
 * -------------------------------------------------------------------------- */

static uint16_t right_number = FIRMWARE_TEMP_DISPLAY_MIN;
static uint16_t left_number  = FIRMWARE_TEMP_DISPLAY_MIN;

/* Updated by Firmware_OnProtocolFrame(); valid frames only (CheckSum + CRC16 ok). */
static volatile uint32_t rx_frame_count;
static volatile uint8_t  rx_last_cmd;

static uint8_t led_timer;

/* --------------------------------------------------------------------------
 * Helpers
 * -------------------------------------------------------------------------- */

static void Firmware_OnProtocolFrame(const uint8_t *frame, uint16_t frame_length)
{
    /* frame[0] = 0x5A, frame[3] = CMD. Heartbeat = CMD 0x03 (S->M, 500 ms). */
    rx_last_cmd = frame[3];
    rx_frame_count++;

    (void)ProtocolCodec_OnFrame(frame, frame_length);
}

static uint16_t Firmware_NextDisplayNumber(uint16_t value)
{
    value++;

    if (value > FIRMWARE_TEMP_DISPLAY_MAX)
    {
        value = FIRMWARE_TEMP_DISPLAY_MIN;
    }

    return value;
}

/* --------------------------------------------------------------------------
 * Public API
 * -------------------------------------------------------------------------- */

void Firmware_Setup(void)
{
    SystemClock_Init();
    GPIO_Init();
    UART_Driver_Init(
        COMM_UART_INSTANCE,
        UART_ENABLE,
        UART_ENABLE,
        COMM_UART_BAUDRATE,
        COMM_UART_PARITY,
        COMM_UART_STOP_BITS
    );

    UART_Driver_Rx_Interrupt_Enable(COMM_UART_INSTANCE);

    Protocol_Init();
    Protocol_SetFrameHandler(Firmware_OnProtocolFrame);

    TimeCore_Init();
    LOG_Init();
    Display_Init();
    CapTouch_Init();

    // Display_WriteNumbers(ProtocolStatus_GetCaS1DeciC(), ProtocolStatus_GetCaS2DeciC());

    /*
     * Configure first (CMD 0x02): without it the Mainboard keeps the damper
     * and the cabinet LEDs (CaL1/CaL2) disabled. Single damper is fitted.
     */
    if (!Protocol_SendConfigureLed(true, true, false))
    {
        LOG_INFO(LOG_MODULE_SYSTEM, "Configure LED rejected");
    }

    if (!Protocol_SendConfigureSingleDamper(true))
    {
        LOG_INFO(LOG_MODULE_SYSTEM, "Configure damper rejected");
    }

    {
        Protocol_SetIO_t initial_set_io =
        {
            .inverter_pwm_rps = FIRMWARE_INIT_INVERTER_RPS,
            .evf2_duty        = FIRMWARE_INIT_EVF2_DUTY,
            .evf1_duty        = FIRMWARE_INIT_EVF1_DUTY,
            .reserved         = 0U,
            .cof_duty         = FIRMWARE_INIT_COF_DUTY,
            .valve            = PROTOCOL_VALVE_OFF,
            .damper           = PROTOCOL_DAMPER_SINGLE_OPEN,
            .load1            = (PROTOCOL_LOAD1_LED_CAL2 ),
            .load2            = 0U,
            .load3            = 0U,
            .beep_id          = PROTOCOL_BUZZER_ID_ONCE,
            .status_flags     = 0U
        };

        (void)ProtocolControl_Init(&initial_set_io);

        if (Protocol_SendSetIO(&initial_set_io))
        {
            LOG_INFO(LOG_MODULE_SYSTEM, "SetIO TX test sent");
        }
        else
        {
            LOG_INFO(LOG_MODULE_SYSTEM, "SetIO TX test rejected");
        }
    }

    led_timer = TimeCore_CreateTimer(1000);
    TimeCore_StartTimer(led_timer);

}

void Firmware_Loop(void)
{
    Protocol_Process();

    if (CapTouch_Short_Pressed_Single_Channel(FIRMWARE_TOUCH_CH_RIGHT_DISPLAY))
    {
        right_number = Firmware_NextDisplayNumber(right_number);
        Display_WriteRightNumber(right_number);
    }

    if (CapTouch_Short_Pressed_Single_Channel(FIRMWARE_TOUCH_CH_LEFT_DISPLAY))
    {
        left_number = Firmware_NextDisplayNumber(left_number);
        Display_WriteLeftNumber(left_number);
    }

    if(TimeCore_ContinousExpiredEvent(led_timer)){
        // ProtocolControl_SetLoad3EvH1(true);
        Display_WriteTemperatures(ProtocolStatus_GetCaS1DeciC(), ProtocolStatus_GetCaS2DeciC());
        // LOG_DEBUG(LOG_MODULE_SYSTEM,"FC: %d",ProtocolStatus_GetCaS1DeciC());
    }

    Display_Update();
    TimeCore_MainLoop();
    CapTouch_Scan_Sensors(TimeCore_GetTick());
    LOG_MainLoop(TimeCore_GetTick());
}
