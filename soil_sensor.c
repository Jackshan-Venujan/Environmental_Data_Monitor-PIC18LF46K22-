
#include "soil_sensor.h"
#include "adc.h"

// Private calibration variables
static uint16_t soilDryADC = SOIL_DEFAULT_DRY_ADC;
static uint16_t soilWetADC = SOIL_DEFAULT_WET_ADC;

static bool soilCalibrated = false;

// Private calibration point variables
static uint16_t capturedDryADC = 0;
static uint16_t capturedWetADC = 0;

static bool capturedDry = false;
static bool capturedWet = false;


// =====================================
// Initialize soil sensor driver
// =====================================

void SOIL_Init(void)
{
    soilDryADC = SOIL_DEFAULT_DRY_ADC;
    soilWetADC = SOIL_DEFAULT_WET_ADC;

    soilCalibrated = false;

    capturedDryADC = 0;
    capturedWetADC = 0;

    capturedDry = false;
    capturedWet = false;
}


// =====================================
// Read averaged ADC value
// =====================================

uint16_t SOIL_ReadRaw(void)
{
    return ADC_ReadAverage(
        ADC_CHANNEL_SOIL,
        SOIL_SAMPLE_COUNT
    );
}


// =====================================
// Read sensor output voltage
// =====================================

float SOIL_ReadVoltage(void)
{
    uint16_t rawValue;

    rawValue = SOIL_ReadRaw();

    return ADC_ToVoltage(rawValue);
}


// =====================================
// Convert ADC into moisture percentage
// =====================================

float SOIL_RawToPercent(uint16_t adcValue)
{
    float moisture;
    float adcDifference;

    adcDifference = (float)soilDryADC -
                    (float)soilWetADC;

    // Prevent division by zero
    if (adcDifference == 0.0f)
    {
        return 0.0f;
    }

    // Calculate moisture percentage
    moisture =
        (((float)soilDryADC - (float)adcValue)
         / adcDifference) * 100.0f;

    // Limit minimum percentage
    if (moisture < SOIL_MIN_PERCENT)
    {
        moisture = SOIL_MIN_PERCENT;
    }

    // Limit maximum percentage
    if (moisture > SOIL_MAX_PERCENT)
    {
        moisture = SOIL_MAX_PERCENT;
    }

    return moisture;
}


// =====================================
// Read calculated moisture percentage
// =====================================

float SOIL_Read(void)
{
    uint16_t rawValue;

    rawValue = SOIL_ReadRaw();

    return SOIL_RawToPercent(rawValue);
}


// =====================================
// Two-point calibration
// =====================================

bool SOIL_Calibrate(uint16_t dryADC,
                    uint16_t wetADC)
{
    uint16_t adcDifference;

    // Validate ADC range
    if (dryADC > ADC_MAX_VALUE ||
        wetADC > ADC_MAX_VALUE)
    {
        return false;
    }

    // Calculate absolute ADC difference
    if (dryADC >= wetADC)
    {
        adcDifference = dryADC - wetADC;
    }
    else
    {
        adcDifference = wetADC - dryADC;
    }

    // Reject insufficient difference
    if (adcDifference < SOIL_MIN_ADC_DIFF)
    {
        return false;
    }

    // Store valid calibration
    soilDryADC = dryADC;
    soilWetADC = wetADC;

    soilCalibrated = true;

    return true;
}


// =====================================
// Capture dry soil calibration point
// =====================================

void SOIL_CaptureDry(void)
{
    capturedDryADC = SOIL_ReadRaw();

    capturedDry = true;
}


// =====================================
// Capture wet soil calibration point
// =====================================

void SOIL_CaptureWet(void)
{
    capturedWetADC = SOIL_ReadRaw();

    capturedWet = true;
}


// =====================================
// Apply captured calibration points
// =====================================

bool SOIL_ApplyCalibration(void)
{
    // Check whether both points are captured
    if (!capturedDry || !capturedWet)
    {
        return false;
    }

    // Perform two-point calibration
    if (!SOIL_Calibrate(
            capturedDryADC,
            capturedWetADC))
    {
        return false;
    }

    // Reset capture flags after success
    capturedDry = false;
    capturedWet = false;

    return true;
}


// =====================================
// Calibration status
// =====================================

bool SOIL_IsCalibrated(void)
{
    return soilCalibrated;
}


// =====================================
// Get dry soil calibration value
// =====================================

uint16_t SOIL_GetDryADC(void)
{
    return soilDryADC;
}


// =====================================
// Get wet soil calibration value
// =====================================

uint16_t SOIL_GetWetADC(void)
{
    return soilWetADC;
}

bool SOIL_SetCalibration(
    uint16_t dryADC,
    uint16_t wetADC)
{
    uint16_t difference;

    // Validate ADC range
    if ((dryADC > ADC_MAX_VALUE) ||
        (wetADC > ADC_MAX_VALUE))
    {
        return false;
    }

    // Calculate absolute difference
    if (dryADC >= wetADC)
    {
        difference = dryADC - wetADC;
    }
    else
    {
        difference = wetADC - dryADC;
    }

    // Reject invalid calibration
    if (difference < 10U)
    {
        return false;
    }

    soilDryADC = dryADC;

    soilWetADC = wetADC;

    soilCalibrated = true;

    return true;
}
