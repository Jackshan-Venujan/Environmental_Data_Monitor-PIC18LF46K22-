#include "config.h"
#include "system.h"
#include "gpio.h"
#include "uart.h"
#include "adc.h"
#include "ph_sensor.h"
#include "soil_sensor.h"
#include "dht11.h"
#include "timer.h"
#include "datetime.h"
#include "spi.h"
#include "sd_card.h"
#include "file_manager.h"
#include "csv_logger.h"
#include "logger.h"
#include "calibration.h"

#include <stdio.h>

static bool systemError = false;
static uint32_t lastLEDTime = 0UL;

#if ENABLE_TEST_COMMANDS
// Temporary SD card sector test buffer
static uint8_t sdSectorBuffer[SD_SECTOR_SIZE];
#endif

// =====================================
// Check whether character is a digit
// =====================================

static bool IsDigit(char character)
{
    return (character >= '0' &&
            character <= '9');
}

// =====================================
// Convert decimal characters to integer
// =====================================

static uint16_t ParseDigits(
    const char *text,
    uint8_t count)
{
    uint16_t value = 0U;

    uint8_t i;

    for (i = 0; i < count; i++)
    {
        value = (value * 10U) +
                (uint16_t)(text[i] - '0');
    }

    return value;
}

// =====================================
// Parse date and time input
// =====================================

static bool ParseDateTime(
    const char *text,
    uint8_t length,
    DateTime_t *dateTime)
{
    uint8_t i;

    // Expected format:
    // YYYY-MM-DD HH:MM:SS

    if (length != 19U)
    {
        return false;
    }

    // Validate separators
    if (text[4] != '-' ||
        text[7] != '-' ||
        text[10] != ' ' ||
        text[13] != ':' ||
        text[16] != ':')
    {
        return false;
    }

    // Validate numeric characters
    for (i = 0; i < 19U; i++)
    {
        if (i == 4U ||
            i == 7U ||
            i == 10U ||
            i == 13U ||
            i == 16U)
        {
            continue;
        }

        if (!IsDigit(text[i]))
        {
            return false;
        }
    }

    // Extract date
    dateTime->year =
        ParseDigits(&text[0], 4U);

    dateTime->month =
        (uint8_t)ParseDigits(&text[5], 2U);

    dateTime->day =
        (uint8_t)ParseDigits(&text[8], 2U);

    // Extract time
    dateTime->hour =
        (uint8_t)ParseDigits(&text[11], 2U);

    dateTime->minute =
        (uint8_t)ParseDigits(&text[14], 2U);

    dateTime->second =
        (uint8_t)ParseDigits(&text[17], 2U);

    return true;
}

static void APP_PrintMenu(void)
{
    UART_WriteString(
        "\r\n"
        "================================\r\n"
        " ENVIRONMENTAL DATA MONITOR\r\n"
        " PIC18LF46K22\r\n"
        "================================\r\n"

        "\r\n--- SENSOR MONITORING ---\r\n"
        "M: Start monitoring\r\n"
        "S: Stop monitoring\r\n"

        "\r\n--- DATE AND TIME ---\r\n"
        "T: Set date and time\r\n"
        "G: Display date and time\r\n"

        "\r\n--- SENSOR CALIBRATION ---\r\n"
        "4: Capture pH 4\r\n"
        "7: Capture pH 7\r\n"
        "C: Apply pH calibration\r\n"
        "D: Capture dry soil\r\n"
        "W: Capture wet soil\r\n"
        "K: Apply soil calibration\r\n"
        "H: Calibration status\r\n"

        "\r\n--- EEPROM ---\r\n"
        "J: Save calibration\r\n"
        "O: Restore calibration\r\n"
        "Z: Clear saved calibration\r\n"

        "\r\n--- SD CARD ---\r\n"
        "I: Initialize SD card\r\n"
        "Q: SD card status\r\n"
        "F: Mount file system\r\n"
        "U: Unmount file system\r\n"

        "\r\n--- DATA LOGGING ---\r\n"
        "B: Begin logging\r\n"
        "E: End logging\r\n"
        "N: Logging status\r\n"

        "\r\n--- SYSTEM ---\r\n"
        "Y: Clear error indication\r\n"
        "?: Display menu\r\n");

#if ENABLE_TEST_COMMANDS

    UART_WriteString(
        "\r\n--- DEVELOPMENT TESTS ---\r\n"
        "P: SPI loopback test\r\n"
        "R: Read SD sector\r\n"
        "X: Create test file\r\n"
        "A: Append test file\r\n"
        "L: Read test file\r\n"
        "V: Test CSV record\r\n");

#endif

    UART_WriteString(
        "================================\r\n");
}

static void APP_UpdateLED(void)
{
    uint32_t interval;

    // Highest priority: system error
    if (systemError)
    {
        interval = LED_ERROR_INTERVAL_MS;
    }

    // Automatic logging active
    else if (LOGGER_IsRunning())
    {
        interval = LED_LOGGING_INTERVAL_MS;
    }

    // SD card mounted and ready
    else if (FILE_IsMounted())
    {
        LED_ON();

        return;
    }

    // System idle
    else
    {
        interval = LED_IDLE_INTERVAL_MS;
    }

    // Non-blocking LED control
    if (TIMER_HasElapsed(
            lastLEDTime,
            interval))
    {
        lastLEDTime = TIMER_GetMillis();

        LED_TOGGLE();
    }
}

static void APP_CheckLoggerError(void)
{
    if (!LOGGER_IsRunning())
    {
        if (LOGGER_GetLastResult() != FR_OK)
        {
            systemError = true;
        }
    }
}

void main(void)
{ 
    // Date and time variables
    DateTime_t newDateTime;

    // Formatted timestamp
    char timestamp[DATETIME_STRING_SIZE];

    // UART date and time input
    char dateTimeInput[DATETIME_STRING_SIZE];

    uint8_t dateTimeInputIndex = 0U;

    bool settingDateTime = false;

    bool dateTimeInputOverflow = false;

    // ADC measurements
    uint16_t phRaw;
    uint16_t soilRaw;

    // Voltage measurements
    uint16_t phMillivolts;
    uint16_t soilMillivolts;

    // pH measurements
    float phVoltage;
    float phValue;
    uint16_t phScaled;

    // Soil moisture measurements
    float soilPercent;
    uint16_t soilScaled;

    // DHT11 measurements
    DHT11_Data_t dhtData;
    DHT11_Status_t dhtStatus;

    uint16_t temperatureScaled;
    uint16_t humidityScaled;

    // UART command
    uint8_t command;

    // Monitoring control
    bool monitoring = true;
    bool loggerWasRunning = false;

    // Hardware timer reference
    uint32_t lastMonitorTime = 0UL;

    char buffer[80];

#if ENABLE_TEST_COMMANDS
    uint8_t spiReceived;
    uint16_t sdIndex;
    char fileReadBuffer[FILE_READ_BUFFER_SIZE];
    UINT fileBytesRead = 0U;
#endif
    
    // SD card variables
    SD_Status_t sdStatus;
    SD_CardType_t sdType;
    
    FRESULT fsResult;

    // Initialize complete system without accessing the SD card.
    SYSTEM_Init();
    lastMonitorTime = TIMER_GetMillis();
    lastLEDTime = lastMonitorTime;

    UART_WriteString("\r\nSystem initialized\r\n");
    APP_PrintMenu();

    // Main application loop
    while (1)
    {
        // Update software RTC continuously
        DATETIME_Update();

        // Execute automatic logging task
        LOGGER_Update();

        if (loggerWasRunning && !LOGGER_IsRunning())
        {
            APP_CheckLoggerError();
        }
        loggerWasRunning = LOGGER_IsRunning();

        APP_UpdateLED();

        // =====================================
        // 1. Process UART commands
        // =====================================

        if (UART_TryRead(&command))
        {
            // =================================
            // Handle date and time input mode
            // =================================

            if (settingDateTime)
            {
                // Cancel using ESC key
                if (command == 27U)
                {
                    settingDateTime = false;

                    UART_WriteString(
                        "\r\nDate and time setting cancelled\r\n");
                }

                // Enter key: process complete input
                else if (command == '\r' ||
                         command == '\n')
                {
                    // Ignore empty line endings
                    if (dateTimeInputIndex == 0U &&
                        !dateTimeInputOverflow)
                    {
                        continue;
                    }

                    dateTimeInput[dateTimeInputIndex] = '\0';

                    UART_WriteString("\r\n");

                    if (!dateTimeInputOverflow &&
                        ParseDateTime(
                            dateTimeInput,
                            dateTimeInputIndex,
                            &newDateTime))
                    {
                        if (DATETIME_Set(&newDateTime))
                        {
                            UART_WriteString(
                                "Date and time set successfully\r\n");

                            if (DATETIME_GetString(
                                    timestamp,
                                    sizeof(timestamp)))
                            {
                                UART_WriteString(timestamp);
                                UART_WriteString("\r\n");
                            }
                        }
                        else
                        {
                            UART_WriteString(
                                "Invalid date or time\r\n");
                        }
                    }
                    else
                    {
                        UART_WriteString(
                            "Invalid input format\r\n");
                    }

                    // Return to normal command mode
                    settingDateTime = false;
                }

                // Handle backspace
                else if (command == '\b' ||
                         command == 127U)
                {
                    if (!dateTimeInputOverflow &&
                        dateTimeInputIndex > 0U)
                    {
                        dateTimeInputIndex--;

                        // Terminal handles local backspace echo.
                    }
                }

                // Store printable input characters
                else if (command >= 32U &&
                         command <= 126U)
                {
                    if (dateTimeInputIndex <
                        DATETIME_STRING_SIZE - 1U)
                    {
                        dateTimeInput[dateTimeInputIndex] =
                            (char)command;

                        dateTimeInputIndex++;

                        // Use terminal local echo to avoid blocking UART reception.
                    }
                    else
                    {
                        dateTimeInputOverflow = true;
                    }
                }

                // Do not interpret input as normal commands
                continue;
            }

            // Normal UART command processing
            switch (command)
            {
                case 'S':
                case 's':

                    monitoring = false;

                    UART_WriteString(
                        "Monitoring stopped\r\n");

                    break;

                case 'M':
                case 'm':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    monitoring = true;

                    lastMonitorTime = TIMER_GetMillis();

                    UART_WriteString(
                        "Monitoring started\r\n");

                    break;

                // pH calibration commands
                case '4':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    monitoring = false;

                    PH_CapturePH4();

                    UART_WriteString(
                        "pH 4 voltage captured\r\n");

                    break;

                case '7':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    monitoring = false;

                    PH_CapturePH7();

                    UART_WriteString(
                        "pH 7 voltage captured\r\n");

                    break;

                case 'C':
                case 'c':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    if (PH_ApplyCalibration())
                    {
                        UART_WriteString(
                            "pH calibration successful\r\n");
                    }
                    else
                    {
                        UART_WriteString(
                            "pH calibration failed. "
                            "Check both points.\r\n");
                    }

                    break;

                // Soil calibration commands

                case 'D':
                case 'd':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    monitoring = false;

                    SOIL_CaptureDry();

                    UART_WriteString(
                        "Dry soil ADC captured\r\n");

                    break;

                case 'W':
                case 'w':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    monitoring = false;

                    SOIL_CaptureWet();

                    UART_WriteString(
                        "Wet soil ADC captured\r\n");

                    break;

                case 'K':
                case 'k':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    if (SOIL_ApplyCalibration())
                    {
                        UART_WriteString(
                            "Soil calibration successful\r\n");

                        snprintf(buffer, sizeof(buffer),
                            "Dry ADC: %u | Wet ADC: %u\r\n",
                            (unsigned int)SOIL_GetDryADC(),
                            (unsigned int)SOIL_GetWetADC());

                        UART_WriteString(buffer);
                    }
                    else
                    {
                        UART_WriteString(
                            "Soil calibration failed. "
                            "Check both points.\r\n");
                    }

                    break;

                case 'T':
                case 't':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }

                    monitoring = false;
                    settingDateTime = true;
                    dateTimeInputIndex = 0U;
                    dateTimeInputOverflow = false;
                    UART_WriteString(
                        "\r\nEnter date and time:\r\n"
                        "Format: YYYY-MM-DD HH:MM:SS\r\n"
                        "Year range: 2020-2030\r\n"
                        "Press ESC to cancel\r\n");
                    break;

                case 'G':
                case 'g':
                    if (DATETIME_GetString(timestamp, sizeof(timestamp)))
                    {
                        UART_WriteString("Current time: ");
                        UART_WriteString(timestamp);
                        UART_WriteString("\r\n");
                    }
                    else
                    {
                        UART_WriteString(
                            "Date and time not set. Use T command.\r\n");
                    }
                    break;

                // SPI communication test
#if ENABLE_TEST_COMMANDS
                case 'P':
                case 'p':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    // Stop sensor monitoring during test
                    monitoring = false;
                    
                    if (SD_IsInitialized())
                    {
                        UART_WriteString(
                            "Reset firmware and disconnect SD card "
                            "before loopback testing.\r\n");

                        break;
                    }

                    // Loopback requires SD module disconnected\n                    // and RC5 connected to RC4.\n                    // Configure slow SPI speed
                    SPI_SetSpeed(SPI_SPEED_SLOW);

                    // Keep SD card deselected
                    SPI_Deselect();

                    // Transmit test byte
                    spiReceived = SPI_Transfer(0xA5U);

                    // Display transmitted and received values
                    snprintf(buffer, sizeof(buffer),
                        "SPI TX: 0xA5 | RX: 0x%02X\r\n",
                        (unsigned int)spiReceived);

                    UART_WriteString(buffer);

                    if (spiReceived == 0xA5U)
                    {
                        UART_WriteString(
                            "SPI loopback test successful\r\n");
                    }
                    else
                    {
                        UART_WriteString(
                            "SPI loopback test failed\r\n");
                    }

                    break;
                    
                // =====================================
                // Initialize SD card
                // =====================================

#endif

                case 'I':
                case 'i':

                    monitoring = false;

                    UART_WriteString(
                        "Initializing SD card...\r\n");

                    if (FILE_IsMounted())
                    {
                        UART_WriteString(
                            "Unmount file system first using U\r\n");

                        break;
                    }

                    sdStatus = SD_Init();

                    if (sdStatus == SD_OK)
                    {
                        UART_WriteString(
                            "SD card initialization successful\r\n");

                        sdType = SD_GetCardType();

                        if (sdType == SD_TYPE_SDSC)
                        {
                            UART_WriteString(
                                "Card type: SDSC\r\n");
                        }
                        else if (sdType == SD_TYPE_SDHC_SDXC)
                        {
                            UART_WriteString(
                                "Card type: SDHC/SDXC\r\n");
                        }

                        UART_WriteString(
                            "SPI speed: 2 MHz\r\n");
                    }
                    else
                    {
                        systemError = true;

                        UART_WriteString(
                            "SD card initialization failed\r\n");

                        switch (sdStatus)
                        {
                            case SD_ERROR_CMD0:

                                UART_WriteString(
                                    "[ERROR] CMD0 failed\r\n");

                                break;

                            case SD_ERROR_CMD8:

                                UART_WriteString(
                                    "[ERROR] CMD8 failed\r\n");

                                break;

                            case SD_ERROR_ACMD41:

                                UART_WriteString(
                                    "[ERROR] ACMD41 failed\r\n");

                                break;

                            case SD_ERROR_CMD58:

                                UART_WriteString(
                                    "[ERROR] CMD58 failed\r\n");

                                break;

                            case SD_ERROR_CMD16:

                                UART_WriteString(
                                    "[ERROR] CMD16 failed\r\n");

                                break;

                            case SD_ERROR_TIMEOUT:

                                UART_WriteString(
                                    "[ERROR] Initialization timeout\r\n");

                                break;

                            default:

                                UART_WriteString(
                                    "[ERROR] Unknown SD error\r\n");

                                break;
                        }
                    }

                    break;


                // =====================================
                // Check SD card initialization status
                // =====================================

                case 'Q':
                case 'q':

                    if (SD_IsInitialized())
                    {
                        UART_WriteString(
                            "SD card: Initialized\r\n");
                    }
                    else
                    {
                        UART_WriteString(
                            "SD card: Not initialized\r\n");
                    }

                    break;
                    
                
                // =====================================
                // Read SD card sector 0
                // =====================================

#if ENABLE_TEST_COMMANDS
                case 'R':
                case 'r':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    monitoring = false;

                    if (!SD_IsInitialized())
                    {
                        UART_WriteString(
                            "SD card not initialized.\r\n"
                            "Use I command first.\r\n");

                        break;
                    }

                    UART_WriteString(
                        "Reading SD card sector 0...\r\n");

                    sdStatus = SD_ReadSector(
                        0UL,
                        sdSectorBuffer);

                    if (sdStatus == SD_OK)
                    {
                        UART_WriteString(
                            "Sector read successful\r\n");

                        UART_WriteString(
                            "Sector data (HEX):\r\n");

                        // Display all 512 bytes
                        for (sdIndex = 0U;
                             sdIndex < SD_SECTOR_SIZE;
                             sdIndex++)
                        {
                            // Display address at start of row
                            if ((sdIndex % 16U) == 0U)
                            {
                                snprintf(
                                    buffer,
                                    sizeof(buffer),
                                    "%04X: ",
                                    (unsigned int)sdIndex);

                                UART_WriteString(buffer);
                            }

                            // Display current byte
                            snprintf(
                                buffer,
                                sizeof(buffer),
                                "%02X ",
                                (unsigned int)
                                    sdSectorBuffer[sdIndex]);

                            UART_WriteString(buffer);

                            // Start new row after 16 bytes
                            if ((sdIndex % 16U) == 15U)
                            {
                                UART_WriteString("\r\n");
                            }
                        }

                        UART_WriteString(
                            "\r\nSector reading completed\r\n");
                    }
                    else
                    {
                        snprintf(
                            buffer,
                            sizeof(buffer),
                            "Sector read failed. Error: %u\r\n",
                            (unsigned int)sdStatus);

                        UART_WriteString(buffer);
                    }

                    break;
                    
                    
                // =====================================
                // Mount FAT file system
                // =====================================

#endif

                case 'F':
                case 'f':

                    monitoring = false;

                    fsResult = FILE_Mount();

                    if (fsResult == FR_OK)
                    {
                        systemError = false;
                        UART_WriteString(
                            "File system mounted successfully\r\n");
                    }
                    else
                    {
                        systemError = true;
                        snprintf(
                            buffer,
                            sizeof(buffer),
                            "Mount failed. Error: %u\r\n",
                            (unsigned int)fsResult);

                        UART_WriteString(buffer);
                    }

                    break;

                case 'U':
                case 'u':

                    monitoring = false;

                    LOGGER_Stop();

                    fsResult = FILE_Unmount();

                    if (fsResult == FR_OK)
                    {
                        UART_WriteString(
                            "File system unmounted\r\n");
                    }
                    else
                    {
                        systemError = true;
                        snprintf(
                            buffer,
                            sizeof(buffer),
                            "Unmount failed. Error: %u\r\n",
                            (unsigned int)fsResult);

                        UART_WriteString(buffer);
                    }

                    break;

#if ENABLE_TEST_COMMANDS
                case 'X':
                case 'x':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    monitoring = false;

                    UART_WriteString(
                        "Creating test file...\r\n");

                    fsResult = FILE_Write(
                        FILE_TEST_PATH,
                        "Environmental Data Monitor\r\n"
                        "PIC18LF46K22\r\n");

                    if (fsResult == FR_OK)
                    {
                        UART_WriteString(
                            "Test file written successfully\r\n");
                    }
                    else
                    {
                        snprintf(
                            buffer,
                            sizeof(buffer),
                            "Write failed. Error: %u\r\n",
                            (unsigned int)fsResult);

                        UART_WriteString(buffer);
                    }

                    break;

#endif

#if ENABLE_TEST_COMMANDS
                case 'A':
                case 'a':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    monitoring = false;

                    UART_WriteString(
                        "Appending data...\r\n");

                    fsResult = FILE_Append(
                        FILE_TEST_PATH,
                        "SD card append test successful\r\n");

                    if (fsResult == FR_OK)
                    {
                        UART_WriteString(
                            "Data appended successfully\r\n");
                    }
                    else
                    {
                        snprintf(
                            buffer,
                            sizeof(buffer),
                            "Append failed. Error: %u\r\n",
                            (unsigned int)fsResult);

                        UART_WriteString(buffer);
                    }

                    break;

#endif

#if ENABLE_TEST_COMMANDS
                case 'L':
                case 'l':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    monitoring = false;

                    fsResult = FILE_Read(
                        FILE_TEST_PATH,
                        fileReadBuffer,
                        sizeof(fileReadBuffer),
                        &fileBytesRead);

                    if (fsResult == FR_OK)
                    {
                        UART_WriteString(
                            "\r\n===== FILE CONTENT =====\r\n");

                        UART_WriteString(fileReadBuffer);

                        UART_WriteString(
                            "\r\n========================\r\n");

                        snprintf(
                            buffer,
                            sizeof(buffer),
                            "Bytes read: %u\r\n",
                            (unsigned int)fileBytesRead);

                        UART_WriteString(buffer);
                    }
                    else
                    {
                        snprintf(
                            buffer,
                            sizeof(buffer),
                            "Read failed. Error: %u\r\n",
                            (unsigned int)fsResult);

                        UART_WriteString(buffer);
                    }

                    break;

#endif

#if ENABLE_TEST_COMMANDS
                case 'V':
                case 'v':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop automatic logging first using E\r\n");

                        break;
                    }


                    monitoring = false;

                    fsResult = CSV_Append(
                        "2026-12-07 09:00:00",
                        "7.02",
                        "66.35",
                        "28.0",
                        "65.0");

                    if (fsResult == FR_OK)
                    {
                        UART_WriteString(
                            "CSV record saved successfully\r\n");
                    }
                    else
                    {
                        snprintf(
                            buffer,
                            sizeof(buffer),
                            "CSV error: %u\r\n",
                            (unsigned int)fsResult);

                        UART_WriteString(buffer);
                    }

                    break;

#endif

                case 'B':
                case 'b':

                    monitoring = false;

                    fsResult = LOGGER_Start();

                    if (fsResult == FR_OK)
                    {
                        systemError = false;
                        UART_WriteString(
                            "Automatic logging started\r\n");

                        UART_WriteString(
                            "Logging interval: 5 seconds\r\n");
                    }
                    else
                    {
                        systemError = true;
                        snprintf(
                            buffer,
                            sizeof(buffer),
                            "Logger start failed. Error: %u\r\n",
                            (unsigned int)fsResult);

                        UART_WriteString(buffer);
                    }

                    break;

                case 'E':
                case 'e':

                    LOGGER_Stop();

                    UART_WriteString(
                        "Automatic logging stopped\r\n");

                    break;

                case 'N':
                case 'n':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Logger status: RUNNING\r\n");
                    }
                    else
                    {
                        UART_WriteString(
                            "Logger status: STOPPED\r\n");
                    }

                    snprintf(
                        buffer,
                        sizeof(buffer),
                        "Records saved: %lu\r\n",
                        (unsigned long)LOGGER_GetRecordCount());

                    UART_WriteString(buffer);

                    snprintf(
                        buffer,
                        sizeof(buffer),
                        "Last storage result: %u\r\n",
                        (unsigned int)LOGGER_GetLastResult());

                    UART_WriteString(buffer);

                    break;

                case 'J':
                case 'j':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop logging first using E\r\n");

                        break;
                    }

                    monitoring = false;

                    if (CALIBRATION_Save())
                    {
                        UART_WriteString(
                            "Calibration saved to EEPROM\r\n");
                    }
                    else
                    {
                        systemError = true;
                        UART_WriteString(
                            "Calibration save failed\r\n");
                    }

                    break;

                case 'O':
                case 'o':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop logging first using E\r\n");

                        break;
                    }

                    monitoring = false;

                    if (CALIBRATION_Load())
                    {
                        UART_WriteString(
                            "Calibration restored\r\n");
                    }
                    else
                    {
                        systemError = true;
                        UART_WriteString(
                            "No valid calibration found "
                            "or restore failed\r\n");
                    }

                    break;

                case 'Z':
                case 'z':

                    if (LOGGER_IsRunning())
                    {
                        UART_WriteString(
                            "Stop logging first using E\r\n");

                        break;
                    }

                    monitoring = false;

                    if (CALIBRATION_Clear())
                    {
                        UART_WriteString(
                            "Saved calibration cleared\r\n");

                        UART_WriteString(
                            "Reset to use default calibration\r\n");
                    }
                    else
                    {
                        systemError = true;
                        UART_WriteString(
                            "Calibration clear failed\r\n");
                    }

                    break;

                case 'H':
                case 'h':

                    UART_WriteString(
                        "\r\n===== CALIBRATION STATUS =====\r\n");

                    if (PH_IsCalibrated())
                    {
                        UART_WriteString(
                            "pH: CALIBRATED\r\n");
                    }
                    else
                    {
                        UART_WriteString(
                            "pH: NOT CALIBRATED\r\n");
                    }

                    if (SOIL_IsCalibrated())
                    {
                        UART_WriteString(
                            "Soil: CALIBRATED\r\n");
                    }
                    else
                    {
                        UART_WriteString(
                            "Soil: NOT CALIBRATED\r\n");
                    }

                    snprintf(
                        buffer,
                        sizeof(buffer),
                        "Soil dry ADC: %u\r\n",
                        (unsigned int)SOIL_GetDryADC());

                    UART_WriteString(buffer);

                    snprintf(
                        buffer,
                        sizeof(buffer),
                        "Soil wet ADC: %u\r\n",
                        (unsigned int)SOIL_GetWetADC());

                    UART_WriteString(buffer);

                    UART_WriteString(
                        "==============================\r\n");

                    break;

                case 'Y':
                case 'y':

                    systemError = false;

                    UART_WriteString(
                        "Error indication cleared\r\n");

                    break;

                case '?':

                    APP_PrintMenu();

                    break;

                default:

                    break;
            }
        }

        // =====================================
        // 2. Continuous sensor monitoring
        // =====================================

        if (monitoring &&
            !LOGGER_IsRunning() &&
            TIMER_HasElapsed(lastMonitorTime, DHT11_READ_INTERVAL_MS))
        {
            lastMonitorTime = TIMER_GetMillis();

            // Get timestamp for current measurement
            if (DATETIME_GetString(timestamp, sizeof(timestamp)))
            {
                UART_WriteString("Timestamp: ");
                UART_WriteString(timestamp);
                UART_WriteString("\r\n");
            }
            else
            {
                UART_WriteString("Timestamp: Not set\r\n");
            }

            // Read pH sensor
            phRaw = PH_ReadRaw();

            phVoltage = ADC_ToVoltage(phRaw);

            phValue = PH_VoltageToPH(phVoltage);

            // Read soil moisture sensor
            soilRaw = SOIL_ReadRaw();

            soilPercent = SOIL_RawToPercent(soilRaw);

            // Read DHT11 sensor
            dhtStatus = DHT11_Read(&dhtData);

            // Convert voltages into millivolts
            phMillivolts = (uint16_t)
                (phVoltage * 1000.0f + 0.5f);

            soilMillivolts = (uint16_t)
                (ADC_ToVoltage(soilRaw)
                 * 1000.0f + 0.5f);

            snprintf(buffer, sizeof(buffer),
                "Uptime: %lu seconds\r\n",
                (unsigned long)TIMER_GetSeconds());
            UART_WriteString(buffer);

            // =================================
            // Display pH measurements
            // =================================

            snprintf(buffer, sizeof(buffer),
                "pH ADC: %u | Voltage: %u mV\r\n",
                (unsigned int)phRaw,
                (unsigned int)phMillivolts);

            UART_WriteString(buffer);

            if (!PH_IsCalibrated())
            {
                UART_WriteString(
                    "pH: Not calibrated\r\n");
            }
            else if (phValue >= PH_MIN_VALUE &&
                     phValue <= PH_MAX_VALUE)
            {
                phScaled = (uint16_t)
                    (phValue * 100.0f + 0.5f);

                snprintf(buffer, sizeof(buffer),
                    "pH: %u.%02u\r\n",
                    (unsigned int)(phScaled / 100U),
                    (unsigned int)(phScaled % 100U));

                UART_WriteString(buffer);
            }
            else
            {
                UART_WriteString(
                    "[ERROR] pH out of range\r\n");
            }

            // =================================
            // Display soil measurements
            // =================================

            snprintf(buffer, sizeof(buffer),
                "Soil ADC: %u | Voltage: %u mV\r\n",
                (unsigned int)soilRaw,
                (unsigned int)soilMillivolts);

            UART_WriteString(buffer);

            if (!SOIL_IsCalibrated())
            {
                UART_WriteString(
                    "Soil moisture: Not calibrated\r\n");
            }
            else
            {
                soilScaled = (uint16_t)
                    (soilPercent * 100.0f + 0.5f);

                snprintf(buffer, sizeof(buffer),
                    "Soil moisture: %u.%02u%%\r\n",
                    (unsigned int)(soilScaled / 100U),
                    (unsigned int)(soilScaled % 100U));

                UART_WriteString(buffer);
            }

            // =================================
            // Display DHT11 measurements
            // =================================

            if (dhtStatus == DHT11_OK)
            {
                temperatureScaled = (uint16_t)
                    (dhtData.temperature * 10.0f + 0.5f);

                humidityScaled = (uint16_t)
                    (dhtData.humidity * 10.0f + 0.5f);

                // Display temperature
                snprintf(buffer, sizeof(buffer),
                    "Temperature: %u.%u C\r\n",
                    (unsigned int)
                    (temperatureScaled / 10U),
                    (unsigned int)
                    (temperatureScaled % 10U));

                UART_WriteString(buffer);

                // Display relative humidity
                snprintf(buffer, sizeof(buffer),
                    "Humidity: %u.%u%% RH\r\n",
                    (unsigned int)
                    (humidityScaled / 10U),
                    (unsigned int)
                    (humidityScaled % 10U));

                UART_WriteString(buffer);
            }
            else if (dhtStatus == DHT11_TIMEOUT)
            {
                UART_WriteString(
                    "[ERROR] DHT11 timeout\r\n");
            }
            else if (dhtStatus ==
                     DHT11_CHECKSUM_ERROR)
            {
                UART_WriteString(
                    "[ERROR] DHT11 checksum failed\r\n");
            }
            else
            {
                UART_WriteString(
                    "[ERROR] DHT11 invalid data\r\n");
            }

            UART_WriteString(
                "--------------------\r\n");
        }

    }
}
