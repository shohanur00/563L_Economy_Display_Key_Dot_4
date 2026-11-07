
#include "soft_serial.h"
#include "gpio/gpio.h"

/* ============================================================
 * Timing
 * ============================================================ */

static void SoftSerial_Delay(void)
{
    for (volatile uint32_t i = 0U; i < 20U; i++)
    {
        __NOP();
    }
}


/* ============================================================
 * Initialization
 * ============================================================ */

void SoftSerial_Init(void)
{
    GPIO_Write(SOFT_SERIAL_CLK, GPIO_HIGH);
    GPIO_Write(SOFT_SERIAL_DIO, GPIO_HIGH);
}


/* ============================================================
 * Signal Control
 * ============================================================ */

void SoftSerial_ClockLow(void)
{
    GPIO_Write(SOFT_SERIAL_CLK, GPIO_LOW);
}


void SoftSerial_ClockHigh(void)
{
    GPIO_Write(SOFT_SERIAL_CLK, GPIO_HIGH);
}


void SoftSerial_DataLow(void)
{
    GPIO_Write(SOFT_SERIAL_DIO, GPIO_LOW);
}


void SoftSerial_DataHigh(void)
{
    GPIO_Write(SOFT_SERIAL_DIO, GPIO_HIGH);
}


/* ============================================================
 * DIO Direction Control
 * ============================================================ */

static void SoftSerial_DataInput(void)
{
    GPIO_Mode_t mode = GPIO_MODE_INPUT;

    GPIO_Ioctl(
        SOFT_SERIAL_DIO,
        GPIO_IOCTL_SET_MODE,
        &mode
    );
}


static void SoftSerial_DataOutput(void)
{
    GPIO_Mode_t mode = GPIO_MODE_OUTPUT;

    GPIO_Ioctl(
        SOFT_SERIAL_DIO,
        GPIO_IOCTL_SET_MODE,
        &mode
    );
}


/* ============================================================
 * Bit Transfer
 * ============================================================ */

void SoftSerial_WriteBit(uint8_t bit)
{
    SoftSerial_ClockLow();

    if (bit != 0U)
    {
        SoftSerial_DataHigh();
    }
    else
    {
        SoftSerial_DataLow();
    }

    SoftSerial_Delay();

    SoftSerial_ClockHigh();

    SoftSerial_Delay();
}


/*
 * DIO must already be configured as INPUT.
 * This function only generates the clock and samples DIO.
 */
static uint8_t SoftSerial_ReadBit(void)
{
    uint8_t bit;

    SoftSerial_ClockLow();
    SoftSerial_Delay();

    SoftSerial_ClockHigh();
    SoftSerial_Delay();

    bit = (GPIO_Read(SOFT_SERIAL_DIO) == GPIO_HIGH) ? 1U : 0U;

    return bit;
}


/* ============================================================
 * Byte Transfer (LSB First)
 * ============================================================ */

void SoftSerial_WriteByte(uint8_t data)
{
    for (uint8_t i = 0U; i < 8U; i++)
    {
        SoftSerial_WriteBit(data & 0x01U);
        data >>= 1U;
    }
}


uint8_t SoftSerial_ReadByte(void)
{
    uint8_t data = 0U;

    /* Release DIO before changing its direction. */
    SoftSerial_DataHigh();
    SoftSerial_DataInput();

    for (uint8_t i = 0U; i < 8U; i++)
    {
        data |= (uint8_t)(SoftSerial_ReadBit() << i);
    }

    /* Restore DIO output mode. */
    SoftSerial_DataOutput();

    return data;
}
