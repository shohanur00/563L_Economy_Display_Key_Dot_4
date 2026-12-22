#include "display.h"
#include "tm1648a/tm1648a.h"
#include "Parameters/display_parameters.h"

/* ============================================================
 * Private Functions
 * ============================================================ */

static uint8_t Display_IsValidDigit(uint8_t digit)
{
    return ((digit >= 1U) && (digit <= DISPLAY_DIGIT_COUNT));
}

static void Display_WriteSignedTemperature(uint8_t first_digit, int16_t temperature)
{
    uint16_t magnitude;

    if ((temperature < -99) || (temperature > 99))
    {
        return;
    }

    if (temperature < 0)
    {
        magnitude = (uint16_t)(-temperature);
        Display_WriteChar(first_digit, DISPLAY_CHAR_MINUS);
    }
    else
    {
        magnitude = (uint16_t)temperature;
        Display_WriteChar(first_digit, DISPLAY_CHAR_BLANK);
    }

    if (magnitude < 10U)
    {
        if (temperature < 0)
        {
            Display_WriteDigit((uint8_t)(first_digit + 1U), 0U);
        }
        else
        {
            Display_WriteChar((uint8_t)(first_digit + 1U), DISPLAY_CHAR_BLANK);
        }
    }
    else
    {
        Display_WriteDigit((uint8_t)(first_digit + 1U),
                           (uint8_t)(magnitude / 10U));
    }

    Display_WriteDigit((uint8_t)(first_digit + 2U),
                       (uint8_t)(magnitude % 10U));
}


/* ============================================================
 * Initialization
 * ============================================================ */

void Display_Init(void)
{
    TM1648A_Display_Init();
}


/* ============================================================
 * Update Display
 * ============================================================ */

void Display_Update(void)
{
    TM1648A_Update_Display();
}


/* ============================================================
 * Clear Display
 * ============================================================ */

void Display_Clear(void)
{
    for (uint8_t digit = 1U; digit <= DISPLAY_DIGIT_COUNT; digit++)
    {
        TM1648A_Set_Reqested_Digit_Val(digit, 0x00U);
    }

    Display_Update();
}


/* ============================================================
 * Write Raw Segment Value
 * ============================================================ */

void Display_SetDigit(uint8_t digit, uint8_t segments)
{
    if (Display_IsValidDigit(digit))
    {
        TM1648A_Set_Reqested_Digit_Val(digit, segments);
    }
}


/* ============================================================
 * Write Character
 * ============================================================ */

void Display_WriteChar(uint8_t digit, uint8_t character_index)
{
    if (Display_IsValidDigit(digit) &&
        (character_index < DISPLAY_CHARACTER_COUNT))
    {
        TM1648A_Write_Character(digit, character_index);
    }
}


/* ============================================================
 * Write Individual Number
 * ============================================================ */

void Display_WriteDigit(uint8_t digit, uint8_t number)
{
    if (number <= 9U)
    {
        Display_WriteChar(digit, number);
    }
}


/* ============================================================
 * Write 3-Digit Number on Right Side
 * ============================================================ */

void Display_WriteRightNumber(uint16_t number)
{
    if (number > DISPLAY_NUMBER_MAX)
    {
        return;
    }

    TM1648A_Write_Character(
        DISPLAY_RIGHT_DIGIT_1,
        (uint8_t)((number / 100U) % 10U));

    TM1648A_Write_Character(
        DISPLAY_RIGHT_DIGIT_2,
        (uint8_t)((number / 10U) % 10U));

    TM1648A_Write_Character(
        DISPLAY_RIGHT_DIGIT_3,
        (uint8_t)(number % 10U));
}


/* ============================================================
 * Write 3-Digit Number on Left Side
 * ============================================================ */

void Display_WriteLeftNumber(uint16_t number)
{
    if (number > DISPLAY_NUMBER_MAX)
    {
        return;
    }

    TM1648A_Write_Character(
        DISPLAY_LEFT_DIGIT_1,
        (uint8_t)((number / 100U) % 10U));

    TM1648A_Write_Character(
        DISPLAY_LEFT_DIGIT_2,
        (uint8_t)((number / 10U) % 10U));

    TM1648A_Write_Character(
        DISPLAY_LEFT_DIGIT_3,
        (uint8_t)(number % 10U));
}


/* ============================================================
 * Write Signed Temperature
 *
 * Negative values use the first digit as the minus sign.
 * Supported range: -99 to 99.
 * ============================================================ */

void Display_WriteRightTemperature(int16_t temperature_deci_c)
{
    int32_t value = temperature_deci_c;
    int16_t rounded_temperature;

    /* Subtract the configured Fridge offset (Q8), converted to deci-Celsius. */
    value -= (((int32_t)DISPLAY_FRIDGE_TEMP_OFFSET_Q8 * 10) / 256);

    /* Right side: Fridge temperature range. */
    if (value < ((int32_t)DISPLAY_FRIDGE_TEMP_MIN_C * 10))
    {
        value = (int32_t)DISPLAY_FRIDGE_TEMP_MIN_C * 10;
    }
    else if (value > ((int32_t)DISPLAY_FRIDGE_TEMP_MAX_C * 10))
    {
        value = (int32_t)DISPLAY_FRIDGE_TEMP_MAX_C * 10;
    }

    if (value < 0)
    {
        rounded_temperature = (int16_t)(-(((-value) + 5) / 10));
    }
    else
    {
        rounded_temperature = (int16_t)((value + 5) / 10);
    }

    Display_WriteSignedTemperature(DISPLAY_RIGHT_DIGIT_1, rounded_temperature);
}

void Display_WriteLeftTemperature(int16_t temperature_deci_c)
{
    int32_t value = temperature_deci_c;
    int16_t rounded_temperature;

    /* Subtract the configured Freezer offset (Q8), converted to deci-Celsius. */
    value -= (((int32_t)DISPLAY_FREEZER_TEMP_OFFSET_Q8 * 10) / 256);

    /* Left side: Freezer temperature range. */
    if (value < ((int32_t)DISPLAY_FREEZER_TEMP_MIN_C * 10))
    {
        value = (int32_t)DISPLAY_FREEZER_TEMP_MIN_C * 10;
    }
    else if (value > ((int32_t)DISPLAY_FREEZER_TEMP_MAX_C * 10))
    {
        value = (int32_t)DISPLAY_FREEZER_TEMP_MAX_C * 10;
    }

    if (value < 0)
    {
        rounded_temperature = (int16_t)(-(((-value) + 5) / 10));
    }
    else
    {
        rounded_temperature = (int16_t)((value + 5) / 10);
    }

    Display_WriteSignedTemperature(DISPLAY_LEFT_DIGIT_1, rounded_temperature);
}


/* ============================================================
 * Write Both Temperatures
 * ============================================================ */

void Display_WriteTemperatures(int16_t right_temperature_deci_c,
                               int16_t left_temperature_deci_c)
{
    Display_WriteRightTemperature(right_temperature_deci_c);
    Display_WriteLeftTemperature(left_temperature_deci_c);
}


/* ============================================================
 * Write Both Sides
 * ============================================================ */

void Display_WriteNumbers(uint16_t right_number,
                          uint16_t left_number)
{
    Display_WriteRightNumber(right_number);
    Display_WriteLeftNumber(left_number);
}


/* ============================================================
 * Brightness Control
 * ============================================================ */

void Display_SetBrightness(uint8_t brightness)
{
    if (brightness <= DISPLAY_BRIGHTNESS_MAX)
    {
        TM1648A_Set_Requested_Brightness_Val(brightness);
    }
}
