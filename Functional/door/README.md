# door

Door-switch handling for the Freezer and Fridge doors.

| Door    | Switch | Cabinet LED |
|---------|--------|-------------|
| Freezer | DoS1   | CaL1        |
| Fridge  | DoS2   | CaL2        |

- Door state comes from the Mainboard heartbeat (`ProtocolStatus_IsDoS1/2()`).
- A door open turns its Cabinet LED on; closed turns it off. SetIO is sent only
  when the LED state changes.
- Any door open: Display on (the caller writes the temperatures while
  `Door_IsAnyOpen()` is true). All doors closed: `Display_Clear()`.
- Door-Open alarm: starts `DOOR_ALARM_START_DELAY_S` after a door opens, then
  plays `DOOR_ALARM_BUZZER_ID` once every `ON + OFF` seconds until all doors close.
- Parameters are in `Parameters/door_parameters.h`.

Call `Door_Init()` after `TimeCore_Init()` and `ProtocolControl_Init()`.
Call `Door_Process()` once per main loop.
