/*
 * API_BME280.h
 *
 *  Created on: Nov 5, 2026
 *      Author: Windows
 */

#ifndef API_INC_API_BME280_H_
#define API_INC_API_BME280_H_

#include "stm32f4xx_hal.h"
#include <stdbool.h>

#define BME280_I2C_ADDRESS     (0x76 << 1)

// Definición estándar y limpia sin duplicidades
typedef struct {
    float temperature; // En grados Celsius (°C)
    float pressure;    // En hectopascales (hPa)
    float humidity;    // En porcentaje relativo (% RH)
} bme280_data_t;

bool BME280_Init(I2C_HandleTypeDef *hi2c);
bool BME280_ReadData(bme280_data_t *data);

#endif /* API_INC_API_BME280_H_ */
