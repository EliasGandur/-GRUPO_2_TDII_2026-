/*
 * API_GPIO.h
 *
 *  Created on: oct 29, 2026 //proyecto final//
 *      Author: Gandur Elias , Gandur Solana , Gandur Juan Ignacio.
 */

#ifndef API_GPIO_H_
#define API_GPIO_H_

//------Bibliotecas-----//

#include "stm32f4xx_hal.h"
#include <stdbool.h>
#include "API_BME280.h"

//---------------------//
extern int sistema_estado;
typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
} led_t;
typedef bool buttonStatus_t;

//---declaramos las funciones a utilizar y algunas por si las dudas---//

void LEDencendido_GPIO(led_t LDx);
void LEDapagado_GPIO(led_t LDx);
void LEDtoggle_GPIO(led_t LDx);
buttonStatus_t readButton_GPIO(void);

// Lectura de pulsadores

bool read_temp_pin(void);
bool read_hum_pin(void);
bool read_pres_pin(void);
bool read_general_pin(void);

// Acciones de los pulsadores

void onTempPressed(void);
void onHumPressed(void);
void onPresPressed(void);
void onGeneralPressed(void);

//

void BT_Init(UART_HandleTypeDef *huart);
void Relay_Init(void);
void Relay_CheckAndControl(float temperatura_actual, float umbral);


//----------------------------------------//

#endif /* API_GPIO_H_ */
