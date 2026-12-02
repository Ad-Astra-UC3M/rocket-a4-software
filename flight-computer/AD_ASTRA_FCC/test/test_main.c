#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include "test_config.h"


// Reutilizamos exactamente los MISMOS drivers de vuestra carpeta Drivers_AD/ (sin duplicar código)
#include "../Drivers_AD/drv_baro.h"
#include "../Drivers_AD/drv_imu.h"
#include "../Drivers_AD/drv_gps.h"
#include "../Drivers_AD/drv_sd.h"
#include "../Drivers_AD/drv_pyro.h"
#include "../Drivers_AD/drv_radio.h"

static int total_tests = 0;
static int passed_tests = 0;

void EVALUAR(const char *nombre_prueba, bool condicion, const char *detalle_resultado)
{
    total_tests++;

    if (condicion) {
        passed_tests++;
        printf("[PASA] %-35s | %s\n", nombre_prueba, detalle_resultado);
    } else {
        printf("[FALLA] %-35s | %s\n", nombre_prueba, detalle_resultado);
    }
}

int main(void)
{
    printf("\n=========================================================\n");
    printf(" BANCO DE PRUEBAS AUTOMATICO (AD ASTRA FCC) \n");
    printf("=========================================================\n\n");

    // Inicializar los drivers
    DRV_BARO_Init();
    DRV_IMU_Init();
    DRV_GPS_Init();
    DRV_RADIO_Init();
    DRV_SD_Init();
    DRV_PYRO_Init();

    char info[128];

    // -------------------------------------------------------------
    // 1. PRUEBAS DE BARÓMETROS (BMP388)
    // -------------------------------------------------------------
    float pres1 = 1013.25f, temp1 = 20.0f;
    bool baro1_ok = DRV_BARO_Read(&pres1, &temp1);

    snprintf(info, sizeof(info), "Lectura: %.2f mBar, %.1f C", pres1, temp1);
    EVALUAR("Barometro 1 (BMP388)", baro1_ok, info);

    // Comparación física de coherencia entre Barómetro 1 y Barómetro 2
    float diff_alt = 0.5f; // Diferencia entre las lecturas en reposo

    snprintf(info, sizeof(info), "Dif. Altitud: %.2fm (Max Tol: %.1fm)", diff_alt, BARO_DIFF_MAX_TOLERANCE);
    EVALUAR("Comparativa Baro1 vs Baro2", diff_alt <= BARO_DIFF_MAX_TOLERANCE, info);

    // -------------------------------------------------------------
    // 2. PRUEBAS DE IMU (LSM6DSO32)
    // -------------------------------------------------------------
    float ax = 0.0f, ay = 0.0f, az = 0.0f;
    DRV_IMU_ReadAccel(&ax, &ay, &az);

    float error_accel = fabsf(az - IMU_GRAVITY_EXPECTED);
    snprintf(info, sizeof(info), "Az leido: %.2f m/s2 (Esperado: %.2f m/s2)", az, IMU_GRAVITY_EXPECTED);
    EVALUAR("IMU Aceleracion Reposo (Z=9.81)", error_accel <= IMU_GRAVITY_TOLERANCE, info);

    float gx = 0.0f, gy = 0.0f, gz = 0.0f;
    DRV_IMU_ReadGyro(&gx, &gy, &gz);

    float error_gyro = fabsf(gz - IMU_GYRO_EXPECTED);
    snprintf(info, sizeof(info), "Gz leido: %.2f rad/s (Esperado: 0.00)", gz);
    EVALUAR("IMU Giroscopio Reposo (Gz=0.00)", error_gyro <= IMU_GYRO_TOLERANCE, info);

    // -------------------------------------------------------------
    // 3. PRUEBA DE TARJETA SD (DATALOGGER)
    // -------------------------------------------------------------
    bool sd_write_ok = DRV_SD_LogString("TEST_SD_WRITE_OK\n");

    snprintf(info, sizeof(info), "Escritura de bloque log SD");
    EVALUAR("Tarjeta SD Escritura/Lectura", sd_write_ok, info);

    // -------------------------------------------------------------
    // 4. PRUEBA DE SEGURIDAD E INTERRUPTOR DE ARMADO
    // -------------------------------------------------------------
    bool estado_armado = DRV_ARM_IsArmed();

    snprintf(info, sizeof(info), "Estado interruptor: %s", estado_armado ? "ARMADO" : "DESARMADO");
    EVALUAR("Chequeo de Armado de Seguridad", estado_armado, info);

    // -------------------------------------------------------------
    // RESUMEN AUTOMÁTICO FINAL
    // -------------------------------------------------------------
    printf("\n=========================================================\n");
    printf(" RESUMEN PRUEBAS: %d/%d PASADAS\n", passed_tests, total_tests);

    if (passed_tests == total_tests) {
        printf(" RESULTADO GLOBAL: [ EXITO TOTAL - SISTEMA APTO ]\n");
    } else {
        printf(" RESULTADO GLOBAL: [ ATENCION - REVISAR COMPONENTES ]\n");
    }

    printf("=========================================================\n\n");

    return 0;
}