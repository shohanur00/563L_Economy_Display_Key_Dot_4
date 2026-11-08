#ifndef SOFT_SERIAL_H
#define SOFT_SERIAL_H

#include <stdint.h>

/* ============================================================
 * Status and logic definitions
 * ============================================================ */

#define SOFT_SERIAL_TRUE       1U
#define SOFT_SERIAL_FALSE      0U

#define SOFT_SERIAL_LOGIC_HIGH 1U
#define SOFT_SERIAL_LOGIC_LOW  0U

#define SOFT_SERIAL_OP_READ    1U
#define SOFT_SERIAL_OP_WRITE   0U

#define SOFT_SERIAL_ACKED      1U
#define SOFT_SERIAL_NACKED     0U

#define SOFT_SERIAL_BIT_DELAY      20U
#define SOFT_SERIAL_HALF_BIT_DELAY 10U

/*
 * Keep the project's existing pin definitions unchanged.
 * SOFT_SERIAL_CLK -> SCL
 * SOFT_SERIAL_DIO -> SDA
 */

/* ============================================================
 * Initialization and target address
 * ============================================================ */

void SoftSerial_Init(void);
void SoftSerial_Set_Target_Addr(uint8_t addr);
uint8_t SoftSerial_Get_Target_Addr(void);

/* ============================================================
 * GPIO and timing
 * ============================================================ */

void SoftSerial_GPIO_Init(void);

void SoftSerial_Set_SCL(uint8_t logic);
uint8_t SoftSerial_Get_SCL(void);

void SoftSerial_Set_SDA(uint8_t logic);
uint8_t SoftSerial_Get_SDA(void);

void SoftSerial_Bit_Delay(void);
void SoftSerial_Half_Bit_Delay(void);

/* ============================================================
 * Bus operations
 * ============================================================ */

void SoftSerial_Idle(void);
void SoftSerial_Start(void);
void SoftSerial_Restart(void);
void SoftSerial_Stop(void);

/* ============================================================
 * Byte and frame operations
 * ============================================================ */

void SoftSerial_Send_Byte(uint8_t val);
uint8_t SoftSerial_Receive_Byte(void);

uint8_t SoftSerial_Get_Ack_Sts(void);
uint8_t SoftSerial_Send_Frame(uint8_t val);

/*
 * ack = SOFT_SERIAL_ACKED  : master sends ACK
 * ack = SOFT_SERIAL_NACKED : master sends NACK
 */
uint8_t SoftSerial_Receive_Frame(uint8_t ack);

/* ============================================================
 * Device operations
 * ============================================================ */

void SoftSerial_Bus_Scan_For_Slaves(void);

uint8_t SoftSerial_Write_Byte(uint8_t reg_addr, uint8_t reg_data);
uint8_t SoftSerial_Write_Burst(uint8_t reg_addr,
                               const uint8_t *reg_data,
                               uint8_t data_len);

uint8_t SoftSerial_Read_Byte(uint8_t reg_addr, uint8_t *reg_data);
uint8_t SoftSerial_Read_Burst(uint8_t reg_addr,
                              uint8_t *reg_data,
                              uint8_t data_len);

/* ============================================================
 * Status information
 * ============================================================ */

uint8_t SoftSerial_Get_Error(void);
uint8_t SoftSerial_Get_Last_Ack_Sts(void);

uint8_t SoftSerial_Total_Slaves_Found(void);
uint8_t SoftSerial_Get_Slave_Addr(uint8_t index);

#endif /* SOFT_SERIAL_H */
