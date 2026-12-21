#include "drv_imu.h"
#include "main.h"
#include "spi.h"
#include <stddef.h>

// Registros del STMicroelectronics LSM6DSO32
#define LSM6DSO32_REG_WHO_AM_I  0x0F
#define LSM6DSO32_WHO_AM_I_VAL  0x6C
#define LSM6DSO32_REG_CTRL1_XL  0x10
#define LSM6DSO32_REG_CTRL2_G   0x11
#define LSM6DSO32_REG_CTRL3_C   0x12
#define LSM6DSO32_REG_OUTX_L_G  0x22
#define LSM6DSO32_REG_OUTX_L_A  0x28

#define LSM6DSO32_SPI_TIMEOUT_MS 50

// Factores de conversión según datasheet LSM6DSO32:
// Accel ±32g -> 0.976 mg/LSB -> m/s^2
#define ACCEL_SENS_32G_MS2   (0.000976f * 9.80665f)
// Gyro ±2000 dps -> 70 mdps/LSB -> rad/s
#define GYRO_SENS_2000_RADS  (0.070f * (3.14159265f / 180.0f))

static bool s_imu_ok = false;

static void imu_cs_select(void)
{
    HAL_GPIO_WritePin(SD_CS_GPIO_Port, SD_CS_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_RESET);
}

static void imu_cs_deselect(void)
{
    HAL_GPIO_WritePin(IMU_CS_GPIO_Port, IMU_CS_Pin, GPIO_PIN_SET);
}

static bool imu_write_reg(uint8_t reg, uint8_t val)
{
    uint8_t tx[2];
    tx[0] = reg & 0x7F; // Bit 7 = 0 -> escritura
    tx[1] = val;

    imu_cs_select();
    HAL_StatusTypeDef st = HAL_SPI_Transmit(&hspi1, tx, 2, LSM6DSO32_SPI_TIMEOUT_MS);
    imu_cs_deselect();

    return (st == HAL_OK);
}

static bool imu_read_regs(uint8_t start_reg, uint8_t *buf, uint16_t len)
{
    uint8_t addr = start_reg | 0x80; // Bit 7 = 1 -> lectura

    imu_cs_select();
    HAL_StatusTypeDef st1 = HAL_SPI_Transmit(&hspi1, &addr, 1, LSM6DSO32_SPI_TIMEOUT_MS);
    HAL_StatusTypeDef st2 = HAL_ERROR;
    if (st1 == HAL_OK) {
        st2 = HAL_SPI_Receive(&hspi1, buf, len, LSM6DSO32_SPI_TIMEOUT_MS);
    }
    imu_cs_deselect();

    return (st1 == HAL_OK && st2 == HAL_OK);
}

bool DRV_IMU_Init(void)
{
    s_imu_ok = false;
    imu_cs_deselect();
    HAL_Delay(10);

    uint8_t who_am_i = 0;
    if (!imu_read_regs(LSM6DSO32_REG_WHO_AM_I, &who_am_i, 1)) {
        return false;
    }
    if (who_am_i != LSM6DSO32_WHO_AM_I_VAL) {
        return false;
    }

    // Soft reset (bit 0 de CTRL3_C)
    if (!imu_write_reg(LSM6DSO32_REG_CTRL3_C, 0x01)) {
        return false;
    }
    HAL_Delay(10);

    // BDU = 1 (bit 6), IF_INC = 1 (bit 2) -> 0x44
    if (!imu_write_reg(LSM6DSO32_REG_CTRL3_C, 0x44)) {
        return false;
    }

    // Acelerómetro: 104 Hz (0100), ±32g en LSM6DSO32 (01) -> 0x44
    if (!imu_write_reg(LSM6DSO32_REG_CTRL1_XL, 0x44)) {
        return false;
    }

    // Giroscopio: 104 Hz (0100), ±2000 dps (11) -> 0x4C
    if (!imu_write_reg(LSM6DSO32_REG_CTRL2_G, 0x4C)) {
        return false;
    }

    s_imu_ok = true;
    return true;
}

bool DRV_IMU_ReadAccel(float *ax, float *ay, float *az)
{
    if (!s_imu_ok || ax == NULL || ay == NULL || az == NULL) {
        return false;
    }

    uint8_t raw[6];
    if (!imu_read_regs(LSM6DSO32_REG_OUTX_L_A, raw, 6)) {
        return false;
    }

    int16_t rx = (int16_t)(((uint16_t)raw[1] << 8) | raw[0]);
    int16_t ry = (int16_t)(((uint16_t)raw[3] << 8) | raw[2]);
    int16_t rz = (int16_t)(((uint16_t)raw[5] << 8) | raw[4]);

    *ax = (float)rx * ACCEL_SENS_32G_MS2;
    *ay = (float)ry * ACCEL_SENS_32G_MS2;
    *az = (float)rz * ACCEL_SENS_32G_MS2;

    return true;
}

bool DRV_IMU_ReadGyro(float *gx, float *gy, float *gz)
{
    if (!s_imu_ok || gx == NULL || gy == NULL || gz == NULL) {
        return false;
    }

    uint8_t raw[6];
    if (!imu_read_regs(LSM6DSO32_REG_OUTX_L_G, raw, 6)) {
        return false;
    }

    int16_t rx = (int16_t)(((uint16_t)raw[1] << 8) | raw[0]);
    int16_t ry = (int16_t)(((uint16_t)raw[3] << 8) | raw[2]);
    int16_t rz = (int16_t)(((uint16_t)raw[5] << 8) | raw[4]);

    *gx = (float)rx * GYRO_SENS_2000_RADS;
    *gy = (float)ry * GYRO_SENS_2000_RADS;
    *gz = (float)rz * GYRO_SENS_2000_RADS;

    return true;
}