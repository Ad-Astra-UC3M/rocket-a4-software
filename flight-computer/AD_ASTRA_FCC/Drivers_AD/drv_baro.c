#include "drv_baro.h"

#include "drv_baro.h"

// En el codigo definitivo se incluira:
// #include "stm32f4xx_hal.h"
// #include la libreria BMP388_SensorAPI

#define BMP388_I2C_ADDR_1 (0x76 << 1)
#define BMP388_I2C_ADDR_2 (0x77 << 1)

bool DRV_BARO_Init(void)
{
    // DEFINITIVO:
    // Configurar registros de sobremuestreo x8/x16
    // y filtro IIR del BMP388 por I2C1.

    return true;
}

bool DRV_BARO_Read(float *presion_mbar, float *temperatura_c)
{
    // DEFINITIVO:
    // Lectura I2C de registros 0x04 a 0x09
    // y conversion a mBar.

    *presion_mbar = 1013.25f;
    *temperatura_c = 20.0f;

    return true;
}