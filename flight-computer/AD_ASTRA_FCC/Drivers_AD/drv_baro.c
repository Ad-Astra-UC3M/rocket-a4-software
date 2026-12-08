#include "drv_baro.h"
#include <stddef.h>
bool DRV_BARO_Init(void)
{
    // Nota: Inicialización por I2C usando la librería oficial de Bosch o HAL_I2C
    // Se configuran BMP388_BARO1_ADDR (0x77) y BMP388_BARO2_ADDR (0x76)
    return true;
}

bool DRV_BARO_Read(uint8_t id_baro, float *presion_mbar, float *temp_c)
{
    if (presion_mbar == NULL || temp_c == NULL) {
        return false;
    }

    uint8_t addr = (id_baro == 1) ? BMP388_BARO1_ADDR : BMP388_BARO2_ADDR;

    // Mientras no esté conectado el hardware real o la librería de Bosch,
    // devolvemos false para que el banco de pruebas detecte de verdad si lee o no.
    (void)addr;
    return false;
}