# touch_button

Product-level interpretation of the two capacitive touch buttons.
It only maps CapTouch results to Freezer/Fridge events. It does not scan
touch, access the TM1648A, or debounce.

## Data flow

TM1648A reg 0xF0 -> SoftSerial -> CapTouch HAL -> CapTouch state machine
-> `TouchButton_Process()`

## Buttons

| Action                  | Freezer (`TOUCH_BUTTON_CH_FREEZER`) | Fridge (`TOUCH_BUTTON_CH_FRIDGE`) |
|-------------------------|-------------------------------------|-----------------------------------|
| Short press             | Set-Freezer                         | Set-Fridge                        |
| Hold 3 s                | Defrost                             | Diagnosis                         |
| Both touched together   | Reset (no hold time)                |                                   |

Channel numbers and the hold time are in `touch_button_config.h`.

## Rules

- Each event has a small `TouchButton_On...()` function in `touch_button.c`.
  Fill in the product behaviour there.
- Short presses come from `CapTouch_Short_Pressed_Single_Channel()`. CapTouch
  suppresses them during and after a multi-touch.
- The 3 s hold uses `CapTouch_Touch_Duration_Get()`. `CapTouch_Long_Pressed_*()`
  is not used (its threshold is 1800 ms), so it never consumes the events.
- Each hold and Reset fires once per touch session and re-arms on release.
- While two buttons are touched, single Defrost/Diagnosis are suppressed.
- Preconditions from the manual (no abnormal state, CaL2 ON) belong to the
  actions filled in above.

## Integration

`TouchButton_Init()` after `CapTouch_Init()`. `TouchButton_Process()` once per
loop before `CapTouch_Scan_Sensors()`, because short-press flags last one scan.
