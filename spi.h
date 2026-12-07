#ifndef SPI_H
#define SPI_H

#include "config.h"

// SPI clock configuration
typedef enum
{
    SPI_SPEED_SLOW = 0,
    SPI_SPEED_FAST

} SPI_Speed_t;


// Initialize SPI peripheral
void SPI_Init(void);

// Change SPI clock speed
void SPI_SetSpeed(SPI_Speed_t speed);

// Transmit and receive one byte
uint8_t SPI_Transfer(uint8_t data);

// Transmit one byte
void SPI_Write(uint8_t data);

// Receive one byte
uint8_t SPI_Read(void);

// Select SD card
void SPI_Select(void);

// Deselect SD card
void SPI_Deselect(void);

#endif
