
#include "display.h"
#include "tm1648a/tm1648a.h"

/* ============================================================
 * Private Functions
 * ============================================================ */

static uint8_t Display_IsValidDigit(uint8_t digit)
{
    return ((digit >= 1U) && (digit <= DISPLAY_DIGIT_COUNT));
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
 *
 * Character index follows TM1648A character table:
 * 0-9  = Numeric characters
 * 10   = Blank
 * 11   = Minus
 * 12-20 = A, b, C, d, E, F, L, U, H
 * 21-22 = Custom characters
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
 *
 * Physical digits: 1, 2, 3
 * Example: 245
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
 *
 * Physical digits: 4, 5, 6
 * Example: 123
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
