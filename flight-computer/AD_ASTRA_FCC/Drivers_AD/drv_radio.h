#ifndef DRV_RADIO_H
#define DRV_RADIO_H

#include <stdint.h>
#include <stdbool.h>
#define RADIO_FREQ_MHZ 869.525f

bool DRV_RADIO_Init(void);

bool DRV_RADIO_Init(void);
bool DRV_RADIO_SendPacket(const uint8_t *payload, uint16_t length);

#endif // DRV_RADIO_H