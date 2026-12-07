
#include "ph_sensor.h"
#include "adc.h"

// Private calibration variables
static float phSlope = PH_DEFAULT_SLOPE;
static float phOffset = PH_DEFAULT_OFFSET;

static bool phCalibrated = false;


// NEW: Private calibration point variables
static float voltagePH4 = 0.0f;
static float voltagePH7 = 0.0f;

static bool capturedPH4 = false;
static bool capturedPH7 = false;


// =====================================
// Initialize pH sensor driver
// =====================================

void PH_Init(void)
{
    phSlope = PH_DEFAULT_SLOPE;
    phOffset = PH_DEFAULT_OFFSET;

    phCalibrated = false;

    // NEW: Reset calibration points
    voltagePH4 = 0.0f;
    voltagePH7 = 0.0f;

    capturedPH4 = false;
    capturedPH7 = false;
}


// =====================================
// Read averaged ADC value
// =====================================

uint16_t PH_ReadRaw(void)
{
    return ADC_ReadAverage(
        ADC_CHANNEL_PH,
        PH_SAMPLE_COUNT
    );
}


// =====================================
// Read sensor output voltage
// =====================================

float PH_ReadVoltage(void)
{
    uint16_t rawValue;

    rawValue = PH_ReadRaw();

    return ADC_ToVoltage(rawValue);
}


// =====================================
// Convert voltage into pH
// =====================================

float PH_VoltageToPH(float voltage)
{
    return (phSlope * voltage) + phOffset;
}


// =====================================
// Read calculated pH
// =====================================

float PH_Read(void)
{
    float voltage;

    voltage = PH_ReadVoltage();

    return PH_VoltageToPH(voltage);
}


// =====================================
// Two-point calibration
// =====================================

bool PH_Calibrate(float ph1, float voltage1,
                  float ph2, float voltage2)
{
    float voltageDifference;
    float newSlope;
    float newOffset;

    // Validate reference pH values
    if (ph1 < PH_MIN_VALUE ||
        ph1 > PH_MAX_VALUE ||
        ph2 < PH_MIN_VALUE ||
        ph2 > PH_MAX_VALUE)
    {
        return false;
    }

    // Reject identical pH references
    if (ph1 == ph2)
    {
        return false;
    }

    // Validate ADC input voltages
    if (voltage1 < 0.0f ||
        voltage1 > ADC_REF_VOLTAGE ||
        voltage2 < 0.0f ||
        voltage2 > ADC_REF_VOLTAGE)
    {
        return false;
    }

    voltageDifference = voltage2 - voltage1;

    // Prevent division by zero or
    // excessively small voltage difference
    if (voltageDifference > -0.01f &&
        voltageDifference < 0.01f)
    {
        return false;
    }

    // Calculate calibration slope
    newSlope = (ph2 - ph1) /
               voltageDifference;

    // Calculate calibration offset
    newOffset = ph1 - (newSlope * voltage1);

    // Store valid calibration
    phSlope = newSlope;
    phOffset = newOffset;

    phCalibrated = true;

    return true;
}


// =====================================
// NEW: Capture pH 4 calibration point
// =====================================

void PH_CapturePH4(void)
{
    voltagePH4 = PH_ReadVoltage();

    capturedPH4 = true;
}


// =====================================
// NEW: Capture pH 7 calibration point
// =====================================

void PH_CapturePH7(void)
{
    voltagePH7 = PH_ReadVoltage();

    capturedPH7 = true;
}


// =====================================
// NEW: Apply captured calibration points
// =====================================

bool PH_ApplyCalibration(void)
{
    // Check whether both points are captured
    if (!capturedPH4 || !capturedPH7)
    {
        return false;
    }

    // Perform two-point calibration
    if (!PH_Calibrate(
            4.0f, voltagePH4,
            7.0f, voltagePH7))
    {
        return false;
    }

    // Reset capture flags after success
    capturedPH4 = false;
    capturedPH7 = false;

    return true;
}


// =====================================
// Calibration status
// =====================================

bool PH_IsCalibrated(void)
{
    return phCalibrated;
}


// =====================================
// Get calibration slope
// =====================================

float PH_GetSlope(void)
{
    return phSlope;
}


// =====================================
// Get calibration offset
// =====================================

float PH_GetOffset(void)
{
    return phOffset;
}

bool PH_SetCalibration(
    float slope,
    float offset)
{
    // Reject unreasonable or invalid values
    if (!(slope >= -100.0f &&
          slope <= 100.0f))
    {
        return false;
    }

    if (!(offset >= -100.0f &&
          offset <= 100.0f))
    {
        return false;
    }

    // Reject zero or near-zero slope
    if ((slope > -0.01f) &&
        (slope < 0.01f))
    {
        return false;
    }

    phSlope = slope;

    phOffset = offset;

    phCalibrated = true;

    return true;
}
