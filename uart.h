#ifndef UART_H
#define UART_H

#include "config.h"

// UART initialization
void UART_Init(void);

// UART transmission
void UART_Write(uint8_t data);
void UART_WriteString(const char *str);

// UART transmission 
void UART_Write(uint8_t data);
void UART_WriteString(const char *str);

// UART status
bool UART_IsTxReady(void);
bool UART_IsRxReady(void);

// UART reception
uint8_t UART_Read(void);
bool UART_TryRead(uint8_t *data);

#endif



