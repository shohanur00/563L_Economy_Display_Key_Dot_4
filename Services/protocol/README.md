# Protocol Service (563L Display Board = Master)

Display Board <-> Control Board link per the "563L Communication Protocol"
workbook (Sync / Query / Command). This board is the Master (`0xA5`); the
Control Board is the Slave (`0x5A`) and only replies after a Master packet.

Current state: frame layer only (build, CheckSum/CRC check, UART TX/RX, frame
splitting). Decoding Sync/Query replies and sending Query/Command come next.

## UART
`COMM_UART_INSTANCE`, 9600 8N1.

## Frame
`Header | Length | CheckSum | Type | Data... | CRC_H | CRC_L`

- Length = total frame bytes.
- CRC16 (nibble table, final byte swap) over the frame without the CRC bytes,
  with Byte2 taken as 0.
- CheckSum = `0x100 - sum(all bytes except Byte2)`, CRC bytes included.
- Sync request: `A5 07 7E 00 00 69 6D` (verified on the board).

## Files
| File | Role |
|---|---|
| `protocol_parser` | byte stream -> frame boundary (Length field) |
| `protocol` | frame build, CheckSum/CRC check, UART TX/RX, `Protocol_SendPacket()` |
| `protocol_commands.h` | packet types (Sync / Query / Command) |
