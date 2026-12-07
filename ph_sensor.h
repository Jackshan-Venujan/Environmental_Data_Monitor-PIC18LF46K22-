#ifndef PH_SENSOR_H
#define PH_SENSOR_H

#include "config.h"

// Number of ADC samples
#define PH_SAMPLE_COUNT     20U

// Example calibration constants
#define PH_DEFAULT_SLOPE    (-10.0f)
#define PH_DEFAULT_OFFSET   (32.0f)

// Intended measurement range
#define PH_MIN_VALUE        0.0f
#define PH_MAX_VALUE        14.0f

// Initialization
void PH_Init(void);

// Sensor measurements
uint16_t PH_ReadRaw(void);
float PH_ReadVoltage(void);
float PH_VoltageToPH(float voltage);
float PH_Read(void);

// Two-point calibration
bool PH_Calibrate(float ph1, float voltage1,
                  float ph2, float voltage2);

// Calibration point capture - NEW
void PH_CapturePH4(void);
void PH_CapturePH7(void);
bool PH_ApplyCalibration(void);

// Calibration information
bool PH_IsCalibrated(void);
float PH_GetSlope(void);
float PH_GetOffset(void);

bool PH_SetCalibration(
    float slope,
    float offset);

#endif
