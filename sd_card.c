#include "sd_card.h"
#include "spi.h"
#include "timer.h"
#include "config.h"


// =====================================
// Private SD card variables
// =====================================

static bool sdInitialized = false;

static SD_CardType_t sdCardType =
    SD_TYPE_UNKNOWN;


// =====================================
// Deselect SD card
// =====================================

static void SD_DeselectCard(void)
{
    SPI_Deselect();

    // Provide additional clock cycles
    SPI_Write(0xFFU);
}

// =====================================
// Wait until SD card becomes ready
// =====================================

static bool SD_WaitReady(uint32_t timeoutMs)
{
    uint32_t startTime;

    startTime = TIMER_GetMillis();

    do
    {
        if (SPI_Read() == 0xFFU)
        {
            return true;
        }

    } while (!TIMER_HasElapsed(
                 startTime,
                 timeoutMs));

    return false;
}


// =====================================
// Send SD card command
// =====================================

static uint8_t SD_SendCommand(
    uint8_t command,
    uint32_t argument,
    uint8_t crc)
{
    uint8_t response;
    uint8_t i;

    // End previous transaction
    SD_DeselectCard();

    // Start new transaction
    SPI_Select();

    // Wait until card is ready
    if (!SD_WaitReady(SD_WRITE_TIMEOUT_MS))
    {
        SD_DeselectCard();

        return SD_R1_NO_RESPONSE;
    }

    // Send command byte
    SPI_Write(0x40U | command);

    // Send 32-bit argument (MSB first)
    SPI_Write((uint8_t)(argument >> 24));
    SPI_Write((uint8_t)(argument >> 16));
    SPI_Write((uint8_t)(argument >> 8));
    SPI_Write((uint8_t)argument);

    // Send CRC and end bit
    SPI_Write(crc);

    // Wait for R1 response
    for (i = 0U;
         i < SD_RESPONSE_RETRIES;
         i++)
    {
        response = SPI_Read();

        // Valid R1 response has bit 7 = 0
        if ((response & 0x80U) == 0U)
        {
            return response;
        }
    }

    return SD_R1_NO_RESPONSE;
}


// =====================================
// Convert sector to command address
// =====================================


static bool SD_GetAddress(
    uint32_t sector,
    uint32_t *address)
{
    if (address == 0)
    {
        return false;
    }

    if (sdCardType == SD_TYPE_SDSC)
    {
        // Prevent 32-bit address overflow
        if (sector > (0xFFFFFFFFUL /
                      SD_SECTOR_SIZE))
        {
            return false;
        }

        // SDSC uses byte addressing
        *address = sector *
                   (uint32_t)SD_SECTOR_SIZE;
    }
    else if (sdCardType == SD_TYPE_SDHC_SDXC)
    {
        // SDHC/SDXC uses block addressing
        *address = sector;
    }
    else
    {
        return false;
    }

    return true;
}


/*
// =====================================
// Temporary simulator address test
// =====================================


void SD_AddressTest(void)
{
    volatile uint32_t sdscAddress = 0UL;
    volatile uint32_t sdhcAddress = 0UL;

    uint32_t address;

    SD_CardType_t previousType;

    // Save original card type
    previousType = sdCardType;

    // Test SDSC addressing
    sdCardType = SD_TYPE_SDSC;

    if (SD_GetAddress(100UL, &address))
    {
        sdscAddress = address;
    }

    // Test SDHC addressing
    sdCardType = SD_TYPE_SDHC_SDXC;

    if (SD_GetAddress(100UL, &address))
    {
        sdhcAddress = address;
    }

    // Restore original card type
    sdCardType = previousType;

    (void)sdscAddress;
    (void)sdhcAddress;
}
*/


// =====================================
// Handle initialization failure
// =====================================

static SD_Status_t SD_InitFailed(
    SD_Status_t status)
{
    SD_DeselectCard();

    sdInitialized = false;

    sdCardType = SD_TYPE_UNKNOWN;

    return status;
}

// =====================================
// Initialize SD card
// =====================================

SD_Status_t SD_Init(void)
{
    uint8_t i;
    uint8_t response;

    uint8_t r7[4];
    uint8_t ocr[4];

    uint32_t startTime;

    // Reset software status
    sdInitialized = false;

    sdCardType = SD_TYPE_UNKNOWN;

    // Use slow SPI speed
    SPI_SetSpeed(SPI_SPEED_SLOW);

    // Deselect card
    SPI_Deselect();

    // Allow power supply to stabilize
    __delay_ms(10);

    // Send at least 74 clock cycles
    // 10 bytes = 80 clock cycles
    for (i = 0U; i < 10U; i++)
    {
        SPI_Write(0xFFU);
    }


    // =================================
    // 1. CMD0 - Enter idle state
    // =================================

    startTime = TIMER_GetMillis();

    do
    {
        response = SD_SendCommand(
            SD_CMD0,
            0UL,
            0x95U);

        SD_DeselectCard();

        if (response == SD_R1_IDLE)
        {
            break;
        }

        if (TIMER_HasElapsed(
                startTime,
                SD_INIT_TIMEOUT_MS))
        {
            return SD_InitFailed(
                SD_ERROR_CMD0);
        }

        __delay_ms(1);

    } while (1);


    // =================================
    // 2. CMD8 - Check SD Version 2
    // =================================

    response = SD_SendCommand(
        SD_CMD8,
        0x000001AAUL,
        0x87U);

    if (response != SD_R1_IDLE)
    {
        return SD_InitFailed(
            SD_ERROR_CMD8);
    }

    // Read remaining R7 response bytes
    for (i = 0U; i < 4U; i++)
    {
        r7[i] = SPI_Read();
    }

    SD_DeselectCard();

    // Validate voltage and check pattern
    if ((r7[2] & 0x0FU) != 0x01U ||
        r7[3] != 0xAAU)
    {
        return SD_InitFailed(
            SD_ERROR_CMD8);
    }


    // =================================
    // 3. CMD55 + ACMD41
    // =================================

    startTime = TIMER_GetMillis();

    do
    {
        // Application command prefix
        response = SD_SendCommand(
            SD_CMD55,
            0UL,
            0x01U);

        SD_DeselectCard();

        if (response != SD_R1_IDLE &&
            response != SD_R1_READY)
        {
            return SD_InitFailed(
                SD_ERROR_ACMD41);
        }

        // Initialize high-capacity card
        response = SD_SendCommand(
            SD_ACMD41,
            0x40000000UL,
            0x01U);

        SD_DeselectCard();

        if (response == SD_R1_READY)
        {
            break;
        }

        if (response != SD_R1_IDLE)
        {
            return SD_InitFailed(
                SD_ERROR_ACMD41);
        }

        if (TIMER_HasElapsed(
                startTime,
                SD_INIT_TIMEOUT_MS))
        {
            return SD_InitFailed(
                SD_ERROR_TIMEOUT);
        }

        __delay_ms(1);

    } while (1);


    // =================================
    // 4. CMD58 - Read OCR
    // =================================

    response = SD_SendCommand(
        SD_CMD58,
        0UL,
        0x01U);

    if (response != SD_R1_READY)
    {
        return SD_InitFailed(
            SD_ERROR_CMD58);
    }

    // Read remaining OCR bytes
    for (i = 0U; i < 4U; i++)
    {
        ocr[i] = SPI_Read();
    }

    SD_DeselectCard();

    // Check power-up status (OCR bit 31)
    if ((ocr[0] & 0x80U) == 0U)
    {
        return SD_InitFailed(
            SD_ERROR_CMD58);
    }
    
    // Verify support for the 3.2V - 3.4V range
    if ((ocr[1] & 0x30U) == 0U)
    {
        return SD_InitFailed(
            SD_ERROR_CMD58);
    }

    // Check card capacity (OCR bit 30)
    if ((ocr[0] & 0x40U) != 0U)
    {
        sdCardType = SD_TYPE_SDHC_SDXC;
    }
    else
    {
        sdCardType = SD_TYPE_SDSC;
    }


    // =================================
    // 5. CMD16 - Set SDSC block size
    // =================================

    if (sdCardType == SD_TYPE_SDSC)
    {
        response = SD_SendCommand(
            SD_CMD16,
            (uint32_t)SD_SECTOR_SIZE,
            0x01U);

        SD_DeselectCard();

        if (response != SD_R1_READY)
        {
            return SD_InitFailed(
                SD_ERROR_CMD16);
        }
    }


    // =================================
    // 6. Switch to fast SPI speed
    // =================================

    SPI_SetSpeed(SPI_SPEED_FAST);

    sdInitialized = true;

    return SD_OK;
}


// =====================================
// Check initialization status
// =====================================

bool SD_IsInitialized(void)
{
    return sdInitialized;
}


// =====================================
// Get SD card type
// =====================================

SD_CardType_t SD_GetCardType(void)
{
    return sdCardType;
}


// =====================================
// Read one 512-byte sector
// =====================================

SD_Status_t SD_ReadSector(
    uint32_t sector,
    uint8_t *buffer)
{
    uint32_t address;
    uint32_t startTime;

    uint16_t i;

    uint8_t response;
    uint8_t token;


    // =================================
    // 1. Validate parameters
    // =================================

    if (!sdInitialized)
    {
        return SD_ERROR_NOT_INITIALIZED;
    }

    if (buffer == 0)
    {
        return SD_ERROR_INVALID_PARAMETER;
    }

    if (!SD_GetAddress(sector, &address))
    {
        return SD_ERROR_INVALID_PARAMETER;
    }


    // =================================
    // 2. Send CMD17
    // =================================

    response = SD_SendCommand(
        SD_CMD17,
        address,
        0x01U);

    if (response != SD_R1_READY)
    {
        SD_DeselectCard();

        return SD_ERROR_CMD17;
    }


    // =================================
    // 3. Wait for data start token
    // =================================

    startTime = TIMER_GetMillis();

    do
    {
        token = SPI_Read();

        if (token != 0xFFU)
        {
            break;
        }

    } while (!TIMER_HasElapsed(
                 startTime,
                 SD_READ_TIMEOUT_MS));

    if (token == 0xFFU)
    {
        SD_DeselectCard();

        return SD_ERROR_TIMEOUT;
    }

    if (token != SD_DATA_START_TOKEN)
    {
        SD_DeselectCard();

        return SD_ERROR_DATA_TOKEN;
    }


    // =================================
    // 4. Receive 512 data bytes
    // =================================

    for (i = 0U;
         i < SD_SECTOR_SIZE;
         i++)
    {
        buffer[i] = SPI_Read();
    }


    // =================================
    // 5. Receive CRC bytes
    // =================================

    // CRC validation is not implemented
    (void)SPI_Read();
    (void)SPI_Read();


    // =================================
    // 6. End transaction
    // =================================

    SD_DeselectCard();

    return SD_OK;
}

// =====================================
// Write one 512-byte sector
// =====================================

SD_Status_t SD_WriteSector(
    uint32_t sector,
    const uint8_t *buffer)
{
    uint32_t address;

    uint16_t i;

    uint8_t response;

    SD_Status_t status;


    // =================================
    // 1. Validate parameters
    // =================================

    if (!sdInitialized)
    {
        return SD_ERROR_NOT_INITIALIZED;
    }

    if (buffer == 0)
    {
        return SD_ERROR_INVALID_PARAMETER;
    }

    if (!SD_GetAddress(sector, &address))
    {
        return SD_ERROR_INVALID_PARAMETER;
    }


    // =================================
    // 2. Send CMD24
    // =================================

    response = SD_SendCommand(
        SD_CMD24,
        address,
        0x01U);

    if (response != SD_R1_READY)
    {
        SD_DeselectCard();

        return SD_ERROR_CMD24;
    }


    // =================================
    // 3. Send data start token
    // =================================

    SPI_Write(0xFFU);

    SPI_Write(SD_DATA_START_TOKEN);


    // =================================
    // 4. Transmit 512 data bytes
    // =================================

    for (i = 0U;
         i < SD_SECTOR_SIZE;
         i++)
    {
        SPI_Write(buffer[i]);
    }


    // =================================
    // 5. Transmit dummy CRC bytes
    // =================================

    SPI_Write(0xFFU);
    SPI_Write(0xFFU);


    // =================================
    // 6. Check data response
    // =================================

    response = SPI_Read();

    response &= SD_DATA_RESPONSE_MASK;

    if (response == SD_DATA_ACCEPTED)
    {
        status = SD_OK;
    }
    else if (response == SD_DATA_CRC_ERROR)
    {
        status = SD_ERROR_DATA_CRC;
    }
    else if (response == SD_DATA_WRITE_ERROR)
    {
        status = SD_ERROR_WRITE;
    }
    else
    {
        status = SD_ERROR_DATA_REJECTED;
    }


    // =================================
    // 7. Wait for programming completion
    // =================================

    if (!SD_WaitReady(SD_WRITE_TIMEOUT_MS))
    {
        SD_DeselectCard();

        // Card state is now uncertain
        sdInitialized = false;
        sdCardType = SD_TYPE_UNKNOWN;

        return SD_ERROR_BUSY_TIMEOUT;
    }


    // =================================
    // 8. End transaction
    // =================================

    SD_DeselectCard();

    return status;
}
