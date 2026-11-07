#ifndef SOFT_SERIAL_H
#define SOFT_SERIAL_H

#include <stdint.h>

/* ============================================================
 * Public API
 * ============================================================ */

void SoftSerial_Init(void);

void SoftSerial_WriteBit(uint8_t bit);
uint8_t SoftSerial_ReadBit(void);

void SoftSerial_WriteByte(uint8_t data);
uint8_t SoftSerial_ReadByte(void);

void SoftSerial_ClockLow(void);
void SoftSerial_ClockHigh(void);

void SoftSerial_DataLow(void);
void SoftSerial_DataHigh(void);

#endif /* SOFT_SERIAL_H */