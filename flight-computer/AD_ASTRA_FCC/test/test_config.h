#ifndef TEST_CONFIG_H
#define TEST_CONFIG_H

// 1. Identificadores de fábrica (Chip IDs de los datasheets oficiales de Bosch y ST)
#define BMP388_EXPECTED_CHIP_ID 0x50 // ID del barómetro Bosch BMP388
#define LSM6DSO_EXPECTED_CHIP_ID 0x6C // ID de la IMU STMicroelectronics LSM6DSO32

// 2. Valores físicos esperados en reposo y sus tolerancias (Rampa de lanzamiento)
#define IMU_GRAVITY_EXPECTED 9.81f // Gravitación Z teórica (m/s2)
#define IMU_GRAVITY_TOLERANCE 0.30f // Tolerancia acordada (+/- 0.30 m/s2)

#define IMU_GYRO_EXPECTED 0.00f // Giroscopio en reposo (rad/s)
#define IMU_GYRO_TOLERANCE 0.10f // Tolerancia del giro (+/- 0.10 rad/s)

#define BARO_DIFF_MAX_TOLERANCE_HPA 0.50f // Máxima diferencia permitida entre Barómetros (0.50 hPa / mbar)

// 3. Configuración para la prueba de la Tarjeta SD
#define SD_TEST_FILENAME "test_sd.txt"
#define SD_TEST_PAYLOAD "AD_ASTRA_TEST_OK"

#endif // TEST_CONFIG_H