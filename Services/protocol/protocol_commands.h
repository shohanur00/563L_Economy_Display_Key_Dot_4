#ifndef PROTOCOL_COMMANDS_H
#define PROTOCOL_COMMANDS_H

#include <stdint.h>

/* Master-to-Slave command identifiers. */
#define PROTOCOL_CMD_CONFIGURE       0x02U
#define PROTOCOL_CMD_SET_IO          0x03U
#define PROTOCOL_CMD_VERSION         0x05U
#define PROTOCOL_CMD_AUTO_TEST       0x06U
#define PROTOCOL_CMD_WIFI_TRANSFER   0x07U

/* Configure (CMD 0x02) sub-command IDs: first payload byte. */
#define PROTOCOL_CONFIG_ID_DOOR_SWITCH   0x01U
#define PROTOCOL_CONFIG_ID_VALVE         0x02U
#define PROTOCOL_CONFIG_ID_DAMPER        0x03U
#define PROTOCOL_CONFIG_ID_LED           0x04U

/*
 * Single damper parameters from the Configure sheet (M->S, Single row).
 * All values are sent as 16-bit big endian. Dual damper uses different
 * values (TOTAL 6330, EXTRA_CLOSE 0, A 2110, B 4220, AB 6330).
 */
#define PROTOCOL_DAMPER_SINGLE_START_MS      4U
#define PROTOCOL_DAMPER_SINGLE_STEP_MS       4U
#define PROTOCOL_DAMPER_SINGLE_STOP_MS       4U
#define PROTOCOL_DAMPER_SINGLE_TOTAL_STEPS   1750U
#define PROTOCOL_DAMPER_SINGLE_EXTRA_CLOSE   100U
#define PROTOCOL_DAMPER_SINGLE_NONE_STEP     0U
#define PROTOCOL_DAMPER_SINGLE_A_STEP        1750U
#define PROTOCOL_DAMPER_SINGLE_B_STEP        0U
#define PROTOCOL_DAMPER_SINGLE_AB_STEP       1750U

/* SetIO field limits (S.B563ZBW.1 Board Communication Protocol V2). */
#define PROTOCOL_SETIO_INVERTER_RPS_MIN   25U
#define PROTOCOL_SETIO_INVERTER_RPS_MAX   75U
#define PROTOCOL_SETIO_DUTY_MAX           100U
#define PROTOCOL_SETIO_STATUS_FLAG_MAX    1U  /* Byte 15: AbnormalShutdown / SelfDiagnostic, 0/1 */

/*
 * SetIO Byte 9: valve mode.
 * NOTE: the Version (CMD 0x05) sheet states "0~6, >=7 = Reset", which conflicts
 * with this table (CO_MODE = 7, RESET = 9). Confirm against the Mainboard
 * firmware before sending PROTOCOL_VALVE_CO_MODE.
 */
typedef enum
{
    PROTOCOL_VALVE_OFF       = 1U,
    PROTOCOL_VALVE_OO_MODE   = 2U,
    PROTOCOL_VALVE_OL_MODE   = 3U,
    PROTOCOL_VALVE_OC_MODE   = 4U,
    PROTOCOL_VALVE_LC_MODE   = 5U,
    PROTOCOL_VALVE_CC_MODE   = 6U,
    PROTOCOL_VALVE_CO_MODE   = 7U,
    PROTOCOL_VALVE_RESET     = 9U
} Protocol_ValveMode_t;

/* SetIO Byte 10: damper mode. */
typedef enum
{
    PROTOCOL_DAMPER_OFF             = 0U,
    PROTOCOL_DAMPER_DUAL_AB_CLOSE   = 1U,
    PROTOCOL_DAMPER_DUAL_A_OPEN     = 2U,
    PROTOCOL_DAMPER_DUAL_B_OPEN     = 3U,
    PROTOCOL_DAMPER_DUAL_AB_OPEN    = 4U,
    PROTOCOL_DAMPER_SINGLE_CLOSE    = 1U,
    PROTOCOL_DAMPER_SINGLE_OPEN     = 4U,
    PROTOCOL_DAMPER_RESET           = 5U
} Protocol_DamperMode_t;

/* SetIO Byte 14: buzzer ID. */
typedef enum
{
    PROTOCOL_BUZZER_ID_NONE       = 0U,
    PROTOCOL_BUZZER_ID_ONCE       = 1U,
    PROTOCOL_BUZZER_ID_TWICE      = 2U,
    PROTOCOL_BUZZER_ID_THRICE     = 3U,
    PROTOCOL_BUZZER_ID_POWER_ON   = 4U
} Protocol_BuzzerID_t;

/*
 * SetIO Load byte bit masks.
 * The source table numbers Load1 bits as 24..31, Load2 as 16..23,
 * and Load3 as 8..15. These masks use bit positions local to each byte.
 */

/* Load1: original BIT24..BIT31. */
#define PROTOCOL_LOAD1_LED_CAL2          (1U << 0U) /* Original BIT24 */
#define PROTOCOL_LOAD1_LED_CAL1          (1U << 2U) /* Original BIT26 */

/* Load2: original BIT16..BIT23 are marked Not Used in the supplied table. */

/* Load3: original BIT8..BIT15. */
#define PROTOCOL_LOAD3_DOORH             (1U << 0U) /* Original BIT8  */
#define PROTOCOL_LOAD3_DAH               (1U << 2U) /* Original BIT10 */
#define PROTOCOL_LOAD3_EVH1              (1U << 3U) /* Original BIT11 */
#define PROTOCOL_LOAD3_VALVE_HEATER      (1U << 5U) /* Original BIT13 */
#define PROTOCOL_LOAD3_UVL               (1U << 6U) /* Original BIT14 */

/* GPIO input/status bits from the supplied table (not SetIO Load outputs). */
#define PROTOCOL_GPIO_IN_FAN_CONDENSER_FAULT   (1U << 0U)
#define PROTOCOL_GPIO_IN_DISPLAY_COM_ERROR     (1U << 1U)
#define PROTOCOL_GPIO_IN_INVERTER_COM_ERROR    (1U << 2U)
#define PROTOCOL_GPIO_IN_OVP_FAULT             (1U << 5U)
#define PROTOCOL_GPIO_IN_FAN_FRIDGE_FAULT      (1U << 6U)
#define PROTOCOL_GPIO_IN_FAN_FREEZER_FAULT     (1U << 7U)
#define PROTOCOL_GPIO_IN_DOS2                  (1U << 8U)
#define PROTOCOL_GPIO_IN_DOS1                  (1U << 11U)

#endif /* PROTOCOL_COMMANDS_H */
