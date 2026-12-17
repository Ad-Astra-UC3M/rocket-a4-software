#include "drv_buzzer.h"
#include "main.h"

void DRV_BUZZER_Init(void)
{
    DRV_BUZZER_SetState(false);
}

void DRV_BUZZER_SetState(bool encendido)
{
    HAL_GPIO_WritePin(BUZZER_GPIO_Port, BUZZER_Pin, encendido ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void DRV_BUZZER_Beep(uint32_t duracion_ms)
{
    DRV_BUZZER_SetState(true);
    HAL_Delay(duracion_ms);
    DRV_BUZZER_SetState(false);
}