#ifndef DRV_BUZZER_H
#define DRV_BUZZER_H

#include <stdbool.h>
#include <stdint.h>

void DRV_BUZZER_Init(void);
void DRV_BUZZER_SetState(bool encendido);
void DRV_BUZZER_Beep(uint32_t duracion_ms);

#endif // DRV_BUZZER_H