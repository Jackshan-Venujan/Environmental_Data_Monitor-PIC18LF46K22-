#ifndef FILE_MANAGER_H
#define FILE_MANAGER_H

#include <stdbool.h>
#include "ff.h"

#define FILE_TEST_PATH "0:/TEST.TXT"
#define FILE_READ_BUFFER_SIZE 128U

void FILE_Init(void);
FRESULT FILE_Mount(void);
FRESULT FILE_Unmount(void);
bool FILE_IsMounted(void);
FRESULT FILE_Write(const char *path, const char *text);
FRESULT FILE_Append(const char *path, const char *text);
FRESULT FILE_Read(const char *path, char *buffer, UINT size, UINT *bytesRead);

#endif
