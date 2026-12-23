# touch_button

Product-level interpretation of the two capacitive touch buttons.
It only maps CapTouch results to Freezer/Fridge events. It does not scan
touch, access the TM1648A, or debounce.

## Data flow

TM1648A reg 0xF0 -> SoftSerial -> CapTouch HAL -> CapTouch state machine
-> `TouchButton_Process()` -> `TouchButton_GetEvent()`

## Buttons

| Button  | CapTouch channel          | Short press  | 3 s hold  |
|---------|---------------------------|--------------|-----------|
| Freezer | `TOUCH_BUTTON_CH_FREEZER` | Set-Freezer  | Defrost   |
| Fridge  | `TOUCH_BUTTON_CH_FRIDGE`  | Set-Fridge   | Diagnosis |
| Both    | both channels             | -            | Reset     |

Channel numbers and the hold time are in `touch_button_config.h`.

## Rules

- Each event has a small `TouchButton_On...()` function in `touch_button.c`. Fill in the product behaviour there.
  suppresses them during and after a multi-touch.
- The 3 s hold uses `CapTouch_Touch_Duration_Get()`. `CapTouch_Long_Pressed_*()`
  is not used (its threshold is 1800 ms), so it never consumes the events.
- Each hold fires once per touch session and re-arms when the button is released.
- While two buttons are touched, single Defrost/Diagnosis events are suppressed.
  Reset wins over any other pending event.
- Preconditions from the manual (no abnormal state, CaL2 ON) belong to the
  caller that consumes the event.

## Integration

`TouchButton_Init()` after `CapTouch_Init()`. `TouchButton_Process()` once per
loop before `CapTouch_Scan_Sensors()`, because short-press flags last one scan.
