#include "datetime.h"
#include "timer.h"

#include <stdio.h>

// Private calendar variables
static DateTime_t currentDateTime;

static uint32_t lastUpdateTime = 0UL;

static bool dateTimeSet = false;


// =====================================
// Check leap year
// =====================================

bool DATETIME_IsLeapYear(uint16_t year)
{
    if ((year % 400U) == 0U)
    {
        return true;
    }

    if ((year % 100U) == 0U)
    {
        return false;
    }

    return ((year % 4U) == 0U);
}


// =====================================
// Get number of days in month
// =====================================

uint8_t DATETIME_DaysInMonth(
    uint16_t year,
    uint8_t month)
{
    static const uint8_t daysPerMonth[12] =
    {
        31, 28, 31, 30,
        31, 30, 31, 31,
        30, 31, 30, 31
    };

    // Validate month
    if (month < 1U || month > 12U)
    {
        return 0U;
    }

    // Handle February in leap year
    if (month == 2U &&
        DATETIME_IsLeapYear(year))
    {
        return 29U;
    }

    return daysPerMonth[month - 1U];
}


// =====================================
// Validate date and time
// =====================================

static bool DATETIME_Validate(
    const DateTime_t *dateTime)
{
    uint8_t maxDays;

    // Validate pointer
    if (dateTime == 0)
    {
        return false;
    }

    // Validate year
    if (dateTime->year < DATETIME_MIN_YEAR ||
        dateTime->year > DATETIME_MAX_YEAR)
    {
        return false;
    }

    // Validate month
    if (dateTime->month < 1U ||
        dateTime->month > 12U)
    {
        return false;
    }

    // Get maximum days for selected month
    maxDays = DATETIME_DaysInMonth(
        dateTime->year,
        dateTime->month
    );

    // Validate day
    if (dateTime->day < 1U ||
        dateTime->day > maxDays)
    {
        return false;
    }

    // Validate time
    if (dateTime->hour > 23U ||
        dateTime->minute > 59U ||
        dateTime->second > 59U)
    {
        return false;
    }

    return true;
}


// =====================================
// Initialize software RTC
// =====================================

void DATETIME_Init(void)
{
    currentDateTime.year = 2000U;
    currentDateTime.month = 1U;
    currentDateTime.day = 1U;

    currentDateTime.hour = 0U;
    currentDateTime.minute = 0U;
    currentDateTime.second = 0U;

    lastUpdateTime = TIMER_GetMillis();

    // Actual date and time not yet set
    dateTimeSet = false;
}


// =====================================
// Increment calendar by one second
// =====================================

static void DATETIME_IncrementSecond(void)
{
    currentDateTime.second++;

    // Second rollover
    if (currentDateTime.second < 60U)
    {
        return;
    }

    currentDateTime.second = 0U;

    currentDateTime.minute++;

    // Minute rollover
    if (currentDateTime.minute < 60U)
    {
        return;
    }

    currentDateTime.minute = 0U;

    currentDateTime.hour++;

    // Hour rollover
    if (currentDateTime.hour < 24U)
    {
        return;
    }

    currentDateTime.hour = 0U;

    currentDateTime.day++;

    // Day rollover
    if (currentDateTime.day <=
        DATETIME_DaysInMonth(
            currentDateTime.year,
            currentDateTime.month))
    {
        return;
    }

    currentDateTime.day = 1U;

    currentDateTime.month++;

    // Month rollover
    if (currentDateTime.month <= 12U)
    {
        return;
    }

    currentDateTime.month = 1U;

    // Year rollover
    if (currentDateTime.year >=
        DATETIME_MAX_YEAR)
    {
        // Calendar range exceeded
        dateTimeSet = false;
        return;
    }

    currentDateTime.year++;
}


// =====================================
// Update software RTC
// =====================================

void DATETIME_Update(void)
{
    uint32_t currentTime;

    // Do not advance an unset calendar
    if (!dateTimeSet)
    {
        return;
    }

    currentTime = TIMER_GetMillis();

    // Process every elapsed second
    while (dateTimeSet &&
           (uint32_t)(currentTime -
                      lastUpdateTime) >= 1000UL)
    {
        lastUpdateTime += 1000UL;

        DATETIME_IncrementSecond();
    }
}


// =====================================
// Set date and time
// =====================================

bool DATETIME_Set(const DateTime_t *dateTime)
{
    // Validate requested date and time
    if (!DATETIME_Validate(dateTime))
    {
        return false;
    }

    // Copy complete structure
    currentDateTime = *dateTime;

    // Reset timing reference
    lastUpdateTime = TIMER_GetMillis();

    dateTimeSet = true;

    return true;
}


// =====================================
// Get current date and time
// =====================================

void DATETIME_Get(DateTime_t *dateTime)
{
    if (dateTime == 0)
    {
        return;
    }

    // Update calendar before reading
    DATETIME_Update();

    // Copy current calendar
    *dateTime = currentDateTime;
}


// =====================================
// Check whether date and time are set
// =====================================

bool DATETIME_IsSet(void)
{
    return dateTimeSet;
}


// =====================================
// Generate formatted timestamp
// =====================================

bool DATETIME_GetString(
    char *buffer,
    uint8_t bufferSize)
{
    DateTime_t dateTime;

    int result;

    // Validate output buffer
    if (buffer == 0 ||
        bufferSize < DATETIME_STRING_SIZE)
    {
        return false;
    }

    buffer[0] = '\0';

    // Get latest calendar time
    DATETIME_Get(&dateTime);

    if (!DATETIME_IsSet())
    {
        return false;
    }

    // Format date and time
    result = snprintf(
        buffer,
        bufferSize,
        "%04u-%02u-%02u %02u:%02u:%02u",

        (unsigned int)dateTime.year,
        (unsigned int)dateTime.month,
        (unsigned int)dateTime.day,

        (unsigned int)dateTime.hour,
        (unsigned int)dateTime.minute,
        (unsigned int)dateTime.second
    );

    return (result == 19);
}
