#include "logger.h"

#include "ph_sensor.h"
#include "soil_sensor.h"
#include "dht11.h"

#include "timer.h"
#include "datetime.h"

#include "file_manager.h"
#include "csv_logger.h"

#include "uart.h"

#include <stdio.h>


// =====================================
// Private logger variables
// =====================================

static bool loggingEnabled = false;

static uint32_t lastLogTime = 0UL;

static uint32_t recordCount = 0UL;

static FRESULT lastResult = FR_OK;


// =====================================
// Private float formatting function
// =====================================

static void LOGGER_FormatValue(
    float value,
    char *buffer,
    uint8_t bufferSize)
{
    uint32_t scaledValue;

    unsigned int integerPart;

    unsigned int decimalPart;

    // Sensor values are non-negative
    if (value < 0.0f)
    {
        value = 0.0f;
    }

    // Convert to two decimal places
    scaledValue =
        (uint32_t)((value * 100.0f) + 0.5f);

    integerPart =
        (unsigned int)(scaledValue / 100UL);

    decimalPart =
        (unsigned int)(scaledValue % 100UL);

    snprintf(
        buffer,
        bufferSize,
        "%u.%02u",
        integerPart,
        decimalPart);
}


// =====================================
// Initialize logger
// =====================================

void LOGGER_Init(void)
{
    loggingEnabled = false;

    lastLogTime = 0UL;

    recordCount = 0UL;

    lastResult = FR_OK;
}


// =====================================
// Start automatic logging
// =====================================

FRESULT LOGGER_Start(void)
{
    if (loggingEnabled)
    {
        return FR_OK;
    }

    // Check date and time
    if (!DATETIME_IsSet())
    {
        lastResult = FR_INVALID_PARAMETER;

        UART_WriteString(
            "Set date and time first\r\n");

        return lastResult;
    }

#if REQUIRE_CALIBRATION

    if (!PH_IsCalibrated())
    {
        lastResult = FR_INVALID_PARAMETER;

        UART_WriteString(
            "Calibrate pH sensor first\r\n");

        return lastResult;
    }

    if (!SOIL_IsCalibrated())
    {
        lastResult = FR_INVALID_PARAMETER;

        UART_WriteString(
            "Calibrate soil sensor first\r\n");

        return lastResult;
    }

#endif

    // Check file system
    if (!FILE_IsMounted())
    {
        lastResult = FR_NOT_READY;

        return lastResult;
    }

    // Create CSV file if required
    lastResult = CSV_Create();

    if (lastResult != FR_OK)
    {
        return lastResult;
    }

    // Reset session record count
    recordCount = 0UL;

    // Schedule first measurement
    lastLogTime = TIMER_GetMillis();

    loggingEnabled = true;

    return FR_OK;
}


// =====================================
// Stop automatic logging
// =====================================

void LOGGER_Stop(void)
{
    loggingEnabled = false;
}


// =====================================
// Get logging status
// =====================================

bool LOGGER_IsRunning(void)
{
    return loggingEnabled;
}


// =====================================
// Get successful record count
// =====================================

uint32_t LOGGER_GetRecordCount(void)
{
    return recordCount;
}


// =====================================
// Get last file operation result
// =====================================

FRESULT LOGGER_GetLastResult(void)
{
    return lastResult;
}


// =====================================
// Periodic data logging task
// =====================================

void LOGGER_Update(void)
{
    float phValue;

    float soilMoisture;

    DHT11_Data_t dhtData;

    DHT11_Status_t dhtStatus;

    char timestamp[DATETIME_STRING_SIZE];

    char phString[12];

    char soilString[12];

    char temperatureString[8];

    char humidityString[8];

    char message[64];


    // Check whether logging is enabled
    if (!loggingEnabled)
    {
        return;
    }

    // Check logging interval
    if (!TIMER_HasElapsed(
            lastLogTime,
            LOG_INTERVAL_MS))
    {
        return;
    }

    // Update last logging time
    lastLogTime = TIMER_GetMillis();


    // Check file system status
    if (!FILE_IsMounted())
    {
        lastResult = FR_NOT_READY;

        LOGGER_Stop();

        UART_WriteString(
            "Logging stopped: SD not ready\r\n");

        return;
    }


    // Get current timestamp
    DATETIME_Update();

    if (!DATETIME_GetString(timestamp, sizeof(timestamp)))
    {
        lastResult = FR_INVALID_PARAMETER;
        LOGGER_Stop();
        UART_WriteString("Logging stopped: date and time unavailable\r\n");
        return;
    }


    // Read pH sensor
    phValue = PH_Read();


    // Read soil moisture sensor
    soilMoisture = SOIL_Read();


    // Read DHT11 sensor
    dhtStatus = DHT11_Read(&dhtData);


    // Convert pH to string
    LOGGER_FormatValue(
        phValue,
        phString,
        sizeof(phString));


    // Convert soil moisture to string
    LOGGER_FormatValue(
        soilMoisture,
        soilString,
        sizeof(soilString));


    // Convert DHT11 measurements
    if (dhtStatus == DHT11_OK)
    {
        LOGGER_FormatValue(
            dhtData.temperature,
            temperatureString,
            sizeof(temperatureString));

        LOGGER_FormatValue(
            dhtData.humidity,
            humidityString,
            sizeof(humidityString));
    }
    else
    {
        // Store invalid readings as NA
        snprintf(
            temperatureString,
            sizeof(temperatureString),
            "NA");

        snprintf(
            humidityString,
            sizeof(humidityString),
            "NA");

        UART_WriteString(
            "Warning: DHT11 read failed\r\n");
    }


    // Save measurements into CSV file
    lastResult = CSV_Append(
        timestamp,
        phString,
        soilString,
        temperatureString,
        humidityString);


    // Check storage result
    if (lastResult != FR_OK)
    {
        LOGGER_Stop();

        snprintf(
            message,
            sizeof(message),
            "Logging stopped. CSV error: %u\r\n",
            (unsigned int)lastResult);

        UART_WriteString(message);

        return;
    }


    // Increment successful record count
    recordCount++;


    // Display successful logging message
    snprintf(
        message,
        sizeof(message),
        "Record %lu saved\r\n",
        (unsigned long)recordCount);

    UART_WriteString(message);
}
