# Protocol Service (563L Display Board = Master)

Display Board <-> Control Board link, per the "563L Communication Protocol"
workbook (Sync / Query / Command). This board is the Master (`0xA5`); the
Control Board is the Slave (`0x5A`) and only replies after the Master sent a packet.

## UART
`COMM_UART_INSTANCE`, 9600 8N1. RX bytes come from `UART_Driver_ReadByte()`.

## Frame
`Header | Length | CheckSum | Type | Data... | CRC_H | CRC_L`

- Length = total frame bytes.
- CheckSum = `0x100 - sum(Byte0, Byte1, Byte3..ByteN)`: the CheckSum byte and the two CRC bytes are not summed.
- CRC16 (nibble table, final byte swap) over Byte0..ByteN, **CheckSum byte included**.
- Multi-byte fields are Big Endian. Temperatures are S16 Q8 (degC x 256).

> The workbook says "all datas except this byte" for the CheckSum. Because the CRC
> includes the CheckSum, the CRC bytes cannot also be in the CheckSum; this
> implementation excludes them. Confirm the Control Board does the same.

## Packets
| Type | Master -> Slave | Slave -> Master |
|---|---|---|
| `0x00` Sync | 7 B, data `0x00` | 34 B SyncData |
| `0x01` Query | 7 B, data = cabinet (Fridge `0x00`, Freezer `0x01`) | 27 B: Array_Len + 10 x S16 Q8 |
| `0x02` Command | 12 B: Fridge idx, Freezer idx, Defrost, Diagnosis, Reset, Buzzer | 34 B SyncData |

Index is 0-based. Index `0xFF` = no change; Defrost/Diagnosis `0` none, `1` start, `2` stop;
Reset `1` trigger; Buzzer IDs in `protocol_commands.h`.

## Files
| File | Role |
|---|---|
| `protocol_parser` | byte stream -> frame boundary (Length field) |
| `protocol` | frame build, CheckSum/CRC check, UART TX/RX |
| `protocol_codec` | decode SyncData / QueryData, `ProtocolStatus_*` and `ProtocolQuery_*` getters |
| `protocol_control` | Master scheduler: Sync every 1 s, Query until both arrays known, Command queue with 3 tries |
| `protocol_commands.h`, `protocol_types.h` | constants and structures |

## Main loop
```c
Protocol_Process();          // frames -> ProtocolControl_OnFrame
ProtocolControl_Process();   // sends Command, then Sync (every 1 s), then Query
```
Commands are queued with `ProtocolControl_Set...()`; a Command is sent as soon as
the link is idle and is retransmitted (same frame) if no reply arrives.
