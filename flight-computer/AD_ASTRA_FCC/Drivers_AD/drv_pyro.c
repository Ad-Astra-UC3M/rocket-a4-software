#include "drv_pyro.h"
// En simulación PC mantenemos el sistema armado por defecto para las pruebas.
static bool s_sistema_armado = true;

bool DRV_ARM_IsArmed(void)
{
    // En la STM32 física se leerá el pin del interruptor de armado:
    // return (HAL_GPIO_ReadPin(ARM_GPIO_Port, ARM_Pin) == GPIO_PIN_SET);
    return s_sistema_armado;
}

void DRV_PYRO_Init(void)
{
    // Nos aseguramos de que ambos canales estén apagados al arrancar
    DRV_PYRO_TriggerDrogue(false);
    DRV_PYRO_TriggerMain(false);
}

void DRV_PYRO_TriggerDrogue(bool activar)
{
    // 1. BLOQUEO DE SEGURIDAD: Si no está armado, NUNCA se activa la salida
    if (!DRV_ARM_IsArmed()) {
        return;
    }

    // 2. DISPARO FÍSICO (Para la STM32 con la librería HAL)
    // HAL_GPIO_WritePin(PYRO1_GPIO_Port, PYRO1_Pin, activar ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void DRV_PYRO_TriggerMain(bool activar)
{
    // 1. BLOQUEO DE SEGURIDAD: Si no está armado, NUNCA se activa la salida
    if (!DRV_ARM_IsArmed()) {
        return;
    }

    // 2. DISPARO FÍSICO (Para la STM32 con la librería HAL)
    // HAL_GPIO_WritePin(PYRO2_GPIO_Port, PYRO2_Pin, activar ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool DRV_PYRO_CheckContinuityDrogue(void)
{
    // En la STM32 física:
    // return (HAL_GPIO_ReadPin(SENSE1_GPIO_Port, SENSE1_Pin) == GPIO_PIN_SET);
    return true;
}

bool DRV_PYRO_CheckContinuityMain(void)
{
    // En la STM32 física:
    // return (HAL_GPIO_ReadPin(SENSE2_GPIO_Port, SENSE2_Pin) == GPIO_PIN_SET);
    return true;
}