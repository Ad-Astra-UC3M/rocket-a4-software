#include "drv_gps.h"
#include "usart.h"
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define GPS_LINE_BUF_SIZE 128

static uint8_t s_rx_byte = 0;
static char s_line_buf[GPS_LINE_BUF_SIZE];
static uint16_t s_line_idx = 0;

static volatile float s_lat = 0.0f;
static volatile float s_lon = 0.0f;
static volatile float s_alt = 0.0f;
static volatile bool s_has_fix = false;

// Convierte formato NMEA (ddmm.mmmm o dddmm.mmmm) a grados decimales
static float nmea_to_decimal(const char *val_str, char hemi)
{
    if (val_str == NULL || val_str[0] == '\0') {
        return 0.0f;
    }

    float raw = strtof(val_str, NULL);
    int degrees = (int)(raw / 100.0f);
    float minutes = raw - ((float)degrees * 100.0f);
    float decimal = (float)degrees + (minutes / 60.0f);

    if (hemi == 'S' || hemi == 'W') {
        decimal = -decimal;
    }
    return decimal;
}

// Separa campos por ',' sin colapsar campos vacíos (a diferencia de strtok)
static void parse_gga_sentence(char *line)
{
    char *fields[16] = {0};
    uint8_t count = 0;
    char *p = line;

    fields[count++] = p;
    while (*p != '\0' && count < 16) {
        if (*p == ',' || *p == '*') {
            *p = '\0';
            fields[count++] = p + 1;
        }
        p++;
    }

    // GGA: [0]=ID, [2]=Lat, [3]=N/S, [4]=Lon, [5]=E/W, [6]=Fix, [9]=Altitud
    if (count < 10) {
        return;
    }

    int fix_quality = atoi(fields[6]);
    if (fix_quality <= 0) {
        s_has_fix = false;
        return;
    }

    if (fields[2][0] == '\0' || fields[4][0] == '\0') {
        return;
    }

    s_lat = nmea_to_decimal(fields[2], fields[3][0]);
    s_lon = nmea_to_decimal(fields[4], fields[5][0]);
    s_alt = (fields[9][0] != '\0') ? strtof(fields[9], NULL) : 0.0f;
    s_has_fix = true;
}

bool DRV_GPS_Init(void)
{
    s_line_idx = 0;
    s_has_fix = false;
    s_lat = 0.0f;
    s_lon = 0.0f;
    s_alt = 0.0f;

    // Inicia recepción por interrupción de 1 byte en USART2 (9600 baudios)
    return (HAL_UART_Receive_IT(&huart2, &s_rx_byte, 1) == HAL_OK);
}

void DRV_GPS_ProcessUARTByte(char c)
{
    if (c == '$') {
        s_line_idx = 0;
    }

    if (c == '\r' || c == '\n') {
        if (s_line_idx > 6) {
            s_line_buf[s_line_idx] = '\0';
            // Acepta tanto $GNGGA como $GPGGA
            if (s_line_buf[0] == '$' && strncmp(&s_line_buf[3], "GGA", 3) == 0) {
                parse_gga_sentence(s_line_buf);
            }
        }
        s_line_idx = 0;
        return;
    }

    if (s_line_idx < (GPS_LINE_BUF_SIZE - 1)) {
        s_line_buf[s_line_idx++] = c;
    } else {
        // Descarta la línea si supera el tamaño máximo para evitar desbordamiento
        s_line_idx = 0;
    }
}

bool DRV_GPS_GetPosition(float *latitud, float *longitud, float *altitud_gps)
{
    if (latitud == NULL || longitud == NULL || altitud_gps == NULL) {
        return false;
    }

    *latitud = s_lat;
    *longitud = s_lon;
    *altitud_gps = s_alt;

    return s_has_fix;
}

// Callback de interrupción de la HAL al completar la recepción de 1 byte por UART
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2) {
        DRV_GPS_ProcessUARTByte((char)s_rx_byte);
        HAL_UART_Receive_IT(&huart2, &s_rx_byte, 1);
    }
}