#include "firmware.h"
#include "protocol/protocol_commands.h"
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
#include "protocol/protocol_control.h"

static uint8_t LED_timer;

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

    UART_Driver_Rx_Interrupt_Enable(COMM_UART_INSTANCE);

    Protocol_Init();
    TimeCore_Init();
    LOG_Init();
    Display_Init();
    CapTouch_Init();

    Display_WriteNumbers(95, 95);

    LED_timer = TimeCore_CreateTimer(500);
    TimeCore_SetDurationSecurely(LED_timer, 1000);
    TimeCore_StartTimer(LED_timer);

    // Hello
    Protocol_SetIO_t initial_set_io =
    {
        .inverter_pwm_rps = 25U,                              /* range 25..75 */
        .evf2_duty        = 0U,
        .evf1_duty        = 25U,
        .reserved         = 0U,
        .cof_duty         = 25U,
        .valve            = PROTOCOL_VALVE_OFF,
        .damper           = PROTOCOL_DAMPER_DUAL_B_OPEN,      /* 3U */
        .load1            = (PROTOCOL_LOAD1_LED_CAL2 |
                            PROTOCOL_LOAD1_LED_CAL1),        /* 5U */
        .load2            = 0U,
        .load3            = 0U,
        .beep_id          = PROTOCOL_BUZZER_ID_ONCE,
        .status_flags     = 0U
    };

    ProtocolControl_Init(&initial_set_io);

    if (Protocol_SendSetIO(&initial_set_io))
    {
        LOG_INFO(LOG_MODULE_SYSTEM, "SetIO TX test sent");
    }
    else
    {
        LOG_INFO(LOG_MODULE_SYSTEM, "SetIO TX test rejected");
    }
    // ProtocolControl_SetLoad3EvH1(true);
    
    // ProtocolControl_SetDamper(PROTOCOL_DAMPER_DUAL_A_OPEN);
    // ProtocolControl_SetDamper(PROTOCOL_DAMPER_RESET);

    // if (ProtocolControl_SetLoad1LedCal1(true))
    //     {
    //         const uint8_t *tx_frame;
    //         uint16_t tx_length;

    //         LOG_INFO(LOG_MODULE_SYSTEM, "Load1 LED CAL1: SUCCESS");

    //         if (Protocol_GetLastTxFrame(&tx_frame, &tx_length))
    //         {
    //             LOG_INFO(LOG_MODULE_SYSTEM, "TX Length: %u", tx_length);
    //             LOG_INFO(LOG_MODULE_SYSTEM, "TX Load1 Byte [11]: %X", tx_frame[11]);
    //             LOG_INFO(LOG_MODULE_SYSTEM, "CAL1 Bit: %s",
    //                      ((tx_frame[11] & PROTOCOL_LOAD1_LED_CAL1) != 0U) ?
    //                      "SET" : "NOT SET");
    //         }
    //         else
    //         {
    //             LOG_INFO(LOG_MODULE_SYSTEM, "TX frame unavailable");
    //         }
    //     }
    //     else
    //     {
    //         LOG_INFO(LOG_MODULE_SYSTEM, "Load1 LED CAL1: FAILED");
    //     }
}

void Firmware_Loop(void)
{
    Protocol_Process();

    if (TimeCore_ContinousExpiredEvent(LED_timer))
    {
        // LOG_INFO(LOG_MODULE_SYSTEM, "Firmware Running...");

        // ProtocolControl_SetBuzzer(PROTOCOL_BUZZER_ID_ONCE);
        // ProtocolControl_SetLoad3DoorH(true);
        // ProtocolControl_SetLoad1LedCal2(true);
        // ProtocolControl_SetEvf2Duty(50);
        // ProtocolControl_SetLoad3EvH1(false);
        // ProtocolControl_SetEvf1Duty(50);        
        // ProtocolControl_SetCofDuty(50);
        // ProtocolControl_SetLoad3EvH1(true);
        // ProtocolControl_SetLoad1LedCal1(true);
        
        
    }

    if (CapTouch_Short_Pressed_Single_Channel(2))
    {
        RightNumber++;
        if (RightNumber > 115U)
        {
            RightNumber = 95U;
        }
        Display_WriteRightNumber(RightNumber);
    }

    if (CapTouch_Short_Pressed_Single_Channel(3))
    {
        LeftNumber++;
        if (LeftNumber > 115U)
        {
            LeftNumber = 95U;
        }
        Display_WriteLeftNumber(LeftNumber);
    }


    Display_Update();
    TimeCore_MainLoop();
    CapTouch_Scan_Sensors(TimeCore_GetTick());
    LOG_MainLoop(TimeCore_GetTick());
}
