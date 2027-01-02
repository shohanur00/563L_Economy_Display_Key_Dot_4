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
#include "protocol/protocol_codec.h"

#define FIRMWARE_SYNC_PERIOD_MS    1000U   /* workbook: Master sends Sync every 1 s */

static uint8_t sync_timer;

static Protocol_SyncData_t sync_data;   /* latest decoded Sync reply */
static bool                sync_valid;  /* true once a reply has been decoded */

#define FIRMWARE_LOG_BYTES_PER_LINE    12U   /* logger line buffer is 128 characters */

/* Valid frames only (CheckSum and CRC16 ok). Decoding comes with the next protocol step. */
static void Firmware_OnProtocolFrame(const uint8_t *frame, uint16_t frame_length)
{
    static const char hex[] = "0123456789ABCDEF";
    char     line[(3U * FIRMWARE_LOG_BYTES_PER_LINE) + 1U];
    uint16_t offset;
    uint16_t i;
    uint16_t count;

    LOG_INFO(LOG_MODULE_SYSTEM, "RX type=0x%X len=%u",
             (unsigned int)frame[3], (unsigned int)frame_length);

    if (ProtocolCodec_DecodeSync(frame, frame_length, &sync_data))
    {
        sync_valid = true;
    }

    for (offset = 0U; offset < frame_length; offset += FIRMWARE_LOG_BYTES_PER_LINE)
    {
        count = (uint16_t)(frame_length - offset);
        if (count > FIRMWARE_LOG_BYTES_PER_LINE)
        {
            count = FIRMWARE_LOG_BYTES_PER_LINE;
        }

        for (i = 0U; i < count; i++)
        {
            line[3U * i]        = hex[frame[offset + i] >> 4U];
            line[(3U * i) + 1U] = hex[frame[offset + i] & 0x0FU];
            line[(3U * i) + 2U] = ' ';
        }
        line[3U * count] = '\0';

        LOG_INFO(LOG_MODULE_SYSTEM, "RX[%u]: %s", (unsigned int)offset, line);
    }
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

        uint16_t checksum_errors = 0U;
        uint16_t crc_errors      = 0U;

        (void)Protocol_SendPacket(PROTOCOL_PKT_SYNC, &dummy, 1U);

        /* Frames dropped for a bad CheckSum / CRC16 never reach the handler above */
        (void)Protocol_GetRxErrorCounts(&checksum_errors, &crc_errors);
        LOG_INFO(LOG_MODULE_SYSTEM, "TX Sync, RX bad checksum=%u crc=%u",
                 (unsigned int)checksum_errors, (unsigned int)crc_errors);

        if (sync_valid)
        {
            /* temperatures in 0.1 degC */
            LOG_INFO(LOG_MODULE_SYSTEM, "FC=%d RC=%d DE=%d AM=%d set=%u/%u door=0x%X defr=0x%X",
                     (int)ProtocolCodec_Q8ToDeciC(sync_data.fc_temp_q8),
                     (int)ProtocolCodec_Q8ToDeciC(sync_data.rc_temp_q8),
                     (int)ProtocolCodec_Q8ToDeciC(sync_data.df_temp_q8),
                     (int)ProtocolCodec_Q8ToDeciC(sync_data.ams_temp_q8),
                     (unsigned int)sync_data.fc_set_index, (unsigned int)sync_data.rc_set_index,
                     (unsigned int)sync_data.door_status, (unsigned int)sync_data.defrost_status);
            LOG_INFO(LOG_MODULE_SYSTEM, "diag=0x%X/%u ins=%u err=0x%X/0x%X prod=%u comm=%u state=%u cnt=%u",
                     (unsigned int)sync_data.self_diag, (unsigned int)sync_data.self_diag_seconds,
                     (unsigned int)sync_data.ins,
                     (unsigned int)sync_data.periph_fan_error, (unsigned int)sync_data.periph_ntc_error,
                     (unsigned int)sync_data.production_mode, (unsigned int)sync_data.comm_error,
                     (unsigned int)sync_data.system_state, (unsigned int)sync_data.packet_count);
            LOG_INFO(LOG_MODULE_SYSTEM, "CB fwCRC=0x%X%X parCRC=0x%X",
                     (unsigned int)(sync_data.cb_firmware_crc >> 16U),
                     (unsigned int)(sync_data.cb_firmware_crc & 0xFFFFU),
                     (unsigned int)sync_data.cb_parameter_crc);
            sync_valid = false;   /* next line only after a fresh reply */
        }
    }

    Display_Update();
    TimeCore_MainLoop();
    CapTouch_Scan_Sensors(TimeCore_GetTick());
    LOG_MainLoop(TimeCore_GetTick());
}
