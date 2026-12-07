#include "ff.h"
#include "diskio.h"

#include "sd_card.h"
#include "datetime.h"


// =====================================
// Physical drive configuration
// =====================================

// SD card is physical drive 0
#define SD_DRIVE_NUMBER     0U


// =====================================
// Get physical drive status
// =====================================

DSTATUS disk_status(BYTE pdrv)
{
    // Check drive number
    if (pdrv != SD_DRIVE_NUMBER)
    {
        return STA_NOINIT;
    }

    // Check SD card initialization
    if (!SD_IsInitialized())
    {
        return STA_NOINIT;
    }

    return 0U;
}


// =====================================
// Initialize physical drive
// =====================================

DSTATUS disk_initialize(BYTE pdrv)
{
    SD_Status_t status;

    // Check drive number
    if (pdrv != SD_DRIVE_NUMBER)
    {
        return STA_NOINIT;
    }

    // Avoid unnecessary initialization
    if (SD_IsInitialized())
    {
        return 0U;
    }

    // Initialize SD card
    status = SD_Init();

    if (status != SD_OK)
    {
        return STA_NOINIT;
    }

    return 0U;
}


// =====================================
// Read physical sectors
// =====================================

DRESULT disk_read(
    BYTE pdrv,
    BYTE *buff,
    LBA_t sector,
    UINT count)
{
    SD_Status_t status;

    // Validate parameters
    if ((pdrv != SD_DRIVE_NUMBER) ||
        (buff == 0) ||
        (count == 0U))
    {
        return RES_PARERR;
    }

    // Check sector address overflow
    if ((uint32_t)(count - 1U) >
        (0xFFFFFFFFUL - (uint32_t)sector))
    {
        return RES_PARERR;
    }

    // Check initialization
    if (!SD_IsInitialized())
    {
        return RES_NOTRDY;
    }

    // Read requested sectors
    while (count > 0U)
    {
        status = SD_ReadSector(
            (uint32_t)sector,
            buff);

        if (status != SD_OK)
        {
            return RES_ERROR;
        }

        count--;

        if (count > 0U)
        {
            sector++;

            buff += SD_SECTOR_SIZE;
        }
    }

    return RES_OK;
}


// =====================================
// Write physical sectors
// =====================================

#if FF_FS_READONLY == 0

DRESULT disk_write(
    BYTE pdrv,
    const BYTE *buff,
    LBA_t sector,
    UINT count)
{
    SD_Status_t status;

    // Validate parameters
    if ((pdrv != SD_DRIVE_NUMBER) ||
        (buff == 0) ||
        (count == 0U))
    {
        return RES_PARERR;
    }

    // Check sector address overflow
    if ((uint32_t)(count - 1U) >
        (0xFFFFFFFFUL - (uint32_t)sector))
    {
        return RES_PARERR;
    }

    // Check initialization
    if (!SD_IsInitialized())
    {
        return RES_NOTRDY;
    }

    // Write requested sectors
    while (count > 0U)
    {
        status = SD_WriteSector(
            (uint32_t)sector,
            buff);

        if (status != SD_OK)
        {
            return RES_ERROR;
        }

        count--;

        if (count > 0U)
        {
            sector++;

            buff += SD_SECTOR_SIZE;
        }
    }

    return RES_OK;
}

#endif


// =====================================
// Physical drive control
// =====================================

DRESULT disk_ioctl(
    BYTE pdrv,
    BYTE cmd,
    void *buff)
{
    // Check drive number
    if (pdrv != SD_DRIVE_NUMBER)
    {
        return RES_PARERR;
    }

    // Check initialization
    if (!SD_IsInitialized())
    {
        return RES_NOTRDY;
    }

    switch (cmd)
    {
        // All sector writes are synchronous
        case CTRL_SYNC:

            return RES_OK;


        // Return sector size in bytes
        case GET_SECTOR_SIZE:

            if (buff == 0)
            {
                return RES_PARERR;
            }

            *(WORD *)buff = SD_SECTOR_SIZE;

            return RES_OK;


        // Actual erase block size unknown
        case GET_BLOCK_SIZE:

            if (buff == 0)
            {
                return RES_PARERR;
            }

            *(DWORD *)buff = 1UL;

            return RES_OK;


        // Card capacity not implemented
        case GET_SECTOR_COUNT:

            return RES_PARERR;


        // Unsupported command
        default:

            return RES_PARERR;
    }
}


// =====================================
// Get FAT file system timestamp
// =====================================

#if FF_FS_NORTC == 0

DWORD get_fattime(void)
{
    DateTime_t dateTime;

    // Get current system date and time
    DATETIME_Get(&dateTime);

    // Use fallback timestamp if not set
    if (!DATETIME_IsSet())
    {
        dateTime.year = DATETIME_MIN_YEAR;
        dateTime.month = 1U;
        dateTime.day = 1U;

        dateTime.hour = 0U;
        dateTime.minute = 0U;
        dateTime.second = 0U;
    }

    // Convert date/time into FAT format
    return
        ((DWORD)(dateTime.year - 1980U) << 25) |
        ((DWORD)dateTime.month << 21) |
        ((DWORD)dateTime.day << 16) |
        ((DWORD)dateTime.hour << 11) |
        ((DWORD)dateTime.minute << 5) |
        ((DWORD)dateTime.second / 2U);
}

#endif
