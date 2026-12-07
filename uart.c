#include "uart.h"

// Calculate the baud rate generator value
#define UART_BRG_VALUE \
    (((_XTAL_FREQ + (2UL * UART_BAUD_RATE))/ \
    (4UL * UART_BAUD_RATE)) - 1UL)

// ========================================
// UART initialization
// ========================================

void UART_Init(void)
{
    // Disable serial port during configuration
    RCSTA1bits.SPEN = 0;
    
    // Clear control registers
    TXSTA1 = 0x00;
    RCSTA1 = 0x00;
    BAUDCON1 = 0x00;
    
    // Configure asynchronous mode
    TXSTA1bits.SYNC = 0;
    
    // COnfigure baud rate generator
    TXSTA1bits.BRGH = 1;
    BAUDCON1bits.BRG16 = 1;
    
    // Load baud rate registers
    SPBRGH1 = (uint8_t)(UART_BRG_VALUE >> 8);
    SPBRG1 = (uint8_t)(UART_BRG_VALUE & 0xFF);
    
    // DISABLE UART interrupts (polling mode)
    PIE1bits.TX1IE = 0;
    PIE1bits.RC1IE = 0;
    
    // Enable serial port
    RCSTA1bits.SPEN = 1;
    
    // Enable transmitter
    TXSTA1bits.TXEN = 1;
    
    // Enable continuous reception
    RCSTA1bits.CREN = 1;
}

// =====================================
// UART transmitter status
// =====================================

bool UART_IsTxReady(void)
{
    return (PIR1bits.TX1IF != 0);
}

// =====================================
// UART receiver status
// =====================================

bool UART_IsRxReady(void)
{
    return (PIR1bits.RC1IF != 0);
}

// =====================================
// Transmit a single byte
// =====================================
void UART_Write(uint8_t data)
{
    // Wait until transmit register is ready
    while (!UART_IsTxReady())
    {
    }
    
    // Load data into transmit register
    TXREG1 = data;
}

// =====================================
// Transmit a string
// =====================================

void UART_WriteString(const char *str)
{
    while (*str != '\0')
    {
        UART_Write((uint8_t)*str);
        str++;
    }
}

// =====================================
// Non-blocking UART reception
// =====================================

bool UART_TryRead(uint8_t *data)
{
    // Recover from receiver overrun error
    if (RCSTA1bits.OERR == 0)
    {
        RCSTA1bits.CREN = 0;
        RCSTA1bits.CREN = 1;
        
        return false;
    }
    
    // Check whether data is available
    if (!UART_IsRxReady())
    {
        return false;
    }
    
    // Check for framing error
    if (RCSTA1bits.FERR)
    {
        // Read and discard invalid byte
        (void)RCREG1;
        return false;
        
    }
    
    // Read valid received byte
    *data = RCREG1;
    return true;
}

// =====================================
// Blocking UART reception
// =====================================

uint8_t UART_READ(void)
{
    uint8_t data;
    
    while (!UART_TryRead(&data))
    {
    }
    
    return data;
}