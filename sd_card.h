#ifndef SD_CARD_H
#define SD_CARD_H

#include "config.h"

// SD card sector size
#define SD_SECTOR_SIZE          512U

// Initialization timeout
#define SD_INIT_TIMEOUT_MS      2000UL

// Maximum response waiting bytes
#define SD_RESPONSE_RETRIES     10U

// Maximum time to wait for the SD card to complete a write operation (1 second)
#define SD_WRITE_TIMEOUT_MS     1000UL

// Maximum number of attempts to receive a valid response from the SD card
#define SD_RESPONSE_RETRIES     10U

// SD card commands
#define SD_CMD0                 0U
#define SD_CMD8                 8U
#define SD_CMD16                16U
#define SD_CMD17                17U
#define SD_CMD24                24U
#define SD_CMD55                55U
#define SD_CMD58                58U
#define SD_ACMD41               41U

// R1 response values
#define SD_R1_READY             0x00U
#define SD_R1_IDLE              0x01U
#define SD_R1_NO_RESPONSE       0xFFU

// =====================================
// Data tokens
// =====================================

#define SD_DATA_START_TOKEN     0xFEU

#define SD_DATA_ACCEPTED        0x05U

#define SD_DATA_CRC_ERROR       0x0BU

#define SD_DATA_WRITE_ERROR     0x0DU

#define SD_DATA_RESPONSE_MASK   0x1FU


// =====================================
// SD card types
// =====================================

typedef enum
{
    SD_TYPE_UNKNOWN = 0,
    SD_TYPE_SDSC,
    SD_TYPE_SDHC_SDXC

} SD_CardType_t;


// =====================================
// SD card operation status
// =====================================

typedef enum
{
    SD_OK = 0,

    SD_ERROR_CMD0,
    SD_ERROR_CMD8,
    SD_ERROR_ACMD41,
    SD_ERROR_CMD58,
    SD_ERROR_CMD16,
    SD_ERROR_TIMEOUT,

    SD_ERROR_NOT_INITIALIZED,
    SD_ERROR_INVALID_PARAMETER,
    SD_ERROR_CMD17,
    SD_ERROR_CMD24,
    SD_ERROR_DATA_TOKEN,
    SD_ERROR_DATA_REJECTED,
    SD_ERROR_BUSY_TIMEOUT,
    SD_ERROR_DATA_CRC,
    SD_ERROR_WRITE

} SD_Status_t;


// =====================================
// Public initialization functions
// =====================================

SD_Status_t SD_Init(void);

bool SD_IsInitialized(void);

SD_CardType_t SD_GetCardType(void);


// =====================================
// Public sector functions
// =====================================

SD_Status_t SD_ReadSector(
    uint32_t sector,
    uint8_t *buffer);

SD_Status_t SD_WriteSector(
    uint32_t sector,
    const uint8_t *buffer);

// Temporary simulator test
// SD_AddressTest();void SD_AddressTest(void);

#endif