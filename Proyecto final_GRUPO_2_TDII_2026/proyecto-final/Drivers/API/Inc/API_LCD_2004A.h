/*
 * API_LCD_2004A.h
 *
 *  Created on: Nov 5, 2026
 *      Author: Windows
 */

#ifndef API_INC_API_LCD_2004A_H_
#define API_INC_API_LCD_2004A_H_

#include "stm32f4xx_hal.h"
#include <stdbool.h>
#include "API_BME280.h" // Incluimos el sensor aquí directamente (sin redefinir nada)

#define LCD_I2C_ADDRESS     (0x27 << 1)

void LCD_Init(I2C_HandleTypeDef *hi2c);
void LCD_SendCommand(uint8_t cmd);
void LCD_SendData(uint8_t data);
void LCD_SendString(char *str);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Clear(void);
void LCD_Backlight(bool state);

void LCD_UpdateStateView(int current_state, bme280_data_t *data);
#endif /* API_INC_API_LCD_2004A_H_ */
