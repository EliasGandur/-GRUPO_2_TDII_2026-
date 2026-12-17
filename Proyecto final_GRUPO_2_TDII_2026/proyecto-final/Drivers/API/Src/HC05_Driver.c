/*
 * HC05_Driver.c
 *
 *  Created on: Dec 9, 2026
 *      Author: Windows
 */
#include "HC05_Driver.h"
#include <string.h>
#include <stdio.h>
#include "main.h"

HAL_StatusTypeDef HC05_Init(
    HC05_HandleTypeDef *hc05,
    UART_HandleTypeDef *huart
)
{
    if (hc05 == NULL || huart == NULL)
    {
        return HAL_ERROR;
    }

    memset(hc05, 0, sizeof(*hc05));

    hc05->huart = huart;

    return HAL_UART_Receive_IT(
        huart,
        &hc05->rx_byte,
        1U
    );
}

HAL_StatusTypeDef HC05_SendString(
    HC05_HandleTypeDef *hc05,
    const char *mensaje
)
{
    if (hc05 == NULL ||
        hc05->huart == NULL ||
        mensaje == NULL)
    {
        return HAL_ERROR;
    }

    size_t longitud = strlen(mensaje);

    if (longitud > 65535U)
    {
        return HAL_ERROR;
    }

    if (longitud == 0U)
    {
        return HAL_OK;
    }

    return HAL_UART_Transmit(
        hc05->huart,
        (uint8_t *)mensaje,
        (uint16_t)longitud,
        100U
    );
}

/* Envio de las mediciones del BME280 */

HAL_StatusTypeDef HC05_SendSensorData(
    HC05_HandleTypeDef *hc05,
    const bme280_data_t *data
)
{
    if (hc05 == NULL || data == NULL)
    {
        return HAL_ERROR;
    }

    char mensaje[100];
    uint8_t rele;

      rele = (HAL_GPIO_ReadPin(
          REL__GPIO_Port,
          REL__Pin
      ) == GPIO_PIN_SET) ? 1U : 0U;

    int longitud = snprintf(
        mensaje,
        sizeof(mensaje),
		"%.2f,%.2f,%.2f,%u\n",
        data->temperature,
        data->pressure,
        data->humidity,
		(unsigned int)rele
    );

    if (longitud < 0 ||
        longitud >= (int)sizeof(mensaje))
    {
        return HAL_ERROR;
    }

    return HC05_SendString(hc05, mensaje);
}

uint8_t HC05_Read(
    HC05_HandleTypeDef *hc05,
    uint8_t *dato
)
{
    if (hc05 == NULL || dato == NULL)
    {
        return 0U;
    }

    if (hc05->head == hc05->tail)
    {
        return 0U;
    }

    *dato = hc05->buffer[hc05->tail];

    hc05->tail = (uint16_t)(
        (hc05->tail + 1U) % HC05_BUFFER_SIZE
    );

    return 1U;
}

void HC05_RxCallback(
    HC05_HandleTypeDef *hc05,
    UART_HandleTypeDef *huart
)
{
    if (hc05 == NULL || hc05->huart != huart)
    {
        return;
    }

    uint16_t siguiente = (uint16_t)(
        (hc05->head + 1U) % HC05_BUFFER_SIZE
    );

    if (siguiente != hc05->tail)
    {
        hc05->buffer[hc05->head] =
            hc05->rx_byte;

        hc05->head = siguiente;
    }
    else
    {
        hc05->overflow++;
    }

    (void)HAL_UART_Receive_IT(
        hc05->huart,
        &hc05->rx_byte,
        1U
    );
}

void HC05_ErrorCallback(
    HC05_HandleTypeDef *hc05,
    UART_HandleTypeDef *huart
)
{
    if (hc05 == NULL || hc05->huart != huart)
    {
        return;
    }

    (void)HAL_UART_Receive_IT(
        hc05->huart,
        &hc05->rx_byte,
        1U
    );
}

