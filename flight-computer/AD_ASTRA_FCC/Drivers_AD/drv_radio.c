#include "drv_radio.h"
#include "main.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>

#define RADIO_UART_TIMEOUT_MS   200
#define RADIO_MAX_PAYLOAD_BYTES 120
#define RADIO_CMD_BUF_SIZE      (32 + (RADIO_MAX_PAYLOAD_BYTES * 2))

static bool s_radio_ok = false;

static void radio_flush_rx(void)
{
    uint8_t dummy = 0;
    while (HAL_UART_Receive(&huart1, &dummy, 1, 5) == HAL_OK) {
        // Vacía posibles bytes residuales en el buffer de recepción
    }
}

static bool radio_send_at(const char *cmd, const char *expected_substr, uint32_t timeout_ms)
{
    if (cmd == NULL) {
        return false;
    }

    radio_flush_rx();

    uint16_t len = (uint16_t)strlen(cmd);
    if (HAL_UART_Transmit(&huart1, (const uint8_t *)cmd, len, RADIO_UART_TIMEOUT_MS) != HAL_OK) {
        return false;
    }

    if (expected_substr == NULL) {
        return true;
    }

    char rx_buf[128];
    uint16_t rx_idx = 0;
    uint32_t start = HAL_GetTick();

    memset(rx_buf, 0, sizeof(rx_buf));

    while ((HAL_GetTick() - start) < timeout_ms && rx_idx < (sizeof(rx_buf) - 1)) {
        uint8_t ch = 0;
        if (HAL_UART_Receive(&huart1, &ch, 1, 20) == HAL_OK) {
            rx_buf[rx_idx++] = (char)ch;
            rx_buf[rx_idx] = '\0';
            if (strstr(rx_buf, expected_substr) != NULL) {
                return true;
            }
            if (strstr(rx_buf, "ERROR") != NULL) {
                return false;
            }
        }
    }

    return false;
}

bool DRV_RADIO_Init(void)
{
    s_radio_ok = false;

    // 1. Reset físico del módulo Wio-E5 mediante RADIO_RST (PB5)
    HAL_GPIO_WritePin(RADIO_RST_GPIO_Port, RADIO_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(20);
    HAL_GPIO_WritePin(RADIO_RST_GPIO_Port, RADIO_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(300);

    // 2. Comprobar que el módulo responde a comandos AT
    if (!radio_send_at("AT\r\n", "+AT: OK", 500)) {
        return false;
    }

    // 3. Configurar modo P2P (TEST)
    if (!radio_send_at("AT+MODE=TEST\r\n", "+MODE: TEST", 500)) {
        return false;
    }

    // 4. Configurar frecuencia LoRa (entero + milésimas para evitar dependencia de float en snprintf)
    int freq_mhz = (int)RADIO_FREQ_MHZ;
    int freq_khz = (int)((RADIO_FREQ_MHZ - (float)freq_mhz) * 1000.0f + 0.5f);
    char rf_cmd[48];
    snprintf(rf_cmd, sizeof(rf_cmd), "AT+TEST=RFCFG,%d.%03d\r\n", freq_mhz, freq_khz);
    if (!radio_send_at(rf_cmd, "+TEST: RFCFG", 500)) {
        return false;
    }

    s_radio_ok = true;
    return true;
}

bool DRV_RADIO_SendPacket(const uint8_t *payload, uint16_t length)
{
    if (!s_radio_ok || payload == NULL || length == 0 || length > RADIO_MAX_PAYLOAD_BYTES) {
        return false;
    }

    static const char hex_chars[] = "0123456789ABCDEF";
    char cmd_buf[RADIO_CMD_BUF_SIZE];

    const char *prefix = "AT+TEST=TXLRPKT,\"";
    uint16_t pos = (uint16_t)strlen(prefix);
    memcpy(cmd_buf, prefix, pos);

    for (uint16_t i = 0; i < length; i++) {
        cmd_buf[pos++] = hex_chars[(payload[i] >> 4) & 0x0F];
        cmd_buf[pos++] = hex_chars[payload[i] & 0x0F];
    }

    cmd_buf[pos++] = '"';
    cmd_buf[pos++] = '\r';
    cmd_buf[pos++] = '\n';
    cmd_buf[pos] = '\0';

    return radio_send_at(cmd_buf, "+TEST: TXLRPKT", 500);
}