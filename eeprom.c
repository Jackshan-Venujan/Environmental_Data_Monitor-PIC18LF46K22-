#include "eeprom.h"


// =====================================
// Initialize EEPROM
// =====================================

void EEPROM_Init(void)
{
    EECON1bits.EEPGD = 0;

    EECON1bits.CFGS = 0;

    EECON1bits.WREN = 0;

    PIE2bits.EEIE = 0;

    PIR2bits.EEIF = 0;
}


// =====================================
// Read one byte
// =====================================

bool EEPROM_ReadByte(
    uint16_t address,
    uint8_t *data)
{
    if ((address >= EEPROM_SIZE) ||
        (data == 0))
    {
        return false;
    }

    // Wait for previous write
    while (EECON1bits.WR)
    {
    }

    // Set EEPROM address
    EEADR = (uint8_t)address;

    EEADRH = (uint8_t)(address >> 8);

    // Select data EEPROM
    EECON1bits.EEPGD = 0;

    EECON1bits.CFGS = 0;

    // Start read operation
    EECON1bits.RD = 1;

    // Obtain stored byte
    *data = EEDATA;

    return true;
}


// =====================================
// Write one byte
// =====================================

bool EEPROM_WriteByte(
    uint16_t address,
    uint8_t data)
{
    uint8_t previousData;

    uint8_t interruptState;

    uint8_t verifyData;

    if (address >= EEPROM_SIZE)
    {
        return false;
    }

    // Read existing value
    if (!EEPROM_ReadByte(
            address,
            &previousData))
    {
        return false;
    }

    // Avoid unnecessary writes
    if (previousData == data)
    {
        return true;
    }

    // Set EEPROM address
    EEADR = (uint8_t)address;

    EEADRH = (uint8_t)(address >> 8);

    // Set data
    EEDATA = data;

    // Select data EEPROM
    EECON1bits.EEPGD = 0;

    EECON1bits.CFGS = 0;

    PIR2bits.EEIF = 0;

    // Enable writing
    EECON1bits.WREN = 1;

    // Save interrupt state
    interruptState = INTCONbits.GIE;

    // Disable interrupts
    INTCONbits.GIE = 0;

    // Required unlock sequence
    EECON2 = 0x55;

    EECON2 = 0xAA;

    EECON1bits.WR = 1;

    // Restore previous interrupt state
    INTCONbits.GIE = interruptState;

    // Wait for write completion
    while (EECON1bits.WR)
    {
    }

    // Disable further writes
    EECON1bits.WREN = 0;

    PIR2bits.EEIF = 0;

    // Verify written data
    if (!EEPROM_ReadByte(
            address,
            &verifyData))
    {
        return false;
    }

    return (verifyData == data);
}


// =====================================
// Read multiple bytes
// =====================================

bool EEPROM_ReadBlock(
    uint16_t address,
    uint8_t *buffer,
    uint16_t length)
{
    uint16_t i;

    if ((buffer == 0) ||
        (address >= EEPROM_SIZE) ||
        (length > (EEPROM_SIZE - address)))
    {
        return false;
    }

    for (i = 0U; i < length; i++)
    {
        if (!EEPROM_ReadByte(
                address + i,
                &buffer[i]))
        {
            return false;
        }
    }

    return true;
}


// =====================================
// Write multiple bytes
// =====================================

bool EEPROM_WriteBlock(
    uint16_t address,
    const uint8_t *buffer,
    uint16_t length)
{
    uint16_t i;

    if ((buffer == 0) ||
        (address >= EEPROM_SIZE) ||
        (length > (EEPROM_SIZE - address)))
    {
        return false;
    }

    for (i = 0U; i < length; i++)
    {
        if (!EEPROM_WriteByte(
                address + i,
                buffer[i]))
        {
            return false;
        }
    }

    return true;
}
