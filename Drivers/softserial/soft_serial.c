#include "stm32g030xx.h"
#include "soft_serial.h"
#include "gpio/gpio.h"

/* ============================================================
 * Private data structure
 * ============================================================ */

typedef struct soft_serial_t
{
    uint8_t TotalSlaves;
    uint8_t SlaveAddresses[127];
    uint8_t TargetAddress;
    uint8_t LastAckSts;
    uint8_t Error;
} soft_serial_t;

static soft_serial_t SoftSerial;

/* ============================================================
 * Private definitions
 * ============================================================ */

#define SOFT_SERIAL_ERROR_NONE          0x00U
#define SOFT_SERIAL_ERROR_WRITE_ADDR    0x01U
#define SOFT_SERIAL_ERROR_WRITE_REG     0x02U
#define SOFT_SERIAL_ERROR_WRITE_DATA    0x03U

#define SOFT_SERIAL_ERROR_READ_ADDR     0x11U
#define SOFT_SERIAL_ERROR_READ_REG      0x12U
#define SOFT_SERIAL_ERROR_READ_DATA     0x13U

/* ============================================================
 * GPIO line mode helpers
 * ============================================================ */

static void SoftSerial_Set_Pin_Output(uint32_t pin)
{
    GPIO_Mode_t mode = GPIO_MODE_OUTPUT;
    GPIO_Ioctl(pin, GPIO_IOCTL_SET_MODE, &mode);
}

static void SoftSerial_Set_Pin_Input(uint32_t pin)
{
    GPIO_Mode_t mode = GPIO_MODE_INPUT;
    GPIO_Ioctl(pin, GPIO_IOCTL_SET_MODE, &mode);
}

/* ============================================================
 * Structure initialization
 * ============================================================ */

static void SoftSerial_Struct_Init(void)
{
    SoftSerial.TotalSlaves = 0U;
    SoftSerial.TargetAddress = 0x00U;
    SoftSerial.LastAckSts = SOFT_SERIAL_NACKED;
    SoftSerial.Error = SOFT_SERIAL_ERROR_NONE;
}

/* ============================================================
 * GPIO initialization
 * SOFT_SERIAL_CLK -> SCL
 * SOFT_SERIAL_DIO -> SDA
 * ============================================================ */

void SoftSerial_GPIO_Init(void)
{
    /*
     * Release both open-drain bus lines.
     * External pull-up resistors are required on SCL and SDA.
     */
    SoftSerial_Set_Pin_Input(SOFT_SERIAL_CLK);
    SoftSerial_Set_Pin_Input(SOFT_SERIAL_DIO);
}

/* ============================================================
 * GPIO control
 * ============================================================ */

void SoftSerial_Set_SCL(uint8_t logic)
{
    if (logic == SOFT_SERIAL_LOGIC_LOW)
    {
        GPIO_Write(SOFT_SERIAL_CLK, GPIO_LOW);
        SoftSerial_Set_Pin_Output(SOFT_SERIAL_CLK);
    }
    else
    {
        /* Open-drain HIGH: release the bus line. */
        SoftSerial_Set_Pin_Input(SOFT_SERIAL_CLK);
    }
}

uint8_t SoftSerial_Get_SCL(void)
{
    return (GPIO_Read(SOFT_SERIAL_CLK) != 0U)
               ? SOFT_SERIAL_LOGIC_HIGH
               : SOFT_SERIAL_LOGIC_LOW;
}

void SoftSerial_Set_SDA(uint8_t logic)
{
    if (logic == SOFT_SERIAL_LOGIC_LOW)
    {
        GPIO_Write(SOFT_SERIAL_DIO, GPIO_LOW);
        SoftSerial_Set_Pin_Output(SOFT_SERIAL_DIO);
    }
    else
    {
        /* Open-drain HIGH: release the bus line. */
        SoftSerial_Set_Pin_Input(SOFT_SERIAL_DIO);
    }
}

uint8_t SoftSerial_Get_SDA(void)
{
    SoftSerial_Set_Pin_Input(SOFT_SERIAL_DIO);

    return (GPIO_Read(SOFT_SERIAL_DIO) != 0U)
               ? SOFT_SERIAL_LOGIC_HIGH
               : SOFT_SERIAL_LOGIC_LOW;
}

/* ============================================================
 * Timing
 * ============================================================ */

void SoftSerial_Bit_Delay(void)
{
    for (volatile uint16_t i = 0U; i < SOFT_SERIAL_BIT_DELAY; i++)
    {
        __NOP();
    }
}

void SoftSerial_Half_Bit_Delay(void)
{
    for (volatile uint16_t i = 0U; i < SOFT_SERIAL_HALF_BIT_DELAY; i++)
    {
        __NOP();
    }
}

/* ============================================================
 * Bus operations
 * ============================================================ */

void SoftSerial_Idle(void)
{
    SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_HIGH);
    SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_HIGH);
    SoftSerial_Bit_Delay();
}

void SoftSerial_Start(void)
{
    SoftSerial_Idle();

    SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_LOW);
    SoftSerial_Half_Bit_Delay();

    SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_LOW);
    SoftSerial_Half_Bit_Delay();
}

void SoftSerial_Restart(void)
{
    SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_LOW);
    SoftSerial_Half_Bit_Delay();

    SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_HIGH);
    SoftSerial_Half_Bit_Delay();

    SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_HIGH);
    SoftSerial_Half_Bit_Delay();

    SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_LOW);
    SoftSerial_Half_Bit_Delay();

    SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_LOW);
    SoftSerial_Half_Bit_Delay();
}

void SoftSerial_Stop(void)
{
    SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_LOW);
    SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_LOW);
    SoftSerial_Half_Bit_Delay();

    SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_HIGH);
    SoftSerial_Half_Bit_Delay();

    SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_HIGH);
    SoftSerial_Half_Bit_Delay();
}

/* ============================================================
 * Byte operations
 * ============================================================ */

void SoftSerial_Send_Byte(uint8_t val)
{
    for (uint8_t i = 0U; i < 8U; i++)
    {
        if ((val & 0x80U) != 0U)
        {
            SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_HIGH);
        }
        else
        {
            SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_LOW);
        }

        SoftSerial_Bit_Delay();

        SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_HIGH);

        while (SoftSerial_Get_SCL() != SOFT_SERIAL_LOGIC_HIGH)
        {
            __NOP();
        }

        SoftSerial_Half_Bit_Delay();
        SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_LOW);
        SoftSerial_Bit_Delay();

        val <<= 1U;
    }
}

uint8_t SoftSerial_Receive_Byte(void)
{
    uint8_t received_byte = 0U;

    SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_HIGH);

    for (uint8_t i = 0U; i < 8U; i++)
    {
        received_byte <<= 1U;

        SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_HIGH);

        while (SoftSerial_Get_SCL() != SOFT_SERIAL_LOGIC_HIGH)
        {
            __NOP();
        }

        SoftSerial_Half_Bit_Delay();

        if (SoftSerial_Get_SDA() == SOFT_SERIAL_LOGIC_HIGH)
        {
            received_byte |= 0x01U;
        }

        SoftSerial_Half_Bit_Delay();
        SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_LOW);
        SoftSerial_Bit_Delay();
    }

    return received_byte;
}

/* ============================================================
 * ACK / NACK
 * ============================================================ */

uint8_t SoftSerial_Get_Ack_Sts(void)
{
    uint8_t sts;

    SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_HIGH);
    SoftSerial_Bit_Delay();

    SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_HIGH);

    while (SoftSerial_Get_SCL() != SOFT_SERIAL_LOGIC_HIGH)
    {
        __NOP();
    }

    SoftSerial_Half_Bit_Delay();
    sts = SoftSerial_Get_SDA();
    SoftSerial_Half_Bit_Delay();

    SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_LOW);
    SoftSerial_Bit_Delay();

    if (sts == SOFT_SERIAL_LOGIC_HIGH)
    {
        return SOFT_SERIAL_NACKED;
    }

    return SOFT_SERIAL_ACKED;
}

uint8_t SoftSerial_Send_Frame(uint8_t val)
{
    SoftSerial_Send_Byte(val);
    SoftSerial.LastAckSts = SoftSerial_Get_Ack_Sts();

    return SoftSerial.LastAckSts;
}

/* Master sends ACK for more data, NACK for the final byte. */
uint8_t SoftSerial_Receive_Frame(uint8_t ack)
{
    uint8_t rec_val = SoftSerial_Receive_Byte();

    if (ack == SOFT_SERIAL_ACKED)
    {
        SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_LOW);
    }
    else
    {
        SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_HIGH);
    }

    SoftSerial_Bit_Delay();
    SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_HIGH);

    while (SoftSerial_Get_SCL() != SOFT_SERIAL_LOGIC_HIGH)
    {
        __NOP();
    }

    SoftSerial_Half_Bit_Delay();
    SoftSerial_Set_SCL(SOFT_SERIAL_LOGIC_LOW);
    SoftSerial_Set_SDA(SOFT_SERIAL_LOGIC_HIGH);
    SoftSerial_Bit_Delay();

    SoftSerial.LastAckSts = ack;

    return rec_val;
}

/* ============================================================
 * Target address
 * ============================================================ */

void SoftSerial_Set_Target_Addr(uint8_t addr)
{
    SoftSerial.TargetAddress = (uint8_t)(addr & 0x7FU);
}

uint8_t SoftSerial_Get_Target_Addr(void)
{
    return SoftSerial.TargetAddress;
}

/* ============================================================
 * Bus scan
 * ============================================================ */

void SoftSerial_Bus_Scan_For_Slaves(void)
{
    SoftSerial.TotalSlaves = 0U;

    for (uint8_t i = 1U; i < 127U; i++)
    {
        SoftSerial_Start();

        if (SoftSerial_Send_Frame((uint8_t)(i << 1U)) == SOFT_SERIAL_ACKED)
        {
            if (SoftSerial.TotalSlaves < 127U)
            {
                SoftSerial.SlaveAddresses[SoftSerial.TotalSlaves] = i;
                SoftSerial.TotalSlaves++;
            }
        }

        SoftSerial_Stop();
    }
}

/* ============================================================
 * Register write
 * ============================================================ */

uint8_t SoftSerial_Write_Byte(uint8_t reg_addr, uint8_t reg_data)
{
    uint8_t sts = SOFT_SERIAL_FALSE;

    SoftSerial.Error = SOFT_SERIAL_ERROR_NONE;

    SoftSerial_Start();

    SoftSerial_Send_Frame((uint8_t)((SoftSerial.TargetAddress << 1U) |
                                    SOFT_SERIAL_OP_WRITE));

    if (SoftSerial.LastAckSts == SOFT_SERIAL_NACKED)
    {
        SoftSerial.Error = SOFT_SERIAL_ERROR_WRITE_ADDR;
    }
    else
    {
        SoftSerial_Send_Frame(reg_addr);

        if (SoftSerial.LastAckSts == SOFT_SERIAL_NACKED)
        {
            SoftSerial.Error = SOFT_SERIAL_ERROR_WRITE_REG;
        }
        else
        {
            SoftSerial_Send_Frame(reg_data);

            if (SoftSerial.LastAckSts == SOFT_SERIAL_NACKED)
            {
                SoftSerial.Error = SOFT_SERIAL_ERROR_WRITE_DATA;
            }
            else
            {
                SoftSerial.Error = SOFT_SERIAL_ERROR_NONE;
                sts = SOFT_SERIAL_TRUE;
            }
        }
    }

    SoftSerial_Stop();
    return sts;
}

uint8_t SoftSerial_Write_Burst(uint8_t reg_addr,
                               const uint8_t *reg_data,
                               uint8_t data_len)
{
    uint8_t sts = SOFT_SERIAL_FALSE;

    if ((reg_data == 0) || (data_len == 0U))
    {
        SoftSerial.Error = SOFT_SERIAL_ERROR_WRITE_DATA;
        return SOFT_SERIAL_FALSE;
    }

    SoftSerial.Error = SOFT_SERIAL_ERROR_NONE;

    SoftSerial_Start();

    SoftSerial_Send_Frame((uint8_t)((SoftSerial.TargetAddress << 1U) |
                                    SOFT_SERIAL_OP_WRITE));

    if (SoftSerial.LastAckSts == SOFT_SERIAL_NACKED)
    {
        SoftSerial.Error = SOFT_SERIAL_ERROR_WRITE_ADDR;
    }
    else
    {
        SoftSerial_Send_Frame(reg_addr);

        if (SoftSerial.LastAckSts == SOFT_SERIAL_NACKED)
        {
            SoftSerial.Error = SOFT_SERIAL_ERROR_WRITE_REG;
        }
        else
        {
            sts = SOFT_SERIAL_TRUE;

            for (uint8_t i = 0U; i < data_len; i++)
            {
                SoftSerial_Send_Frame(reg_data[i]);

                if (SoftSerial.LastAckSts == SOFT_SERIAL_NACKED)
                {
                    SoftSerial.Error = SOFT_SERIAL_ERROR_WRITE_DATA;
                    sts = SOFT_SERIAL_FALSE;
                    break;
                }
            }
        }
    }

    SoftSerial_Stop();
    return sts;
}

/* ============================================================
 * Register read
 * ============================================================ */

uint8_t SoftSerial_Read_Byte(uint8_t reg_addr, uint8_t *reg_data)
{
    uint8_t sts = SOFT_SERIAL_FALSE;

    if (reg_data == 0)
    {
        SoftSerial.Error = SOFT_SERIAL_ERROR_READ_DATA;
        return SOFT_SERIAL_FALSE;
    }

    SoftSerial.Error = SOFT_SERIAL_ERROR_NONE;

    SoftSerial_Start();

    SoftSerial_Send_Frame((uint8_t)((SoftSerial.TargetAddress << 1U) |
                                    SOFT_SERIAL_OP_WRITE));

    if (SoftSerial.LastAckSts == SOFT_SERIAL_NACKED)
    {
        SoftSerial.Error = SOFT_SERIAL_ERROR_READ_ADDR;
    }
    else
    {
        SoftSerial_Send_Frame(reg_addr);

        if (SoftSerial.LastAckSts == SOFT_SERIAL_NACKED)
        {
            SoftSerial.Error = SOFT_SERIAL_ERROR_READ_REG;
        }
        else
        {
            SoftSerial_Restart();

            SoftSerial_Send_Frame((uint8_t)((SoftSerial.TargetAddress << 1U) |
                                            SOFT_SERIAL_OP_READ));

            if (SoftSerial.LastAckSts == SOFT_SERIAL_NACKED)
            {
                SoftSerial.Error = SOFT_SERIAL_ERROR_READ_ADDR;
            }
            else
            {
                *reg_data = SoftSerial_Receive_Frame(SOFT_SERIAL_NACKED);
                SoftSerial.Error = SOFT_SERIAL_ERROR_NONE;
                sts = SOFT_SERIAL_TRUE;
            }
        }
    }

    SoftSerial_Stop();
    return sts;
}

uint8_t SoftSerial_Read_Burst(uint8_t reg_addr,
                              uint8_t *reg_data,
                              uint8_t data_len)
{
    uint8_t sts = SOFT_SERIAL_FALSE;

    if ((reg_data == 0) || (data_len == 0U))
    {
        SoftSerial.Error = SOFT_SERIAL_ERROR_READ_DATA;
        return SOFT_SERIAL_FALSE;
    }

    SoftSerial.Error = SOFT_SERIAL_ERROR_NONE;

    SoftSerial_Start();

    SoftSerial_Send_Frame((uint8_t)((SoftSerial.TargetAddress << 1U) |
                                    SOFT_SERIAL_OP_WRITE));

    if (SoftSerial.LastAckSts == SOFT_SERIAL_NACKED)
    {
        SoftSerial.Error = SOFT_SERIAL_ERROR_READ_ADDR;
    }
    else
    {
        SoftSerial_Send_Frame(reg_addr);

        if (SoftSerial.LastAckSts == SOFT_SERIAL_NACKED)
        {
            SoftSerial.Error = SOFT_SERIAL_ERROR_READ_REG;
        }
        else
        {
            SoftSerial_Restart();

            SoftSerial_Send_Frame((uint8_t)((SoftSerial.TargetAddress << 1U) |
                                            SOFT_SERIAL_OP_READ));

            if (SoftSerial.LastAckSts == SOFT_SERIAL_NACKED)
            {
                SoftSerial.Error = SOFT_SERIAL_ERROR_READ_ADDR;
            }
            else
            {
                for (uint8_t i = 0U; i < data_len; i++)
                {
                    uint8_t ack = (i < (uint8_t)(data_len - 1U))
                                      ? SOFT_SERIAL_ACKED
                                      : SOFT_SERIAL_NACKED;

                    reg_data[i] = SoftSerial_Receive_Frame(ack);
                }

                SoftSerial.Error = SOFT_SERIAL_ERROR_NONE;
                sts = SOFT_SERIAL_TRUE;
            }
        }
    }

    SoftSerial_Stop();
    return sts;
}

/* ============================================================
 * Status getters
 * ============================================================ */

uint8_t SoftSerial_Get_Error(void)
{
    return SoftSerial.Error;
}

uint8_t SoftSerial_Get_Last_Ack_Sts(void)
{
    return SoftSerial.LastAckSts;
}

uint8_t SoftSerial_Total_Slaves_Found(void)
{
    return SoftSerial.TotalSlaves;
}

uint8_t SoftSerial_Get_Slave_Addr(uint8_t index)
{
    if (index < SoftSerial.TotalSlaves)
    {
        return SoftSerial.SlaveAddresses[index];
    }

    return 0x00U;
}

/* ============================================================
 * Main initialization
 * ============================================================ */

void SoftSerial_Init(void)
{
    SoftSerial_Struct_Init();
    SoftSerial_GPIO_Init();
    SoftSerial_Bus_Scan_For_Slaves();

    /* Select the first detected slave, if available. */
    if (SoftSerial_Total_Slaves_Found() > 0U)
    {
        SoftSerial_Set_Target_Addr(SoftSerial_Get_Slave_Addr(0U));
    }
}
