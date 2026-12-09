#include "firmware.h"
#include "stm32g030xx.h"
#include "systemclock/systemclock.h"
#include "gpio/gpio.h"
#include "board.h"
#include "timecore/timecore.h"
#include "logger/frontend/logger.h"
#include <stdbool.h>
#include <stdint.h>
// #include "tm1648a/tm1648a.h"
#include "captouch/captouch.h"
#include "display/display.h"
#include "uart/uart_driver.h"
#include "protocol/protocol.h"



/* --------------------------------------------------------------------------
 * Firmware Setup
 * -------------------------------------------------------------------------- */

static uint8_t LED_timer; // Define the GPIO pin for the LED
static uint8_t rfRate_timer;

static uint16_t RightNumber = 95;
static uint16_t LeftNumber = 95;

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
    Protocol_Init();
    UART_Driver_Rx_Interrupt_Enable(COMM_UART_INSTANCE);

    TimeCore_Init();

    LOG_Init();

    Display_Init();
    
    CapTouch_Init();

    Display_WriteNumbers(95, 95);

    LED_timer = TimeCore_CreateTimer(500);

    rfRate_timer = TimeCore_CreateTimer(20);

    TimeCore_SetDurationSecurely(LED_timer, 1000);

    TimeCore_StartTimer(LED_timer);
    TimeCore_StartTimer(rfRate_timer);
    LOG_INFO(LOG_MODULE_SYSTEM,"Firmware Running...");

}

/* --------------------------------------------------------------------------
 * Firmware Loop
 * -------------------------------------------------------------------------- */

void Firmware_Loop(void)
{
    uint8_t rx_data;

    while (UART_Driver_ReadByte(COMM_UART_INSTANCE, &rx_data))
    {
        LOG_INFO(LOG_MODULE_SYSTEM, "UART1 RX: %02X", rx_data);
    }

    /* static bool state = false; */

    if(TimeCore_ContinousExpiredEvent(LED_timer))
    {
        // GPIO_Toggle(GPIO_LED); // Toggle the LED state
        // LOG_INFO(LOG_MODULE_SYSTEM,"Firmware Running..."); 
        // TM1648A_Write_Digit_Reg(0,9);
        // Display_WriteRightNumber(24);  // শুধু 1 দেখানোর চেষ্টা
        
        /* LOG_Disable(); */
        /* SWD_TestReadDPIDCODE(); */
        // LOG_INFO(LOG_MODULE_SYSTEM,"Firmware Running...");
    }


    if(CapTouch_Short_Pressed_Single_Channel(2))
    {
        RightNumber++;
        if(RightNumber > 115)
        {
            RightNumber = 95;
        }
        Display_WriteRightNumber(RightNumber);
    }

    if(CapTouch_Short_Pressed_Single_Channel(3))
    {
        LeftNumber++;

        if(LeftNumber > 115)
        {
            LeftNumber = 95;
        }

        Display_WriteLeftNumber(LeftNumber);
    }

    if(TimeCore_ContinousExpiredEvent(rfRate_timer))
    {
        // LOG_INFO(LOG_MODULE_SYSTEM,"REG:%b",CapTouch_Constant_Pressed_Single_Channel(2));
        // LOG_INFO(LOG_MODULE_SYSTEM,"REG:%b",CapTouch_Constant_Pressed_Single_Channel(3));

    }

    Display_Update();
    TimeCore_MainLoop();
    CapTouch_Scan_Sensors(TimeCore_GetTick());
    LOG_MainLoop(TimeCore_GetTick());
    
}