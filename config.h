#ifndef CONFIG_H
#define CONFIG_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

// System oscillator frequency
#define _XTAL_FREQ 8000000UL

// UART configuration
#define UART_BAUD_RATE 9600UL

// ADC configuration
#define ADC_MAX_VALUE 1023U
#define ADC_REF_VOLTAGE 3.3f

// Data logging configuration
#define LOG_INTERVAL_MS 5000UL

// Maximum time to wait for the SD card to return a read data block
#define SD_READ_TIMEOUT_MS      100UL

// Maximum time to wait for the SD card to complete a write operation
#define SD_WRITE_TIMEOUT_MS     1000UL

// Maximum number of attempts to receive an SD card command response
#define SD_RESPONSE_RETRIES     10U

#endif