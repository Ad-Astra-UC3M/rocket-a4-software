#ifndef DRV_BARO_H
#define DRV_BARO_H

#include <stdbool.h>

bool DRV_BARO_Init(void);

bool DRV_BARO_Read(float *presion_mbar, float *temperatura_c);

#endif