#include "drv_radio.h"
#include <stdio.h>
bool DRV_RADIO_Init(void)
{
    // Configuración del módulo Wio-E5 mediante comandos AT por UART:
    // AT+MODE=TEST -> Modo P2P
    // AT+TEST=RFCFG,869.525 -> Frecuencia 869.525 MHz
    return true;
}

bool DRV_RADIO_SendPacket(const uint8_t *payload, uint16_t length)
{
    if (payload == NULL || length == 0) {
        return false;
    }

    // Para transmitir en modo P2P se envía por UART: AT+TEST=TXLRPKT,"HEX_DATA"
    return true;
}