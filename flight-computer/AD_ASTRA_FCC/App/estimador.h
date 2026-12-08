#ifndef ESTIMADOR_H
#define ESTIMADOR_H

#include <stdint.h>
#include <stdbool.h>

void Estimador_Init(void);
void Estimador_Update(float altitud_raw, float accel_z, float dt);
void Estimador_SetGroundReference(float altitud_suelo);

float Estimador_GetAltitude(void); // Altitud relativa al suelo (m)
float Estimador_GetVerticalVelocity(void); // Velocidad vertical (m/s)
float Estimador_GetAccelZ(void); // Aceleración vertical en Z (m/s2)

#endif // ESTIMADOR_H