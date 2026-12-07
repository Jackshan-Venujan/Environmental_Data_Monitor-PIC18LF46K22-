#include "calibration.h"

#include "eeprom.h"
#include "ph_sensor.h"
#include "soil_sensor.h"

#include <stddef.h>
#include <string.h>


// =====================================
// Calibration data structure
// =====================================

typedef struct
{
    uint16_t magic;

    uint8_t version;

    uint8_t flags;

    float phSlope;

    float phOffset;

    uint16_t soilDryADC;

    uint16_t soilWetADC;

    uint16_t checksum;

} CalibrationData_t;


// Ensure record fits reserved EEPROM area
typedef char CalibrationSizeCheck[
    (sizeof(CalibrationData_t) <= 32U)
    ? 1 : -1];


// =====================================
// Calculate CRC-16 checksum
// =====================================

static uint16_t CALIBRATION_Checksum(
    const CalibrationData_t *data)
{
    const uint8_t *bytes;

    uint16_t crc = 0xFFFFU;

    uint16_t length;

    uint16_t i;

    uint8_t bit;

    bytes = (const uint8_t *)data;

    length = (uint16_t)offsetof(
        CalibrationData_t,
        checksum);

    for (i = 0U; i < length; i++)
    {
        crc ^= ((uint16_t)bytes[i] << 8);

        for (bit = 0U; bit < 8U; bit++)
        {
            if ((crc & 0x8000U) != 0U)
            {
                crc = (uint16_t)(
                    (crc << 1) ^ 0x1021U);
            }
            else
            {
                crc = (uint16_t)(crc << 1);
            }
        }
    }

    return crc;
}


// =====================================
// Initialize calibration module
// =====================================

void CALIBRATION_Init(void)
{
    (void)CALIBRATION_Load();
}


// =====================================
// Save calibration into EEPROM
// =====================================

bool CALIBRATION_Save(void)
{
    CalibrationData_t data;

    CalibrationData_t previousData;

    // Initialize all bytes
    memset(&data, 0, sizeof(data));

    data.magic = CAL_MAGIC_NUMBER;

    data.version = CAL_VERSION;

    data.flags = 0U;


    // Obtain pH calibration
    if (PH_IsCalibrated())
    {
        data.flags |= CAL_FLAG_PH;

        data.phSlope = PH_GetSlope();

        data.phOffset = PH_GetOffset();
    }


    // Obtain soil calibration
    if (SOIL_IsCalibrated())
    {
        data.flags |= CAL_FLAG_SOIL;

        data.soilDryADC = SOIL_GetDryADC();

        data.soilWetADC = SOIL_GetWetADC();
    }


    // At least one sensor must be calibrated
    if (data.flags == 0U)
    {
        return false;
    }


    // Calculate checksum
    data.checksum =
        CALIBRATION_Checksum(&data);


    // Skip save if record is unchanged
    if (EEPROM_ReadBlock(
            CAL_EEPROM_ADDRESS,
            (uint8_t *)&previousData,
            sizeof(previousData)))
    {
        if (memcmp(
                &data,
                &previousData,
                sizeof(data)) == 0)
        {
            return true;
        }
    }


    // Invalidate old record before updating
    if (!EEPROM_WriteByte(
            CAL_EEPROM_ADDRESS,
            0U))
    {
        return false;
    }


    // Write remaining record bytes
    if (!EEPROM_WriteBlock(
            CAL_EEPROM_ADDRESS + 1U,
            ((const uint8_t *)&data) + 1U,
            sizeof(data) - 1U))
    {
        return false;
    }


    // Commit record by restoring first byte
    return EEPROM_WriteByte(
        CAL_EEPROM_ADDRESS,
        ((const uint8_t *)&data)[0]);
}


// =====================================
// Restore calibration from EEPROM
// =====================================

bool CALIBRATION_Load(void)
{
    CalibrationData_t data;

    bool restored = false;

    // Read saved record
    if (!EEPROM_ReadBlock(
            CAL_EEPROM_ADDRESS,
            (uint8_t *)&data,
            sizeof(data)))
    {
        return false;
    }


    // Validate magic number
    if (data.magic != CAL_MAGIC_NUMBER)
    {
        return false;
    }


    // Validate version
    if (data.version != CAL_VERSION)
    {
        return false;
    }


    // Validate calibration flags
    if ((data.flags == 0U) ||
        ((data.flags & 0xFCU) != 0U))
    {
        return false;
    }


    // Validate checksum
    if (data.checksum !=
        CALIBRATION_Checksum(&data))
    {
        return false;
    }


    // Restore pH calibration
    if ((data.flags & CAL_FLAG_PH) != 0U)
    {
        if (!PH_SetCalibration(
                data.phSlope,
                data.phOffset))
        {
            return false;
        }

        restored = true;
    }


    // Restore soil calibration
    if ((data.flags & CAL_FLAG_SOIL) != 0U)
    {
        if (!SOIL_SetCalibration(
                data.soilDryADC,
                data.soilWetADC))
        {
            return false;
        }

        restored = true;
    }

    return restored;
}


// =====================================
// Clear saved calibration
// =====================================

bool CALIBRATION_Clear(void)
{
    // Invalidate saved record
    return EEPROM_WriteByte(
        CAL_EEPROM_ADDRESS,
        0U);
}
