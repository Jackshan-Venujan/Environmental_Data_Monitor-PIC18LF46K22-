#ifndef LOGGER_H
#define LOGGER_H

#include "config.h"
#include "ff.h"


// Initialize logger
void LOGGER_Init(void);

// Start automatic data logging
FRESULT LOGGER_Start(void);

// Stop automatic data logging
void LOGGER_Stop(void);

// Check logging status
bool LOGGER_IsRunning(void);

// Periodic logging task
void LOGGER_Update(void);

// Get successful record count
uint32_t LOGGER_GetRecordCount(void);

// Get last file operation result
FRESULT LOGGER_GetLastResult(void);

#endif
