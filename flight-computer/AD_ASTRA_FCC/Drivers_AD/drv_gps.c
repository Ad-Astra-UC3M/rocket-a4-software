#include "drv_gps.h"
#include <stdio.h>

static float s_lat = 0.0f, s_lon = 0.0f, s_alt = 0.0f;

bool DRV_GPS_Init(void)
{
    // DEFINITIVO: Activar recepción UART por interrupción/DMA a 9600 baudios (ATGM336H)
    return true;
}

void DRV_GPS_ProcessUARTByte(char c)
{
    // DEFINITIVO: Acumular caracteres hasta '\n' e interpretar la frase $GNGGA o $GPRMC
}

bool DRV_GPS_GetPosition(float *latitud, float *longitud, float *altitud_gps)
{
    *latitud = s_lat;
    *longitud = s_lon;
    *altitud_gps = s_alt;
    return true;
}