#include "drv_buzzer.h"

void DRV_BUZZER_Init(void)
{
    DRV_BUZZER_SetState(false);
}

void DRV_BUZZER_SetState(bool encendido)
{
    // Activa o desactiva el GPIO asignado al buzzer
    // HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, encendido ? GPIO_PIN_SET : GPIO_PIN_RESET);
    (void)encendido;
}

void DRV_BUZZER_Beep(uint32_t duracion_ms)
{
    DRV_BUZZER_SetState(true);
    // Control de tiempo por SysTick/HAL_Delay si aplica
    (void)duracion_ms;
}