#ifndef DRV_BARO_H
#define DRV_BARO_H

#include <stdbool.h>
#include <stdint.h>

// Direcciones I2C correctas del barómetro Bosch BMP388
#define BMP388_BARO1_ADDR 0x77 // Barómetro 1 (Dirección principal)
#define BMP388_BARO2_ADDR 0x76 // Barómetro 2 (Dirección secundaria)

// Inicialización de ambos barómetros
bool DRV_BARO_Init(void);

// Lectura especificando qué barómetro se quiere leer (id_baro: 1 o 2)
bool DRV_BARO_Read(uint8_t id_baro, float *presion_mbar, float *temp_c);

#endif // DRV_BARO_H