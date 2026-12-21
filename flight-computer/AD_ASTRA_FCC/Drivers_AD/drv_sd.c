#include "drv_sd.h"
#include "fatfs.h"
#include <stddef.h>

#define SD_LOG_FILENAME "flight_log.txt"

static bool s_sd_mounted = false;

bool DRV_SD_Init(void)
{
    s_sd_mounted = false;

    if (f_mount(&USERFatFS, (TCHAR const *)USERPath, 1) != FR_OK) {
        return false;
    }

    s_sd_mounted = true;
    return true;
}

bool DRV_SD_LogString(const char *cadena)
{
    if (!s_sd_mounted || cadena == NULL) {
        return false;
    }

    if (f_open(&USERFile, SD_LOG_FILENAME, FA_OPEN_ALWAYS | FA_WRITE) != FR_OK) {
        return false;
    }

    if (f_lseek(&USERFile, f_size(&USERFile)) != FR_OK) {
        f_close(&USERFile);
        return false;
    }

    if (f_puts(cadena, &USERFile) < 0) {
        f_close(&USERFile);
        return false;
    }

    if (f_close(&USERFile) != FR_OK) {
        return false;
    }

    return true;
}
