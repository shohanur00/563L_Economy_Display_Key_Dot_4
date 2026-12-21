# Firmware Architecture Design Specification

**Project:** L3-P1.2 / SBS563L Radial – Display Board Firmware  
**Repository:** `563L_Economy_Display_Key_Dot_4`  
**Target branch:** `563L_Main_Firmware`  
**Status:** Architecture proposal – hardware and existing-code reconciliation required before implementation

---

## 1. Scope and board responsibility

The L3-P1.2 manual describes two separate electronic boards:

- **Display Board (S.BWTKEY.4 new):** user interface inside the fridge compartment.
- **Main Combined Board:** refrigeration control, sensors, compressor/inverter and load control.

The communication workbook defines the **Display Board as UART Master** and the **Mainboard as UART Slave**. Therefore, this repository's proposed application architecture is for the **Display Board Master**. It must not implement the Mainboard's cooling, compressor, fan, heater, damper or defrost control algorithms.

The Display Board is responsible for:
- Displaying freezer/fridge temperatures and operating indicators.
- Handling touch/button operations described by the manual.
- Sending configuration, SetIO and AutoTest commands to the Mainboard.
- Receiving the Mainboard's periodic status/heartbeat and requested version/status response.
- Managing display-side production-mode indication and user feedback, according to the confirmed protocol contract.

The Mainboard remains authoritative for refrigeration operation and physical load control.

## 2. Design goals

1. Keep hardware access out of application logic.
2. Keep UART framing/CRC independent from command semantics.
3. Use a non-blocking superloop; no long delays in normal operation.
4. Separate UI input interpretation, display presentation and board communication.
5. Parse incoming frames incrementally from the UART RX buffer.
6. Keep protocol payload layouts explicit and testable.
7. Use static memory; avoid dynamic allocation.
8. Preserve the existing drivers and libraries where they are correct; refactor only when required.

## 3. Proposed layered architecture

```text
Application/
  app.c / app.h
  system/
    system_manager.c / .h
    system_state.h
    system_events.h
  ui/
    ui_manager.c / .h
    ui_input.c / .h
    ui_display.c / .h
    ui_feedback.c / .h
  production/
    production_manager.c / .h

Functional/
  communication/
    comm_manager.c / .h
    comm_handler.c / .h
    comm_events.h
  display/
    display_manager.c / .h
    display_model.h
  input/
    input_manager.c / .h
    input_events.h

Services/
  protocol/
    protocol_parser.c / .h
    protocol_builder.c / .h
    protocol_frame.h
    protocol_commands.h
    protocol_codec.c / .h
  scheduler/
  crc/

Drivers/
  uart/
  gpio/
  timer/

BSP/
  board.h
  board_firmware.h
  board_pins.h
  board_config.h
  board_init.c

HAL/
  uart/
  gpio/
  timer/

Libraries/
  containers/
  crc/

Tests/
  unit/
    protocol/
    ui/
    input/
  integration/
    communication/
```

This is the target logical structure, not an instruction to move every existing file immediately. First map current modules to these responsibilities; reuse working code and migrate incrementally.

## 4. Module responsibilities

| Module | Responsibility | Must not do |
|---|---|---|
| `App` | Own setup and superloop orchestration | Contain protocol parsing or UI rules |
| `SystemManager` | Coordinate high-level application state and events | Access MCU registers |
| `UIInput` | Convert physical key/touch events into semantic actions | Build UART frames |
| `UIManager` | Apply manual-defined UI rules and select visible screen/content | Directly drive GPIO/UART |
| `DisplayManager` | Convert a display model into driver operations | Interpret raw protocol bytes |
| `CommManager` | Own communication lifecycle, request scheduling and timeout handling | Know display-driver internals |
| `CommHandler` | Map validated protocol commands/payloads to application events and state updates | Parse raw UART byte streams |
| `ProtocolParser` | Incrementally detect frames, validate length/checksum/CRC | Apply command business logic |
| `ProtocolBuilder` | Build outgoing frames from command and payload | Access UART registers |
| `ProtocolCodec` | Encode/decode typed fields and byte order | Own UI state |
| `Drivers` | Peripheral-level operations | Implement refrigerator/UI business rules |
| `BSP/HAL` | Board pin/peripheral mapping and MCU-specific access | Depend on Application |

## 5. Runtime data flow

### Incoming Mainboard data

```text
UART RX interrupt
  -> UART RX ring buffer
  -> ProtocolParser_Process()
  -> validated protocol frame
  -> CommHandler
  -> application event / Mainboard status model
  -> UIManager
  -> DisplayManager
  -> display driver
```

### Outgoing Display Board commands

```text
Touch / key event
  -> UIInput
  -> UIManager / SystemManager
  -> communication request
  -> CommHandler
  -> ProtocolBuilder
  -> UART Driver
  -> Mainboard
```

### Proposed superloop

```c
void App_Loop(void)
{
    InputManager_Process();
    Communication_Process();
    SystemManager_Process();
    UIManager_Process();
    DisplayManager_Process();
}
```

The exact order and periodic rates must be checked against the current code and hardware timing. Each Process function must return promptly. Time-based work should use the existing TimeCore/tick mechanism rather than blocking delays.

## 6. Protocol service boundary

The communication workbook specifies:

- UART: **9600 baud, 8 data bits, 1 stop bit, no parity, no flow control**.
- Master: **Display Board**, header `0xA5`.
- Slave: **Mainboard**, header `0x5A`.
- Frame fields: Header, Length, CheckSum, CMD, Data, CRC16.
- CheckSum: `0x100 - sum(all data bytes except the checksum byte)` (low 8 bits on the wire).
- CRC implementation uses the workbook's 16-entry lookup table, initial value `0xFFFF`, reflected polynomial `0xA001`, then byte-swaps the result for transmission.

### Command ownership

| CMD | Workbook meaning | Direction / behavior |
|---|---|---|
| `0x02` | Configure | Display Board configures Mainboard before other commands |
| `0x03` | SetIO / Heartbeat | Display Board sends SetIO; Mainboard sends periodic heartbeat/status |
| `0x05` | Version / Status | Display Board requests; Mainboard replies with Version/Status frame |
| `0x06` | AutoTest | Display Board to Mainboard |
| `0x07` | WIFI Transfer | Listed in overview only; payload/behavior not specified in the inspected workbook |

**Important workbook discrepancy:** the Protocol Overview sheet lists HeartBeat as CMD `0x05`. The detailed `SetIO&HeartBeat` sheet defines the Mainboard's 500 ms heartbeat as CMD `0x03`, while `Version (CMD = 0x05)` defines CMD `0x05` as a request/response for version/status. This design follows the detailed sheets: periodic heartbeat = `0x03`; explicit version/status request = `0x05`. Confirm this against the actual Mainboard firmware before hardware integration.

### Protocol implementation rules

- The parser must handle partial frames, back-to-back frames, noise and invalid frames.
- Validate frame boundaries, declared length, checksum and CRC before dispatch.
- Keep the CRC/checksum implementation in the protocol service, with known-answer unit tests copied from the workbook algorithm.
- Use explicit payload structs or field accessors; do not cast an arbitrary RX byte buffer directly to a C struct.
- Keep byte order conversion in ProtocolCodec.
- The UART RX ISR only places bytes into a ring buffer; parsing and command handling run in the main loop.
- A received heartbeat updates a timestamp/status snapshot. Timeout policy and UI indication require confirmation from product requirements; do not invent a timeout value.
- Configure must complete before SetIO, Version/Status or AutoTest requests are sent, as specified by the workbook.

## 7. UI behavior boundary

The Development Instruction Manual defines Display Board behavior including:

- Freezer and fridge temperature display with offsets `d7` and `d8`.
- Freezer/fridge set-temperature display and adjustment.
- Defrost indication (`-d-`, `dU`, `dA`) and diagnosis display (`tXX` / seconds).
- Abnormal refrigeration and abnormal shutdown indication.
- Single-button and double-button actions, including long-press actions.
- Production-mode indication and system-reset interaction.

These behaviors belong in UI/System modules as state transitions and presentation rules. The display driver should only render the requested segments, LEDs and indicators. Touch/key timing should be implemented as non-blocking input events, not embedded inside display code.

The manual also describes Mainboard-only functions (cooling modes, compressor/inverter speed, condenser/evaporator fans, damper, heaters, defrost sequencing, sensor/fan fault detection). These are outside this Display Board firmware's control implementation. The Display Board may display corresponding Mainboard-reported status/fault information where the protocol supplies it.

## 8. State and data ownership

- **UI state:** current screen, selected temperature view, pending setpoint interaction, key/touch interaction state.
- **Mainboard status snapshot:** latest validated sensor readings, load status, fault bits, inverter status and reported firmware information available in received frames.
- **Communication state:** unconfigured/configuring/ready, last valid RX time, request pending state and error counters.
- **Production/UI state:** only display-side flags that are explicitly defined by the manual/protocol.

Keep one authoritative owner for each state. Modules should exchange typed events or snapshots rather than directly modifying each other's private variables.

## 9. Error handling and recovery

- Invalid frame: discard it without changing application state.
- UART overrun/ring-buffer overflow: record a communication fault/counter and resynchronize at the next valid header.
- Missing heartbeat: mark communication status stale only after a product-approved timeout is defined.
- Configure failure or no valid response: remain in a safe communication state and retry according to a defined policy; retry interval/count still needs product confirmation.
- UI must not present unvalidated or stale payload data as current.
- Protocol/communication errors must not directly manipulate physical Mainboard loads.

## 10. Incremental implementation plan

1. **Baseline audit:** confirm MCU, board role, clock, UART instance/pins and current build configuration. Resolve the current repository metadata mismatch before hardware-specific changes.
2. **Protocol unit:** implement frame constants, checksum/CRC, parser and builder; test against workbook examples and captured frames.
3. **UART integration:** connect parser to the existing RX ring buffer; verify 9600 8N1 and non-blocking behavior.
4. **Communication manager:** implement Configure-first lifecycle, SetIO, 500 ms heartbeat reception and explicit CMD 0x05 request/response.
5. **Mainboard status model:** decode only fields defined in the workbook and expose a validated snapshot.
6. **UI model/input:** implement manual-defined display states and button/touch actions without hardware access in business logic.
7. **Display integration:** connect UI model to the existing display driver and validate each indicator/display case.
8. **Production/diagnosis integration:** implement only the Display Board responsibilities and command exchanges supported by the documents.
9. **Hardware integration:** validate with the real Mainboard and record protocol captures for each command.

Each step should be built and tested before the next step begins. Do not perform a broad folder restructure as the first code change.

## 11. Open items before implementation

- Confirm the actual board fitted to this branch: Display Board Master or another board variant.
- Confirm the actual MCU. Current repository metadata is inconsistent: `BSP/board.h` identifies `STM32G431CBT6`, while the checked-in README describes an STM32G030F6P6 bootloader. The startup/CMSIS/linker configuration must be checked before changing MCU-specific files.
- Confirm the Display Board UART peripheral and TX/RX pin mapping from the schematic/BSP.
- Confirm protocol CRC coverage and test vectors using Mainboard firmware or a captured known-good frame.
- Confirm the heartbeat timeout, Configure response/ACK behavior, retry policy and AutoTest payload semantics.
- Confirm whether CMD `0x07` is required; the inspected workbook overview lists it but does not define its payload.
- Confirm which touch/button hardware and display driver are actually populated on this PCB.

No hardware pin, MCU, timeout or undocumented payload should be guessed in the implementation.

## 12. Source documents

- `[P]L3-P1.2 Development Instruction Manual.pdf`, Rev-1.0, pages 1–11.
- `S.B563ZBW.1 Board Communication Protocol V2(2).xls`, sheets: Protocol Overview, Configure, SetIO&HeartBeat, Version (CMD = 0x05), AutoTest.

The reference repository `_261L_Frost_Controller_Seven_Segment_Display` is treated as a behavioral/design reference only; this specification does not assume its source code is to be copied.
