
#ifndef DATETIME_H
#define DATETIME_H

#include "config.h"

// Supported year range
#define DATETIME_MIN_YEAR       2020U
#define DATETIME_MAX_YEAR       2030U

// Timestamp buffer size
#define DATETIME_STRING_SIZE    20U

// Date and time structure
typedef struct
{
    uint16_t year;

    uint8_t month;
    uint8_t day;

    uint8_t hour;
    uint8_t minute;
    uint8_t second;

} DateTime_t;


// Initialization
void DATETIME_Init(void);

// Update software clock
void DATETIME_Update(void);

// Set date and time
bool DATETIME_Set(const DateTime_t *dateTime);

// Get current date and time
void DATETIME_Get(DateTime_t *dateTime);

// Check whether date and time are set
bool DATETIME_IsSet(void);

// Calendar utility functions
bool DATETIME_IsLeapYear(uint16_t year);

uint8_t DATETIME_DaysInMonth(
    uint16_t year,
    uint8_t month
);

// Generate formatted timestamp
bool DATETIME_GetString(
    char *buffer,
    uint8_t bufferSize
);

#endif
