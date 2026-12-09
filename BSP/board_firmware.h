#ifndef BOARD_FIRMWARE_H
#define BOARD_FIRMWARE_H

#include "stm32g030xx.h"
#include "cdefs/cdefs.h"



/* ============================================================================
 * Logger UART Configuration
 * ============================================================================
 *
 * LOG_UART_INSTANCE selects the UART peripheral used by the Logger.
 *
 * Supported values:
 *   1U - USART1
 *   2U - USART2
 *   3U - USART3
 *   4U - UART4
 *   5U - UART5
 *   6U - LPUART1
 *   0U - DISABLE
 * ========================================================================== */

#define LOG_USE_UART                 ENABLE
#define LOG_USE_FLASH                DISABLE
#define LOG_USE_USB                  DISABLE
#define LOG_USE_RTT                  DISABLE

#define LOG_UART_INSTANCE            2U
#define LOG_UART_BAUDRATE            38400U
#define LOG_UART_PARITY              COMMON_UART_PARITY_NONE
#define LOG_UART_STOP_BITS           COMMON_UART_STOPBITS_1


#if LOG_USE_UART == ENABLE

#define LOG_UART_TX_PORT             GPIOA
#define LOG_UART_TX_PIN              2U
#define LOG_UART_RX_PORT             GPIOA
#define LOG_UART_RX_PIN              3U

#else

#define LOG_UART_TX_PORT             NULL
#define LOG_UART_TX_PIN              0
#define LOG_UART_RX_PORT             NULL
#define LOG_UART_RX_PIN              0

#endif



/* ============================================================================
 * Mainboard Communication UART Configuration
 * ========================================================================== */

#define COMM_UART_INSTANCE            1U
#define COMM_UART_BAUDRATE             9600U
#define COMM_UART_PARITY               COMMON_UART_PARITY_NONE
#define COMM_UART_STOP_BITS            COMMON_UART_STOPBITS_1

#define COMM_UART_TX_PORT              GPIOB
#define COMM_UART_TX_PIN               6U
#define COMM_UART_RX_PORT              GPIOB
#define COMM_UART_RX_PIN               7U


/* ============================================================================
 * SOFT SERIAL Configuration
 * ========================================================================== */

#define SOFT_SERIAL_CLK_PORT    GPIOA
#define SOFT_SERIAL_CLK_PIN     11U

#define SOFT_SERIAL_DIO_PORT    GPIOA
#define SOFT_SERIAL_DIO_PIN     12U


/* ============================================================================
 * GPIO Configuration
 * ========================================================================== */

#define LED_PORT                            GPIOA
#define LED_PIN                             0U


#endif /* BOARD_FIRMWARE_H */