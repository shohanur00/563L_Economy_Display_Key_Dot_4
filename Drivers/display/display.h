#ifndef DISPLAY_H
#define DISPLAY_H

#include <stdint.h>

/* ============================================================
 * Display Configuration
 * ============================================================ */

#define DISPLAY_DIGIT_COUNT           6U

/* Right side */
#define DISPLAY_RIGHT_DIGIT_1         1U
#define DISPLAY_RIGHT_DIGIT_2         2U
#define DISPLAY_RIGHT_DIGIT_3         3U

/* Left side */
#define DISPLAY_LEFT_DIGIT_1          4U
#define DISPLAY_LEFT_DIGIT_2          5U
#define DISPLAY_LEFT_DIGIT_3          6U

#define DISPLAY_NUMBER_MAX            999U

#define DISPLAY_BRIGHTNESS_MIN        0U
#define DISPLAY_BRIGHTNESS_MAX        7U

#define DISPLAY_CHARACTER_COUNT       23U
#define DISPLAY_CHAR_BLANK            10U
#define DISPLAY_CHAR_MINUS            11U

/* ============================================================
 * Public Functions
 * ============================================================ */

/* Initialization */
void Display_Init(void);

/* Update requested values to hardware */
void Display_Update(void);

/* Clear both sides */
void Display_Clear(void);

/* Write complete 3-digit unsigned number */
void Display_WriteRightNumber(uint16_t number);
void Display_WriteLeftNumber(uint16_t number);

/* Write signed temperature: -99 to 99 */
void Display_WriteRightTemperature(int16_t temperature);
/* Write right temperature from deci-degrees Celsius, rounded to nearest °C. */
void Display_WriteRightTemperatureDeciC(int16_t temperature_deci_c);
void Display_WriteLeftTemperature(int16_t temperature);
void Display_WriteTemperatures(int16_t right_temperature,
                               int16_t left_temperature);

/* Write number to both sides */
void Display_WriteNumbers(uint16_t right_number,
                          uint16_t left_number);

/* Write individual digit using character-table index */
void Display_WriteChar(uint8_t digit, uint8_t character_index);

/* Write individual numeric digit: 0-9 */
void Display_WriteDigit(uint8_t digit, uint8_t number);

/* Write raw segment data */
void Display_SetDigit(uint8_t digit, uint8_t segments);

/* Brightness: 0-7 */
void Display_SetBrightness(uint8_t brightness);

#endif /* DISPLAY_H */
