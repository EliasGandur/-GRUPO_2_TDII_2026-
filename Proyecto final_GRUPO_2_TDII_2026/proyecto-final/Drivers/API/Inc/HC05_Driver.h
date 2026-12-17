/*
 * HC05_Driver.h
 *
 *  Created on: Dec 3, 2026
 *      Author: Gandur.
 */
//hay funciones las cuales no se utilizan pero están por si se desea ampliar la aplicación//

#ifndef HC05_DRIVER_H
#define HC05_DRIVER_H

#include "stm32f4xx_hal.h"
#include "API_BME280.h"
#include <stdint.h>

#define HC05_BUFFER_SIZE 128U

typedef struct
{
    UART_HandleTypeDef *huart;

    uint8_t rx_byte;

    volatile uint16_t head;
    volatile uint16_t tail;

    uint8_t buffer[HC05_BUFFER_SIZE];

    volatile uint32_t overflow;

} HC05_HandleTypeDef;


/* Inicializacion del Bluetooth */

HAL_StatusTypeDef HC05_Init(
    HC05_HandleTypeDef *hc05,
    UART_HandleTypeDef *huart
);


/* Enviar texto al celular */

HAL_StatusTypeDef HC05_SendString(
    HC05_HandleTypeDef *hc05,
    const char *mensaje
);


/* Enviar mediciones del BME280 */

HAL_StatusTypeDef HC05_SendSensorData(
    HC05_HandleTypeDef *hc05,
    const bme280_data_t *data
);


/* Leer un caracter recibido */

uint8_t HC05_Read(
    HC05_HandleTypeDef *hc05,
    uint8_t *dato
);


/* Callback de recepcion */

void HC05_RxCallback(
    HC05_HandleTypeDef *hc05,
    UART_HandleTypeDef *huart
);


/* Recuperacion ante errores UART */

void HC05_ErrorCallback(
    HC05_HandleTypeDef *hc05,
    UART_HandleTypeDef *huart
);

#endif /* API_INC_HC05_DRIVER_H_ */
