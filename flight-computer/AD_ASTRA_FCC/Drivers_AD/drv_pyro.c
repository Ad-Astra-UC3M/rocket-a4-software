#include "drv_pyro.h"
#include "main.h"

void DRV_PYRO_Init(void)
{
    HAL_GPIO_WritePin(PYRO1_GPIO_Port, PYRO1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(PYRO2_GPIO_Port, PYRO2_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(PYRO3_GPIO_Port, PYRO3_Pin, GPIO_PIN_RESET);
}

bool DRV_ARM_IsArmed(void)
{
    return (HAL_GPIO_ReadPin(ARM_SENSE_GPIO_Port, ARM_SENSE_Pin) == GPIO_PIN_SET);
}

void DRV_PYRO_TriggerDrogue(bool activar)
{
    if (activar && !DRV_ARM_IsArmed()) {
        return;
    }
    HAL_GPIO_WritePin(PYRO1_GPIO_Port, PYRO1_Pin, activar ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void DRV_PYRO_TriggerMain(bool activar)
{
    if (activar && !DRV_ARM_IsArmed()) {
        return;
    }
    HAL_GPIO_WritePin(PYRO2_GPIO_Port, PYRO2_Pin, activar ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

bool DRV_PYRO_CheckContinuityDrogue(void)
{
    // Sin pin físico de continuidad asignado en PINOUT 3.0
    return true;
}

bool DRV_PYRO_CheckContinuityMain(void)
{
    // Sin pin físico de continuidad asignado en PINOUT 3.0
    return true;
}