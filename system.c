#include "system.h"
#include "gpio.h"
#include "ph_sensor.h"
#include "uart.h"
#include "adc.h"
#include "soil_sensor.h"
#include "dht11.h"
#include "timer.h"
#include "datetime.h"
#include "spi.h"
#include "file_manager.h"
#include "logger.h"
#include "eeprom.h"
#include "calibration.h"

//Configuration bits
#pragma config FOSC = INTIO67
#pragma config PLLCFG = OFF
#pragma config WDTEN = OFF
#pragma config FCMEN = OFF
#pragma config IESO = OFF
#pragma config MCLRE = EXTMCLR
#pragma config LVP = OFF
#pragma config XINST = OFF
#pragma config PBADEN = OFF

// Private oscillator initialization function
static void OSCILLATOR_Init(void)
{
    // Disable software-controlled PLL
    OSCTUNEbits.PLLEN = 0;
    
    // Select 8 MHz internal oscillator
    OSCCONbits.IRCF = 0b110;
    
    // Select internal oscillator block
    OSCCONbits.SCS = 0b10;
    
    // Wait until the oscillator is stable. In simulator it is not working
    /*
    while (OSCCONbits.HFIOFS == 0)
    {
        // Wait
    }
    */

}

// Public system initialization function
void SYSTEM_Init(void)
{
    // Initialize system clock
    OSCILLATOR_Init();

    // Initialize hardware peripherals
    GPIO_Init();

    UART_Init();

    ADC_Init();

    SPI_Init();

    TIMER_Init();

    // Initialize sensor drivers
    PH_Init();

    SOIL_Init();

    DHT11_Init();

    // Initialize software clock
    DATETIME_Init();

    // Initialize storage modules
    FILE_Init();

    LOGGER_Init();

    // Initialize persistent memory
    EEPROM_Init();

    // Restore saved sensor calibration
    CALIBRATION_Init();
}
