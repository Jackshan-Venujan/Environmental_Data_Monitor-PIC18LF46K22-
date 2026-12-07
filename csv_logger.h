#ifndef CSV_LOGGER_H
#define CSV_LOGGER_H

#include "config.h"
#include "ff.h"

#define CSV_FILE_PATH "0:/DATA.CSV"

#define CSV_HEADER \
    "Timestamp,pH,Soil_Moisture_Percent," \
    "Temperature_C,Humidity_Percent\r\n"

#define CSV_BUFFER_SIZE 96U

FRESULT CSV_Create(void);

FRESULT CSV_Append(
    const char *timestamp,
    const char *ph,
    const char *soil,
    const char *temperature,
    const char *humidity);

#endif
