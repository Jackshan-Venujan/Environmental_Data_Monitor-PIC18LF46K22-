
#ifndef DHT11_H
#define DHT11_H

#include "config.h"

// DHT11 communication configuration
#define DHT11_START_DELAY_MS    20U
#define DHT11_TIMEOUT_US        120U
#define DHT11_READ_INTERVAL_MS  2000U

// Sensor measurement structure
typedef struct
{
    float temperature;
    float humidity;

} DHT11_Data_t;


// Communication status
typedef enum
{
    DHT11_OK = 0,
    DHT11_TIMEOUT,
    DHT11_CHECKSUM_ERROR,
    DHT11_INVALID_DATA

} DHT11_Status_t;


// Initialization
void DHT11_Init(void);

// Read temperature and humidity
DHT11_Status_t DHT11_Read(DHT11_Data_t *data);

#endif
