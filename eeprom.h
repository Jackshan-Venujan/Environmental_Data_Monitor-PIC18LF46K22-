#ifndef EEPROM_H
#define EEPROM_H

#include "config.h"

#define EEPROM_SIZE 1024U

// Initialize EEPROM driver
void EEPROM_Init(void);

// Read one byte
bool EEPROM_ReadByte(
    uint16_t address,
    uint8_t *data);

// Write one byte
bool EEPROM_WriteByte(
    uint16_t address,
    uint8_t data);

// Read multiple bytes
bool EEPROM_ReadBlock(
    uint16_t address,
    uint8_t *buffer,
    uint16_t length);

// Write multiple bytes
bool EEPROM_WriteBlock(
    uint16_t address,
    const uint8_t *buffer,
    uint16_t length);

#endif
