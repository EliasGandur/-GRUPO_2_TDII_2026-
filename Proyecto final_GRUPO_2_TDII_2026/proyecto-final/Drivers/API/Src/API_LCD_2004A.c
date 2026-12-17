/*
 * API_LCD_2004A.c
 *
 *  Created on: Nov 5, 2026
 *      Author: Windows
 */
#include "API_LCD_2004A.h"
#include "API_BME280.h"
#include <stdio.h>
#include "main.h"
//-------------------------------------------//

static int ultimo_estado = -1;

// Definición de pines en el expansor PCF8574//
#define RS_PIN      0x01  // P0
#define RW_PIN      0x02  // P1 (generalmente a GND en estos módulos)
#define EN_PIN      0x04  // P2
#define BL_PIN      0x08  // P3 (Backlight)

#define D4_PIN      0x10  // P4
#define D5_PIN      0x20  // P5
#define D6_PIN      0x40  // P6
#define D7_PIN      0x80  // P7

static I2C_HandleTypeDef *lcd_hi2c;
static uint8_t backlight_state = BL_PIN;

// Función interna para escribir un byte por I2C al expansor
static void LCD_Write_I2C(uint8_t value) {
    uint8_t data = value | backlight_state;
    HAL_I2C_Master_Transmit(lcd_hi2c, LCD_I2C_ADDRESS, &data, 1, HAL_MAX_DELAY);
}

// Envía un pulso en el pin Enable (E) para que el LCD procese el dato
static void LCD_PulseEnable(uint8_t value) {
    LCD_Write_I2C(value | EN_PIN);
    HAL_Delay(1); // Pequeño delay de estabilización
    LCD_Write_I2C(value & ~EN_PIN);
    HAL_Delay(1);
}

// Envía un nibble (4 bits) al LCD
static void LCD_Send_Nibble(uint8_t nibble, uint8_t rs) {
    uint8_t data = 0;
    if (nibble & 0x01) data |= D4_PIN;
    if (nibble & 0x02) data |= D5_PIN;
    if (nibble & 0x04) data |= D6_PIN;
    if (nibble & 0x08) data |= D7_PIN;

    if (rs) {
        data |= RS_PIN;
    }

    LCD_PulseEnable(data);
}

// Envía un byte completo dividido en dos partes (modo 4 bits)
static void LCD_SendByte(uint8_t value, uint8_t rs) {
    uint8_t high_nibble = value >> 4;
    uint8_t low_nibble = value & 0x0F;

    LCD_Send_Nibble(high_nibble, rs);
    LCD_Send_Nibble(low_nibble, rs);
}

void LCD_SendCommand(uint8_t cmd) {
    LCD_SendByte(cmd, 0); // RS = 0 para comandos
}

void LCD_SendData(uint8_t data) {
    LCD_SendByte(data, 1); // RS = 1 para datos
}

void LCD_Init(I2C_HandleTypeDef *hi2c) {
    lcd_hi2c = hi2c;

    HAL_Delay(50); // Esperar a que el LCD se energice correctamente

    // Secuencia de inicialización en modo 4 bits según datasheet del HD44780
    LCD_Send_Nibble(0x03, 0);
    HAL_Delay(5);
    LCD_Send_Nibble(0x03, 0);
    HAL_Delay(1);
    LCD_Send_Nibble(0x03, 0);
    HAL_Delay(1);

    // Configurar interfaz de 4 bits
    LCD_Send_Nibble(0x02, 0);
    HAL_Delay(1);

    // Comandos de configuración inicial
    LCD_SendCommand(0x28); // Function set: 4 bits, 2 líneas (soporta 4 líneas con mapeo interno), 5x8 puntos
    LCD_SendCommand(0x0C); // Display ON, Cursor OFF, Blink OFF
    LCD_Clear();           // Limpiar pantalla
    LCD_SendCommand(0x06); // Entry mode set: Incrementa cursor, sin desplazamiento
}

void LCD_Clear(void) {
    LCD_SendCommand(0x01); // Comando Clear Display
    HAL_Delay(2);          // Este comando requiere un poco más de tiempo de procesamiento
}

void LCD_SetCursor(uint8_t row, uint8_t col) {
    // Direcciones base de inicio para cada fila en el LCD 2004A
    // Fila 0: 0x00, Fila 1: 0x40, Fila 2: 0x14, Fila 3: 0x54
    uint8_t row_offsets[] = {0x00, 0x40, 0x14, 0x54};

    if (row > 3) row = 3;

    LCD_SendCommand(0x80 | (row_offsets[row] + col));
}

void LCD_SendString(char *str) {
    while (*str) {
        LCD_SendData((uint8_t)(*str));
        str++;
    }
}

void LCD_Backlight(bool state) {
    if (state) {
        backlight_state = BL_PIN;
    } else {
        backlight_state = 0x00;
    }
    // Actualizar estado enviando un comando nulo con el nuevo estado de luz
    LCD_Write_I2C(0x00);
}

static void LCD_WriteLine(uint8_t row, const char *text)
{
    char linea[21];

    snprintf(linea, sizeof(linea), "%-20.20s", text);

    LCD_SetCursor(row, 0);
    LCD_SendString(linea);
}

void LCD_UpdateStateView(int current_state, bme280_data_t *data)
{
    char buffer[30];

    if (current_state != ultimo_estado)
    {
        ultimo_estado = current_state;
        LCD_Clear();
    }

    switch (current_state)
    {
        case 0: // Monitoreo general

            LCD_WriteLine(0, "== ESTACION BME280 ==");

            snprintf(buffer, sizeof(buffer),
                     "Temperatura:%5.1f C",
                     data->temperature);

            LCD_WriteLine(1, buffer);

            snprintf(buffer, sizeof(buffer),
                     "Humedad:    %5.1f %%",
                     data->humidity);

            LCD_WriteLine(2, buffer);

            snprintf(buffer, sizeof(buffer),
                     "Presion: %7.1f hPa",
                     data->pressure);

            LCD_WriteLine(3, buffer);

            break;


        case 1: // Temperatura
        {
            float dewPoint;

            dewPoint = data->temperature -
                       ((100.0f - data->humidity) / 5.0f);

            LCD_WriteLine(0, "=== TEMPERATURA ===");

            snprintf(buffer, sizeof(buffer),
                     "Actual:     %5.1f C",
                     data->temperature);

            LCD_WriteLine(1, buffer);

            snprintf(buffer, sizeof(buffer),
                     "Rocio:      %5.1f C",
                     dewPoint);

            LCD_WriteLine(2, buffer);

            if (HAL_GPIO_ReadPin(REL__GPIO_Port,
                                 REL__Pin) == GPIO_PIN_SET)
            {
                LCD_WriteLine(3, "Rele: ON  (27.0 C)");
            }
            else
            {
                LCD_WriteLine(3, "Rele: OFF (27.0 C)");
            }

            break;
        }


        case 2: // Presion

            LCD_WriteLine(0, "===== PRESION =====");

            snprintf(buffer, sizeof(buffer),
                     "Actual: %7.1f hPa",
                     data->pressure);

            LCD_WriteLine(1, buffer);

            LCD_WriteLine(2, "Ref.:    1013.0 hPa");

            if (data->pressure > 1013.0f)
            {
                LCD_WriteLine(3, "Sobre la referencia");
            }
            else if (data->pressure < 1013.0f)
            {
                LCD_WriteLine(3, "Bajo la referencia");
            }
            else
            {
                LCD_WriteLine(3, "Igual a referencia");
            }

            break;


        case 3: // Humedad

            LCD_WriteLine(0, "===== HUMEDAD =====");

            snprintf(buffer, sizeof(buffer),
                     "Actual:     %5.1f %%",
                     data->humidity);

            LCD_WriteLine(1, buffer);

            LCD_WriteLine(2, "Rango:      30-70 %");

            if (data->humidity > 70.0f)
            {
                LCD_WriteLine(3, "Ambiente muy humedo");
            }
            else if (data->humidity < 30.0f)
            {
                LCD_WriteLine(3, "Ambiente seco");
            }
            else
            {
                LCD_WriteLine(3, "Ambiente confortable");
            }

            break;


        default:

            LCD_WriteLine(0, "Error de estado");
            LCD_WriteLine(1, "");
            LCD_WriteLine(2, "");
            LCD_WriteLine(3, "");

            break;
    }
}

