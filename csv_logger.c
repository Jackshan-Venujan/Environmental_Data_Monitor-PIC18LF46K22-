#include "csv_logger.h"
#include "file_manager.h"

#include <stdio.h>

// =====================================
// Create CSV file with header
// =====================================

FRESULT CSV_Create(void)
{
    FRESULT result;

    char firstByte[2];

    UINT bytesRead = 0U;

    if (!FILE_IsMounted())
    {
        return FR_NOT_READY;
    }

    // Check whether file already exists
    result = FILE_Read(
        CSV_FILE_PATH,
        firstByte,
        sizeof(firstByte),
        &bytesRead);

    // Create file if it does not exist
    if (result == FR_NO_FILE)
    {
        return FILE_Append(
            CSV_FILE_PATH,
            CSV_HEADER);
    }

    if (result != FR_OK)
    {
        return result;
    }

    // Add header if existing file is empty
    if (bytesRead == 0U)
    {
        return FILE_Append(
            CSV_FILE_PATH,
            CSV_HEADER);
    }

    // Existing non-empty file
    return FR_OK;
}

// =====================================
// Append sensor measurements
// =====================================

FRESULT CSV_Append(
    const char *timestamp,
    const char *ph,
    const char *soil,
    const char *temperature,
    const char *humidity)
{
    FRESULT result;

    char csvBuffer[CSV_BUFFER_SIZE];

    int length;

    if ((timestamp == 0) ||
        (ph == 0) ||
        (soil == 0) ||
        (temperature == 0) ||
        (humidity == 0))
    {
        return FR_INVALID_PARAMETER;
    }

    // Prepare CSV record
    length = snprintf(
        csvBuffer,
        sizeof(csvBuffer),
        "%s,%s,%s,%s,%s\r\n",
        timestamp,
        ph,
        soil,
        temperature,
        humidity);

    // Check buffer overflow
    if ((length < 0) ||
        (length >= (int)sizeof(csvBuffer)))
    {
        return FR_INVALID_PARAMETER;
    }

    // Ensure CSV file exists
    result = CSV_Create();

    if (result != FR_OK)
    {
        return result;
    }

    // Append new record
    return FILE_Append(
        CSV_FILE_PATH,
        csvBuffer);
}
