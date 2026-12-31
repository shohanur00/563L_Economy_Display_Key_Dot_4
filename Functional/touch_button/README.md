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

## Actions (Commands to the Control Board)

| Event | Behaviour |
|---|---|
| Set-Freezer / Set-Fridge tap | First tap shows the current set temperature for 6 s. Taps inside the window step to the next index (wraps at Array_Len), send `Set_Index_*` and restart the 6 s. |
| Defrost / Diagnosis hold | Toggle: sends `2` (stop) if Sync shows it running, otherwise `1` (start). |
| Both buttons | `Set_System_Reset`. |

The set-temperature array length comes from Query; taps are ignored until it is received.
The shown index is kept locally, so fast taps do not wait for the next Sync.
Buzzer sounds per event are `TOUCH_BUTTON_BEEP_*` in `touch_button_config.h` (all ONCE for now).

## Rules

- Buttons work only while `Door_IsFridgeOpen()` and `System_State` is Normal
  (manual p.7). A touch that starts while blocked is swallowed until released.
- Short presses come from `CapTouch_Short_Pressed_Single_Channel()`. CapTouch
  suppresses them during and after a multi-touch.
- The 3 s hold uses `CapTouch_Touch_Duration_Get()`. `CapTouch_Long_Pressed_*()`
  is not used (its threshold is 1800 ms), so it never consumes the events.
- Each hold and Reset fires once per touch session and re-arms on release.
- While two buttons are touched, single Defrost/Diagnosis are suppressed.
- `TouchButton_IsSetWindowActive()` lets the main loop skip the live temperature
  write while a set temperature is shown.
- Reset has no hold time here. Manual p.7 says 3 s; change if required.

## Integration

`TouchButton_Init()` after `CapTouch_Init()`. `TouchButton_Process()` once per
loop before `CapTouch_Scan_Sensors()`, because short-press flags last one scan.
