#include "drv_radio.h"

bool DRV_RADIO_Init(void)
{
    // DEFINITIVO: Enviar comandos AT por UART a la Seeed Wio-E5 (ej. "AT+MODE=TEST", "AT+PARAMETER=868...")
    return true;
}

bool DRV_RADIO_SendPacket(const uint8_t *buffer, uint16_t longitud)
{
    // DEFINITIVO: Enviar comando "AT+TEST=TXLRSTR,\"HEX_DATA\"" vía HAL_UART_Transmit
    return true;
}