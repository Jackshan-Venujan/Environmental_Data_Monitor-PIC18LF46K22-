#ifndef GPIO_H
#define GPIO_H

#include "config.h"

// GPIO initialization
void GPIO_Init(void);

// DHT11 pin control
#define DHT11_TRIS TRISBbits.TRISB0
#define DHT11_LAT LATBbits.LATB0
#define DHT11_PORT PORTBbits.RB0

// SD card chip select
#define SD_CS_TRIS TRISDbits.TRISD0
#define SD_CS_LAT LATDbits.LATD0

// Status LED
#define LED_TRIS TRISDbits.TRISD1
#define LED_LAT LATDbits.LATD1

// =====================================
// Status LED control
// =====================================

#define LED_ON()     (LATDbits.LATD1 = 1)

#define LED_OFF()    (LATDbits.LATD1 = 0)

#define LED_TOGGLE() (LATDbits.LATD1 ^= 1)

#endif