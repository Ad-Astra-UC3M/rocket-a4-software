#include "drv_imu.h"

// En el codigo definitivo se usaran las funciones
// HAL_SPI_TransmitReceive sobre la LSM6DSO32

bool DRV_IMU_Init(void)
{
    // DEFINITIVO:
    // Configurar rango +/-32g en LSM6DSO32
    // y habilitar acelerometro y giroscopio.

    return true;
}

bool DRV_IMU_ReadAccel(float *ax, float *ay, float *az)
{
    // DEFINITIVO:
    // Leer registros de aceleracion por SPI.

    *ax = 0.0f;
    *ay = 0.0f;
    *az = 9.81f;

    return true;
}

bool DRV_IMU_ReadGyro(float *gx, float *gy, float *gz)
{
    // DEFINITIVO:
    // Leer registros del giroscopio por SPI.

    *gx = 0.0f;
    *gy = 0.0f;
    *gz = 0.0f;

    return true;
}