#include "file_manager.h"
#include <string.h>

static FATFS fileSystem;
static bool mounted = false;

// Initialize file manager state at system startup; mounting is explicit.
void FILE_Init(void)
{
    mounted = false;
}

FRESULT FILE_Mount(void)
{
    FRESULT result;

    if (mounted)
    {
        return FR_OK;
    }

    result = f_mount(&fileSystem, "0:", 1U);
    mounted = (result == FR_OK);
    return result;
}

FRESULT FILE_Unmount(void)
{
    FRESULT result = f_mount(0, "0:", 0U);

    if (result == FR_OK)
    {
        mounted = false;
    }

    return result;
}

bool FILE_IsMounted(void)
{
    return mounted;
}

static FRESULT WriteText(const char *path, const char *text, BYTE mode)
{
    FIL file;
    FRESULT result;
    FRESULT closeResult;
    UINT written;
    UINT length;

    if (!path || !text)
    {
        return FR_INVALID_PARAMETER;
    }
    if (!mounted)
    {
        return FR_NOT_READY;
    }

    length = (UINT)strlen(text);
    result = f_open(&file, path, FA_WRITE | mode);
    if (result != FR_OK)
    {
        return result;
    }

    result = f_write(&file, text, length, &written);
    if (result == FR_OK && written != length)
    {
        result = FR_DISK_ERR;
    }
    closeResult = f_close(&file);
    return (result == FR_OK) ? closeResult : result;
}

FRESULT FILE_Write(const char *path, const char *text)
{
    return WriteText(path, text, FA_CREATE_ALWAYS);
}

FRESULT FILE_Append(const char *path, const char *text)
{
    return WriteText(path, text, FA_OPEN_APPEND);
}

FRESULT FILE_Read(const char *path, char *buffer, UINT size, UINT *bytesRead)
{
    FIL file;
    FRESULT result;
    FRESULT closeResult;

    if (bytesRead)
    {
        *bytesRead = 0U;
    }
    if (!path || !buffer || !bytesRead || size == 0U)
    {
        return FR_INVALID_PARAMETER;
    }
    buffer[0] = '\0';
    if (!mounted)
    {
        return FR_NOT_READY;
    }

    result = f_open(&file, path, FA_READ);
    if (result != FR_OK)
    {
        return result;
    }

    result = f_read(&file, buffer, size - 1U, bytesRead);
    buffer[*bytesRead] = '\0';
    closeResult = f_close(&file);
    return (result == FR_OK) ? closeResult : result;
}
