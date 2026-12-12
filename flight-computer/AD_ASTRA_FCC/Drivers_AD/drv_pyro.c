#include "drv_pyro.h"

// En simulación PC / fase inicial simulamos el armado
static bool s_sistema_armado = true;

bool DRV_ARM_IsArmed(void)
{
    // Nota: Cuando el hardware esté definido, se leerá el pin GPIO del interruptor:
    // return (HAL_GPIO_ReadPin(ARM_GPIO_Port, ARM_Pin) == GPIO_PIN_SET);
    return s_sistema_armado;
}

void DRV_PYRO_Init(void)
{
    // Garantizamos apagar ambos canales al inicializar (esto funciona siempre)
    DRV_PYRO_TriggerDrogue(false);
    DRV_PYRO_TriggerMain(false);
}

void DRV_PYRO_TriggerDrogue(bool activar)
{
    // SEGURIDAD: Solo bloqueamos si se intenta ENCENDER estando DESARMADO
    if (activar && !DRV_ARM_IsArmed()) {
        return;
    }

    // Disparo/Apagado físico en STM32 HAL (apagar siempre está permitido)
    // HAL_GPIO_WritePin(PYRO1_GPIO_Port, PYRO1_Pin, activar ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void DRV_PYRO_TriggerMain(bool activar)
{
    // SEGURIDAD: Solo bloqueamos si se intenta ENCENDER estando DESARMADO
    if (activar && !DRV_ARM_IsArmed()) {
        return;
    }

    // Disparo/Apagado físico en STM32 HAL (apagar siempre está permitido)
    // HAL_GPIO_WritePin(PYRO2_GPIO_Port, PYRO2_Pin, activar ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool DRV_PYRO_CheckContinuityDrogue(void)
{
    // Nota: Lectura del pin de continuidad SENSE1 cuando esté asignado en el pinout
    // return (HAL_GPIO_ReadPin(SENSE1_GPIO_Port, SENSE1_Pin) == GPIO_PIN_SET);
    return true;
}

bool DRV_PYRO_CheckContinuityMain(void)
{
    // Nota: Lectura del pin de continuidad SENSE2 cuando esté asignado en el pinout
    // return (HAL_GPIO_ReadPin(SENSE2_GPIO_Port, SENSE2_Pin) == GPIO_PIN_SET);
    return true;
}