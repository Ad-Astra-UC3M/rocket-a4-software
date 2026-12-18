#ifndef DRV_PYRO_H
#define DRV_PYRO_H

#include <stdbool.h>

// Funciones principales de control de pirotecnia
void DRV_PYRO_Init(void);
void DRV_PYRO_TriggerDrogue(bool activar);
void DRV_PYRO_TriggerMain(bool activar);

// Funciones de lectura de continuidad
bool DRV_PYRO_CheckContinuityDrogue(void);
bool DRV_PYRO_CheckContinuityMain(void);

// Chequeo del interruptor de armado de seguridad
bool DRV_ARM_IsArmed(void);

#endif // DRV_PYRO_H