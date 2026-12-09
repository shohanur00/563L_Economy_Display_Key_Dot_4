# Protocol Service

The protocol service consumes bytes from the existing UART driver and separates
complete board-communication frames. It does not access UART registers or create
another RX buffer.

## UART transport

- UART instance: `COMM_UART_INSTANCE` (USART1)
- Baud rate: `COMM_UART_BAUDRATE` (9600)
- RX bytes are read using `UART_Driver_ReadByte()`.
- The UART driver's existing interrupt-driven ring buffer is the only RX buffer.

## Frame boundary

| Field | Size |
|---|---:|
| Header | 1 byte |
| Length | 1 byte |
| CheckSum | 1 byte |
| CMD | 1 byte |
| Data | 0..N bytes |
| CRC_H | 1 byte |
| CRC_L | 1 byte |

Headers are `0xA5` (Master to Slave) and `0x5A` (Slave to Master).

The protocol description defines Length as `N + 3`. Therefore the complete
frame size is `Length + 3` bytes, including Header and the two CRC bytes.
The parser rejects Length values below 3 and supports the full one-byte Length
range.

## API

- `Protocol_Init()`: reset parser state.
- `Protocol_SetFrameHandler(handler)`: register a callback for complete frames.
- `Protocol_Process()`: drain available bytes from the UART RX ring buffer.

The callback receives a pointer to the parser's internal frame buffer. Consume
or copy the frame inside the callback; the buffer is reused for the next frame.

This stage only performs frame boundary extraction. CheckSum, CRC, command ID,
and payload validation are intentionally handled in later protocol stages.
