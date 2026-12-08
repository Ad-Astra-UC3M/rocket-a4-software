#include "estimador.h"
#include <math.h>


static float s_altitud_suelo = 0.0f;
static float s_altitud_filtrada = 0.0f;
static float s_velocidad_vertical = 0.0f;
static float s_accel_z = 0.0f;
static bool s_suelo_fijado = false;

void Estimador_Init(void)
{
    s_altitud_suelo = 0.0f;
    s_altitud_filtrada = 0.0f;
    s_velocidad_vertical = 0.0f;
    s_accel_z = 0.0f;
    s_suelo_fijado = false;
}

void Estimador_SetGroundReference(float altitud_suelo)
{
    s_altitud_suelo = altitud_suelo;
    s_suelo_fijado = true;
}

void Estimador_Update(float altitud_raw, float accel_z, float dt)
{
    // Cero de referencia: La primera lectura en rampa fija la altura del suelo
    if (!s_suelo_fijado) {
        Estimador_SetGroundReference(altitud_raw);
    }

    s_accel_z = accel_z;

    // Altitud relativa respecto a la rampa
    float altitud_relativa = altitud_raw - s_altitud_suelo;

    // Filtrado de altitud y cálculo de velocidad vertical
    float alt_prev = s_altitud_filtrada;
    s_altitud_filtrada = 0.8f * s_altitud_filtrada + 0.2f * altitud_relativa;

    if (dt > 0.0001f) {
        s_velocidad_vertical = (s_altitud_filtrada - alt_prev) / dt;
    }
}

float Estimador_GetAltitude(void)
{
    return s_altitud_filtrada;
}

float Estimador_GetVerticalVelocity(void)
{
    return s_velocidad_vertical;
}

float Estimador_GetAccelZ(void)
{
    return s_accel_z;
}