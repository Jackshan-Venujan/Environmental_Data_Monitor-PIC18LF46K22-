#include "dht11.h"
#include "gpio.h"


// =====================================
// Initialize DHT11 sensor
// =====================================

void DHT11_Init(void)
{
    // Prepare output latch LOW
    DHT11_LAT = 0;

    // Release DATA line
    DHT11_TRIS = 1;
}


// =====================================
// Wait for expected DATA pin state
// =====================================

static bool DHT11_WaitForState(
    uint8_t expectedState)
{
    uint16_t timeout;

    timeout = DHT11_TIMEOUT_US;

    while (DHT11_PORT != expectedState)
    {
        if (timeout == 0U)
        {
            return false;
        }

        __delay_us(1);

        timeout--;
    }

    return true;
}


// =====================================
// Generate microcontroller start signal
// =====================================

static void DHT11_StartSignal(void)
{
    // Prepare LOW output
    DHT11_LAT = 0;

    // Configure DATA pin as output
    DHT11_TRIS = 0;

    // Hold DATA line LOW
    __delay_ms(DHT11_START_DELAY_MS);

    // Release DATA line
    DHT11_TRIS = 1;
}


// =====================================
// Check sensor response
// =====================================

static bool DHT11_CheckResponse(void)
{
    // Wait for released line to rise
    if (!DHT11_WaitForState(1U))
    {
        return false;
    }

    // Wait for sensor response LOW
    if (!DHT11_WaitForState(0U))
    {
        return false;
    }

    // Wait for response HIGH
    if (!DHT11_WaitForState(1U))
    {
        return false;
    }

    // Wait for beginning of first data bit
    if (!DHT11_WaitForState(0U))
    {
        return false;
    }

    return true;
}


// =====================================
// Read one byte from DHT11
// =====================================


static bool DHT11_ReadByte(uint8_t *value)
{
    uint8_t i;
    uint8_t bitValue;
    uint8_t receivedByte = 0;

    for (i = 0; i < 8U; i++)
    {
        // Wait for beginning of HIGH pulse
        if (!DHT11_WaitForState(1U))
        {
            return false;
        }

        // Wait before sampling DATA
        __delay_us(35);

        // Sample DATA immediately
        bitValue = DHT11_PORT;

        // Shift previously received bits
        receivedByte <<= 1;

        // Store received bit
        if (bitValue != 0U)
        {
            receivedByte |= 0x01U;
        }

        // Wait for next LOW pulse
        if (!DHT11_WaitForState(0U))
        {
            return false;
        }
    }

    *value = receivedByte;

    return true;
}

// =====================================
// Read complete DHT11 measurement
// =====================================

DHT11_Status_t DHT11_Read(DHT11_Data_t *data)
{
    uint8_t receivedData[5];
    uint8_t checksum;
    uint8_t i;

    float humidity;
    float temperature;

    // Validate output pointer
    if (data == 0)
    {
        return DHT11_INVALID_DATA;
    }

    // Request sensor measurement
    DHT11_StartSignal();

    // Check sensor response
    if (!DHT11_CheckResponse())
    {
        return DHT11_TIMEOUT;
    }

    // Receive all five bytes
    for (i = 0; i < 5U; i++)
    {
        if (!DHT11_ReadByte(&receivedData[i]))
        {
            return DHT11_TIMEOUT;
        }
    }

    // Calculate checksum
    checksum = (uint8_t)(
        receivedData[0] +
        receivedData[1] +
        receivedData[2] +
        receivedData[3]
    );

    // Validate checksum
    if (checksum != receivedData[4])
    {
        return DHT11_CHECKSUM_ERROR;
    }

    // Validate decimal fields
    if (receivedData[1] > 9U ||
        receivedData[3] > 9U)
    {
        return DHT11_INVALID_DATA;
    }

    // Calculate relative humidity
    humidity = (float)receivedData[0] +
               ((float)receivedData[1] / 10.0f);

    // Calculate temperature
    temperature = (float)receivedData[2] +
                  ((float)receivedData[3] / 10.0f);

    // Validate basic measurement range
    if (humidity < 0.0f ||
        humidity > 100.0f ||
        temperature < 0.0f ||
        temperature > 50.0f)
    {
        return DHT11_INVALID_DATA;
    }

    // Store validated measurements
    data->humidity = humidity;
    data->temperature = temperature;

    return DHT11_OK;
}
