#ifndef CALIBRATION_H
#define CALIBRATION_H

#include "config.h"

#define CAL_EEPROM_ADDRESS  0U

#define CAL_MAGIC_NUMBER    0xCA13U

#define CAL_VERSION         1U

#define CAL_FLAG_PH         0x01U

#define CAL_FLAG_SOIL       0x02U


// Initialize and restore calibration
void CALIBRATION_Init(void);

// Save current calibration
bool CALIBRATION_Save(void);

// Restore saved calibration
bool CALIBRATION_Load(void);

// Clear saved calibration
bool CALIBRATION_Clear(void);

#endif
