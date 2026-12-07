#include "spi.h"
#include "gpio.h"


// =====================================
// Initialize SPI peripheral
// =====================================

void SPI_Init(void)
{
    // Deselect SD card
    SD_CS_LAT = 1;

    // Disable MSSP1 peripheral
    SSP1CON1bits.SSPEN = 0;

    // Clear SPI configuration registers
    SSP1STAT = 0x00;
    SSP1CON1 = 0x00;
    SSP1CON2 = 0x00;

    // SPI Mode 0
    SSP1CON1bits.CKP = 0;
    SSP1STATbits.CKE = 1;

    // Sample input at middle of data output time
    SSP1STATbits.SMP = 0;

    // SPI Master mode
    // Clock = FOSC / 64 = 125 kHz
    SSP1CON1bits.SSPM = 0b0010;

    // Disable MSSP1 interrupt
    PIE1bits.SSP1IE = 0;

    // Clear interrupt flag
    PIR1bits.SSP1IF = 0;

    // Enable MSSP1 peripheral
    SSP1CON1bits.SSPEN = 1;
}


// =====================================
// Change SPI clock speed
// =====================================

void SPI_SetSpeed(SPI_Speed_t speed)
{
    // Change speed only while SD card is deselected
    SPI_Deselect();

    // Disable SPI peripheral
    SSP1CON1bits.SSPEN = 0;

    if (speed == SPI_SPEED_FAST)
    {
        // FOSC / 4 = 2 MHz
        SSP1CON1bits.SSPM = 0b0000;
    }
    else
    {
        // FOSC / 64 = 125 kHz
        SSP1CON1bits.SSPM = 0b0010;
    }

    // Clear error flags
    SSP1CON1bits.WCOL = 0;
    SSP1CON1bits.SSPOV = 0;

    // Clear interrupt flag
    PIR1bits.SSP1IF = 0;

    // Enable SPI peripheral
    SSP1CON1bits.SSPEN = 1;
}


// =====================================
// Transmit and receive one byte
// =====================================

uint8_t SPI_Transfer(uint8_t data)
{
    // Clear previous interrupt flag
    PIR1bits.SSP1IF = 0;

    // Write data into SPI buffer
    SSP1BUF = data;

    // Wait until SPI transfer is complete
    while (SSP1STATbits.BF == 0)
    {
    }

    // Read received byte
    data = SSP1BUF;

    // Clear interrupt flag
    PIR1bits.SSP1IF = 0;

    return data;
}


// =====================================
// Transmit one byte
// =====================================

void SPI_Write(uint8_t data)
{
    // Transmit byte and discard received data
    (void)SPI_Transfer(data);
}


// =====================================
// Receive one byte
// =====================================

uint8_t SPI_Read(void)
{
    // Transmit dummy byte to generate clock
    return SPI_Transfer(0xFFU);
}


// =====================================
// Select SD card
// =====================================

void SPI_Select(void)
{
    // CS is active LOW
    SD_CS_LAT = 0;
}


// =====================================
// Deselect SD card
// =====================================

void SPI_Deselect(void)
{
    // CS is inactive HIGH
    SD_CS_LAT = 1;
}
