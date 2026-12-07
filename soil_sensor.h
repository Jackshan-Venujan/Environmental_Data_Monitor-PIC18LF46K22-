
#ifndef SOIL_SENSOR_H
#define SOIL_SENSOR_H

#include "config.h"

// Number of ADC samples
#define SOIL_SAMPLE_COUNT       20U

// Example calibration constants
#define SOIL_DEFAULT_DRY_ADC    850U
#define SOIL_DEFAULT_WET_ADC    350U

// Minimum calibration difference
#define SOIL_MIN_ADC_DIFF       10U

// Moisture measurement range
#define SOIL_MIN_PERCENT        0.0f
#define SOIL_MAX_PERCENT        100.0f

// Initialization
void SOIL_Init(void);

// Sensor measurements
uint16_t SOIL_ReadRaw(void);
float SOIL_ReadVoltage(void);
float SOIL_RawToPercent(uint16_t adcValue);
float SOIL_Read(void);

// Two-point calibration
bool SOIL_Calibrate(uint16_t dryADC,
                    uint16_t wetADC);

// Calibration point capture
void SOIL_CaptureDry(void);
void SOIL_CaptureWet(void);
bool SOIL_ApplyCalibration(void);

// Calibration information
bool SOIL_IsCalibrated(void);
uint16_t SOIL_GetDryADC(void);
uint16_t SOIL_GetWetADC(void);

bool SOIL_SetCalibration(
    uint16_t dryADC,
    uint16_t wetADC);

#endif
