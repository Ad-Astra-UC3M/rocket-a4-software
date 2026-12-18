#include "drv_baro.h"
#include "i2c.h"
#include <stddef.h>

// Registros del Bosch BMP388
#define BMP388_REG_CHIP_ID    0x00
#define BMP388_CHIP_ID_VAL    0x50
#define BMP388_REG_DATA       0x04
#define BMP388_REG_PWR_CTRL   0x1B
#define BMP388_REG_OSR        0x1C
#define BMP388_REG_ODR        0x1D
#define BMP388_REG_CONFIG     0x1F
#define BMP388_REG_CALIB_DATA 0x31
#define BMP388_REG_CMD        0x7E
#define BMP388_CMD_SOFTRESET  0xB6

#define BMP388_I2C_TIMEOUT_MS 50

typedef struct {
    bool initialized;
    double par_t1, par_t2, par_t3;
    double par_p1, par_p2, par_p3, par_p4, par_p5, par_p6;
    double par_p7, par_p8, par_p9, par_p10, par_p11;
} BMP388_Calib_t;

static BMP388_Calib_t s_calib[2] = {0};

static bool bmp388_init_one(uint8_t addr_7bit, BMP388_Calib_t *cal)
{
    uint16_t dev_addr = (uint16_t)(addr_7bit << 1);
    uint8_t chip_id = 0;

    cal->initialized = false;

    // 1. Verificar CHIP_ID (debe ser 0x50)
    if (HAL_I2C_Mem_Read(&hi2c1, dev_addr, BMP388_REG_CHIP_ID, I2C_MEMADD_SIZE_8BIT,
                         &chip_id, 1, BMP388_I2C_TIMEOUT_MS) != HAL_OK) {
        return false;
    }
    if (chip_id != BMP388_CHIP_ID_VAL) {
        return false;
    }

    // 2. Soft reset
    uint8_t cmd = BMP388_CMD_SOFTRESET;
    if (HAL_I2C_Mem_Write(&hi2c1, dev_addr, BMP388_REG_CMD, I2C_MEMADD_SIZE_8BIT,
                          &cmd, 1, BMP388_I2C_TIMEOUT_MS) != HAL_OK) {
        return false;
    }
    HAL_Delay(10);

    // 3. Leer los 21 bytes de calibración de fábrica (0x31..0x45)
    uint8_t reg[21];
    if (HAL_I2C_Mem_Read(&hi2c1, dev_addr, BMP388_REG_CALIB_DATA, I2C_MEMADD_SIZE_8BIT,
                         reg, 21, BMP388_I2C_TIMEOUT_MS) != HAL_OK) {
        return false;
    }

    uint16_t nvm_t1  = (uint16_t)((reg[1] << 8) | reg[0]);
    uint16_t nvm_t2  = (uint16_t)((reg[3] << 8) | reg[2]);
    int8_t   nvm_t3  = (int8_t)reg[4];
    int16_t  nvm_p1  = (int16_t)((reg[6] << 8) | reg[5]);
    int16_t  nvm_p2  = (int16_t)((reg[8] << 8) | reg[7]);
    int8_t   nvm_p3  = (int8_t)reg[9];
    int8_t   nvm_p4  = (int8_t)reg[10];
    uint16_t nvm_p5  = (uint16_t)((reg[12] << 8) | reg[11]);
    uint16_t nvm_p6  = (uint16_t)((reg[14] << 8) | reg[13]);
    int8_t   nvm_p7  = (int8_t)reg[15];
    int8_t   nvm_p8  = (int8_t)reg[16];
    int16_t  nvm_p9  = (int16_t)((reg[18] << 8) | reg[17]);
    int8_t   nvm_p10 = (int8_t)reg[19];
    int8_t   nvm_p11 = (int8_t)reg[20];

    cal->par_t1  = (double)nvm_t1 / 0.00390625;                // 2^-8
    cal->par_t2  = (double)nvm_t2 / 1073741824.0;              // 2^30
    cal->par_t3  = (double)nvm_t3 / 281474976710656.0;         // 2^48
    cal->par_p1  = ((double)nvm_p1 - 16384.0) / 1048576.0;     // 2^20
    cal->par_p2  = ((double)nvm_p2 - 16384.0) / 536870912.0;   // 2^29
    cal->par_p3  = (double)nvm_p3 / 4294967296.0;              // 2^32
    cal->par_p4  = (double)nvm_p4 / 137438953472.0;            // 2^37
    cal->par_p5  = (double)nvm_p5 * 8.0;                       // 2^-3
    cal->par_p6  = (double)nvm_p6 / 64.0;                      // 2^6
    cal->par_p7  = (double)nvm_p7 / 256.0;                     // 2^8
    cal->par_p8  = (double)nvm_p8 / 32768.0;                   // 2^15
    cal->par_p9  = (double)nvm_p9 / 281474976710656.0;         // 2^48
    cal->par_p10 = (double)nvm_p10 / 281474976710656.0;        // 2^48
    cal->par_p11 = (double)nvm_p11 / 36893488147419103232.0;   // 2^65

    // 4. Configurar oversampling (presión x4, temp x1), ODR (50 Hz) y filtro IIR (coef 2)
    uint8_t osr = 0x02;
    uint8_t odr = 0x02;
    uint8_t cfg = 0x02;
    uint8_t pwr = 0x33; // press_en=1, temp_en=1, mode=Normal (11)

    if (HAL_I2C_Mem_Write(&hi2c1, dev_addr, BMP388_REG_OSR, I2C_MEMADD_SIZE_8BIT,
                          &osr, 1, BMP388_I2C_TIMEOUT_MS) != HAL_OK) return false;
    if (HAL_I2C_Mem_Write(&hi2c1, dev_addr, BMP388_REG_ODR, I2C_MEMADD_SIZE_8BIT,
                          &odr, 1, BMP388_I2C_TIMEOUT_MS) != HAL_OK) return false;
    if (HAL_I2C_Mem_Write(&hi2c1, dev_addr, BMP388_REG_CONFIG, I2C_MEMADD_SIZE_8BIT,
                          &cfg, 1, BMP388_I2C_TIMEOUT_MS) != HAL_OK) return false;
    if (HAL_I2C_Mem_Write(&hi2c1, dev_addr, BMP388_REG_PWR_CTRL, I2C_MEMADD_SIZE_8BIT,
                          &pwr, 1, BMP388_I2C_TIMEOUT_MS) != HAL_OK) return false;

    cal->initialized = true;
    return true;
}

bool DRV_BARO_Init(void)
{
    bool ok1 = bmp388_init_one(BMP388_BARO1_ADDR, &s_calib[0]);
    bool ok2 = bmp388_init_one(BMP388_BARO2_ADDR, &s_calib[1]);
    return (ok1 && ok2);
}

bool DRV_BARO_Read(uint8_t id_baro, float *presion_mbar, float *temp_c)
{
    if (presion_mbar == NULL || temp_c == NULL) {
        return false;
    }
    if (id_baro != 1 && id_baro != 2) {
        return false;
    }

    uint8_t idx = id_baro - 1;
    uint8_t addr_7bit = (id_baro == 1) ? BMP388_BARO1_ADDR : BMP388_BARO2_ADDR;
    BMP388_Calib_t *cal = &s_calib[idx];

    if (!cal->initialized) {
        return false;
    }

    uint8_t data[6];
    if (HAL_I2C_Mem_Read(&hi2c1, (uint16_t)(addr_7bit << 1), BMP388_REG_DATA,
                         I2C_MEMADD_SIZE_8BIT, data, 6, BMP388_I2C_TIMEOUT_MS) != HAL_OK) {
        return false;
    }

    uint32_t uncomp_press = ((uint32_t)data[2] << 16) | ((uint32_t)data[1] << 8) | data[0];
    uint32_t uncomp_temp  = ((uint32_t)data[5] << 16) | ((uint32_t)data[4] << 8) | data[3];

    // Compensación de temperatura (Bosch BMP388)
    double pd1 = (double)uncomp_temp - cal->par_t1;
    double pd2 = pd1 * cal->par_t2;
    double t_lin = pd2 + (pd1 * pd1) * cal->par_t3;

    // Compensación de presión (en Pascales)
    double out1 = cal->par_p5 + cal->par_p6 * t_lin + cal->par_p7 * (t_lin * t_lin)
                  + cal->par_p8 * (t_lin * t_lin * t_lin);
    double out2 = (double)uncomp_press * (cal->par_p1 + cal->par_p2 * t_lin
                  + cal->par_p3 * (t_lin * t_lin) + cal->par_p4 * (t_lin * t_lin * t_lin));
    double p_sq = (double)uncomp_press * (double)uncomp_press;
    double out3 = p_sq * (cal->par_p9 + cal->par_p10 * t_lin)
                  + (p_sq * (double)uncomp_press) * cal->par_p11;

    double press_pa = out1 + out2 + out3;

    *temp_c = (float)t_lin;
    *presion_mbar = (float)(press_pa / 100.0); // Pa -> mbar (hPa)

    // Mientras no esté conectado el hardware real o la librería de Bosch,
    // devolvemos false para que el banco de pruebas detecte de verdad si lee o no.
    (void)addr;
    return false;
}