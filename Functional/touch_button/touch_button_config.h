#ifndef TOUCH_BUTTON_CONFIG_H
#define TOUCH_BUTTON_CONFIG_H

/* ============================================================
 * CapTouch channel assignment of the two touch buttons
 * ============================================================ */

#define TOUCH_BUTTON_CH_FRIDGE        2U      /* right button */
#define TOUCH_BUTTON_CH_FREEZER       3U      /* left button  */

/* ============================================================
 * Timing
 * ============================================================ */

/* Hold time for Defrost and Diagnosis (ms). Reset has no hold time. */
#define TOUCH_BUTTON_LONG_PRESS_MS    3000U

/* Time the set-temperature stays on the display after a tap (manual: 6 s) */
#define TOUCH_BUTTON_SET_WINDOW_MS    6000U

/*
 * Display side of the Freezer digits. 1 = Freezer on the "right" digits of
 * the Display driver, the same side Display_WriteTemperatures() uses for its
 * first argument (CaS1, Freezer). Set to 0 if the Freezer value shows on the
 * Fridge side on the real panel.
 */
#define TOUCH_BUTTON_FREEZER_ON_RIGHT 1U

/* Buzzer sound per event (workbook Table 4.2; final sounds not decided) */
#define TOUCH_BUTTON_BEEP_TAP         PROTOCOL_BUZZER_ID_ONCE
#define TOUCH_BUTTON_BEEP_START       PROTOCOL_BUZZER_ID_ONCE
#define TOUCH_BUTTON_BEEP_STOP        PROTOCOL_BUZZER_ID_ONCE
#define TOUCH_BUTTON_BEEP_RESET       PROTOCOL_BUZZER_ID_ONCE

#endif /* TOUCH_BUTTON_CONFIG_H */
