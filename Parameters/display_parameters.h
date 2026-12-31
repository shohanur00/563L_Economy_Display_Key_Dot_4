#ifndef DISPLAY_PARAMETERS_H
#define DISPLAY_PARAMETERS_H

#include <stdint.h>

/*
 * Display temperature parameters
 *
 * S8 : Signed 8-bit integer, value in degrees Celsius.
 * Q8 : Signed 16-bit fixed-point value with 8 fractional bits.
 *      Actual temperature = stored_value / 256.
 */

/* Reference: d3 | Data: S8 | Minimum value of Freezer-Display-Temperature | -30 °C */
#define DISPLAY_FREEZER_TEMP_MIN_C          ((int8_t)-30)

/* Reference: d4 | Data: S8 | Maximum value of Freezer-Display-Temperature | 30 °C */
#define DISPLAY_FREEZER_TEMP_MAX_C          ((int8_t)30)

/* Reference: d5 | Data: S8 | Minimum value of Fridge-Display-Temperature | 1 °C */
#define DISPLAY_FRIDGE_TEMP_MIN_C           ((int8_t)1)

/* Reference: d6 | Data: S8 | Maximum value of Fridge-Display-Temperature | 30 °C */
#define DISPLAY_FRIDGE_TEMP_MAX_C           ((int8_t)30)

/* Reference: d7 | Data: Q8 | Offset on Freezer-Display-Temperature | -2.0 °C */
#define DISPLAY_FREEZER_TEMP_OFFSET_Q8      ((int16_t)-512)

/* Reference: d8 | Data: Q8 | Offset on Fridge-Display-Temperature | -3.0 °C */
#define DISPLAY_FRIDGE_TEMP_OFFSET_Q8       ((int16_t)-768)

#endif /* DISPLAY_PARAMETERS_H */
