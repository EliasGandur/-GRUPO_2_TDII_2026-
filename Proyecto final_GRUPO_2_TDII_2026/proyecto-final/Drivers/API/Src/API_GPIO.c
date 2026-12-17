/*
 * API_GPIO.c
 *
 *  Created on: Jul 27, 2026
 *      Author: Gandur Elias , Gandur Solana , Gandur Juan Ignacio.
 */

#include "API_GPIO.h"
#include "main.h"
#include <stdbool.h>
#include <stdio.h>
//---------------------------//

int sistema_estado = 0;

//Desarrollo de las funciones//


void LEDencendido_GPIO(led_t LDx){
	HAL_GPIO_WritePin(LDx.port, LDx.pin, GPIO_PIN_SET);
}

void LEDapagado_GPIO(led_t LDx){
	HAL_GPIO_WritePin(LDx.port, LDx.pin, GPIO_PIN_RESET);
}

void LEDtoggle_GPIO(led_t LDx){
	HAL_GPIO_TogglePin(LDx.port, LDx.pin);
}
buttonStatus_t readButton_GPIO(void)
{
	return HAL_GPIO_ReadPin(button_GPIO_Port, button_Pin) == GPIO_PIN_RESET;
}


bool read_temp_pin(void) {
    return (HAL_GPIO_ReadPin(BOTON_TEMPERATURA_GPIO_Port, BOTON_TEMPERATURA_Pin) == GPIO_PIN_SET);
}

bool read_hum_pin(void) {
    return (HAL_GPIO_ReadPin(BOTON_HUMEDAD_GPIO_Port, BOTON_HUMEDAD_Pin) == GPIO_PIN_SET);
}

bool read_pres_pin(void) {
    return (HAL_GPIO_ReadPin(BOTON_PRESION_GPIO_Port, BOTON_PRESION_Pin) == GPIO_PIN_SET);
}
bool read_general_pin(void) {
    return (HAL_GPIO_ReadPin(BOTON_GENERAL_GPIO_Port, BOTON_GENERAL_Pin) == GPIO_PIN_SET);
}

// Funciones de acción al presionar (cambian el case del switch)
void onTempPressed(void) {
    sistema_estado = 1;
}

void onHumPressed(void) {
    sistema_estado = 2;
}

void onPresPressed(void) {
    sistema_estado = 3;
}

void onGeneralPressed(void) {
    sistema_estado = 0;
}

void BT_Init(UART_HandleTypeDef *huart) {
    // Configuraciones iniciales si hicieran falta
}




void Relay_Init(void) {
    // La configuración física del pin GPIO ya la realiza MX_GPIO_Init() generado por CubeMX.
    // Aquí puedes asegurar un estado inicial seguro (por ejemplo, relé apagado al arrancar).
    HAL_GPIO_WritePin(REL__GPIO_Port, REL__Pin, GPIO_PIN_RESET);
}

void Relay_CheckAndControl(float temperatura_actual, float umbral) {
    if (temperatura_actual >= umbral) {
        // Supera o iguala los X°C -> Activamos el relé
        // cambia GPIO_PIN_SET por GPIO_PIN_RESET).
        HAL_GPIO_WritePin(REL__GPIO_Port, REL__Pin, GPIO_PIN_SET);
    } else {
        // Está por debajo de los X°C -> Desactivamos el relé
        HAL_GPIO_WritePin(REL__GPIO_Port, REL__Pin, GPIO_PIN_RESET);
    }
}



