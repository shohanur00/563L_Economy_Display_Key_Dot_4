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
#include "touch_button/touch_button.h"
#include "door/door.h"
#include "uart/uart_driver.h"
#include "protocol/protocol.h"
#include "protocol/protocol_control.h"
#include "protocol/protocol_codec.h"

/* --------------------------------------------------------------------------
 * Test UI configuration
 * -------------------------------------------------------------------------- */


/* --------------------------------------------------------------------------
 * State
 * -------------------------------------------------------------------------- */


static uint8_t led_timer;

static void Firmware_OnProtocolFrame(const uint8_t *frame, uint16_t frame_length)
{
    uint16_t i;

    LOG_INFO(LOG_MODULE_SYSTEM, "RX packet len=%u type=0x%X",
             (unsigned int)frame_length, (unsigned int)frame[3]);

    for (i = 0U; i < frame_length; i++)
    {
        LOG_INFO(LOG_MODULE_SYSTEM, "RX[%u]=0x%X",
                 (unsigned int)i, (unsigned int)frame[i]);
    }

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

    TimeCore_Init();
    Protocol_Init();
    Protocol_SetFrameHandler(Firmware_OnProtocolFrame);

    LOG_Init();
    Display_Init();
    CapTouch_Init();
    TouchButton_Init();
    Door_Init();

    led_timer = TimeCore_CreateTimer(1000);
    TimeCore_StartTimer(led_timer);

}

void Firmware_Loop(void)
{
    Protocol_Process();

    Door_Process();
    TouchButton_Process();

    if (TimeCore_ContinousExpiredEvent(led_timer))
    {
        /* Send the 7-byte Master Sync request directly over the communication UART. */
        {
            static const uint8_t sync_frame[7] =
            {
                0xA5U, 0x07U, 0x54U, 0x00U, 0x00U, 0x28U, 0xBDU
            };
            UART_Driver_Write(COMM_UART_INSTANCE, sync_frame, sizeof(sync_frame));
        }
        /* Temperatures only while the Fridge door is open and no set-temperature is shown */
        // if (Door_IsFridgeOpen() && !TouchButton_IsSetWindowActive())
        // {
        //     Display_WriteTemperatures(ProtocolStatus_GetCaS1DeciC(), ProtocolStatus_GetCaS2DeciC());
        // }

        // LOG_INFO(LOG_MODULE_SYSTEM,"RUNNING...");

        // LOG_DEBUG(LOG_MODULE_SYSTEM, "Sync %u DoS1:%d DoS2:%d link:%d",
        //           (unsigned int)ProtocolStatus_GetSyncCount(),
        //           ProtocolStatus_IsDoS1(), ProtocolStatus_IsDoS2(),
        //           ProtocolControl_IsLinkAlive());
    }

    Display_Update();
    TimeCore_MainLoop();
    CapTouch_Scan_Sensors(TimeCore_GetTick());
    LOG_MainLoop(TimeCore_GetTick());
}
