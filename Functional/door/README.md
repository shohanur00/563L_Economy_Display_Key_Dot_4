# door

Display on/off follows the Fridge door (CaL2). The Control Board owns the
Cabinet LEDs and the Door-Open alarm (dS1..dS4), so this module only reads
`Door_Status` from the Sync reply.

- Fridge door open: `Door_IsFridgeOpen()` is true and the caller writes the text.
- Fridge door closed: `Display_Clear()` once.
- Which `Door_Status` bit is the Fridge door is set by `DOOR_FRIDGE_STATUS_MASK`
  in `Parameters/door_parameters.h`. **Unverified:** manual page 1 says DoS2,
  page 11 says DoS1. Check on hardware.

Call `Door_Process()` once per loop after `ProtocolControl_Process()`.
