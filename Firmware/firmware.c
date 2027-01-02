#include "firmware.h"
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
#include "protocol/protocol_service.h"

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
    LOG_Init();
    ProtocolService_Init();   /* after TimeCore_Init: creates the Sync timer */
    Display_Init();
    CapTouch_Init();
    TouchButton_Init();
}

void Firmware_Loop(void)
{
    ProtocolService_Process();
    TouchButton_Process();

    Display_Update();
    TimeCore_MainLoop();
    CapTouch_Scan_Sensors(TimeCore_GetTick());
    LOG_MainLoop(TimeCore_GetTick());
}
