#ifndef DRV_GPS_H
#define DRV_GPS_H

#include <stdbool.h>

bool DRV_GPS_Init(void);

void DRV_GPS_ProcessUARTByte(char byte_recibido);

bool DRV_GPS_GetPosition(float *latitud, float *longitud, float *altitud_gps);

#endif