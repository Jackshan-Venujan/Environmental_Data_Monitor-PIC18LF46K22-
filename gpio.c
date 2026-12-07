#include "gpio.h"

void GPIO_Init(void)
{
    // =================================
    // 1 Configure analog/digital modes
    // =================================
    ANSELA = 0x00;
    ANSELB = 0x00;
    ANSELC = 0x00;
    ANSELD = 0x00;
    ANSELE = 0x00;
    
    // Enable analog inputs
    ANSELAbits.ANSA0 = 1;      // pH meter
    ANSELAbits.ANSA1 = 1;      // Soil moisture
    
    // =================================
    // 2 Initialize output latches
    // =================================
    DHT11_LAT = 0;
    
    SD_CS_LAT = 1;          // Deselect SD card
    LED_LAT = 0;            // Initial LED level
        
    LATCbits.LATC3 = 0;    // SPI clock
    LATCbits.LATC5 = 0;    // SPI MOSI
    
    // =================================
    // 3. Configure pin directions
    // =================================
    
    // Analog sensor inputs
    TRISAbits.TRISA0 = 1;
    TRISAbits.TRISA1 = 1;
    
    // DHT11
    DHT11_TRIS = 1;
    
    // UART
    TRISCbits.TRISC6 = 1;
    TRISCbits.TRISC7 = 1;
    
    // SPI
    TRISCbits.TRISC3 = 0;   // SCK
    TRISCbits.TRISC4 = 1;   // MISO
    TRISCbits.TRISC5 = 0;    // MOSI
            
    // SD card chip select
    SD_CS_TRIS = 0;
    
    // Status LED
    LED_TRIS = 0;
                
}