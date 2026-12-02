#ifndef DRV_IMU_H
#define DRV_IMU_H

#include <stdbool.h>

bool DRV_IMU_Init(void);

bool DRV_IMU_ReadAccel(float *ax, float *ay, float *az);

bool DRV_IMU_ReadGyro(float *gx, float *gy, float *gz);

#endif