#include "drv_sd.h"

bool DRV_SD_Init(void) {
    // DEFINITIVO: Llamar a f_mount() del middleware FatFS para montar la tarjeta microSD
    return true;
}

bool DRV_SD_LogString(const char *cadena) {
    // DEFINITIVO: f_open(), f_lseek() al final del archivo, f_puts() y f_close()
    return true;
}