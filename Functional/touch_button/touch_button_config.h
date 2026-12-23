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

#endif /* TOUCH_BUTTON_CONFIG_H */
