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
#include "uart/uart_driver.h"
#include "protocol/protocol.h"

#define FIRMWARE_SYNC_PERIOD_MS    1000U   /* workbook: Master sends Sync every 1 s */

static uint8_t sync_timer;

/* Valid frames only (CheckSum and CRC16 ok). Decoding comes with the next protocol step. */
static void Firmware_OnProtocolFrame(const uint8_t *frame, uint16_t frame_length)
{
    LOG_INFO(LOG_MODULE_SYSTEM, "RX type=0x%X len=%u",
             (unsigned int)frame[3], (unsigned int)frame_length);
}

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
    TouchButton_Init();

    sync_timer = TimeCore_CreateTimer(FIRMWARE_SYNC_PERIOD_MS);
    TimeCore_StartTimer(sync_timer);
}

void Firmware_Loop(void)
{
    Protocol_Process();
    TouchButton_Process();

    if (TimeCore_ContinousExpiredEvent(sync_timer))
    {
        const uint8_t dummy = 0x00U;

        (void)Protocol_SendPacket(PROTOCOL_PKT_SYNC, &dummy, 1U);
    }

    Display_Update();
    TimeCore_MainLoop();
    CapTouch_Scan_Sensors(TimeCore_GetTick());
    LOG_MainLoop(TimeCore_GetTick());
}
