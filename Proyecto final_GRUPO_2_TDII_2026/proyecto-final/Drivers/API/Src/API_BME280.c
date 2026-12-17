/*
 * API_BME280.c
 *
 * Implementación del driver I2C para BME280 con compensación matemática oficial Bosch.
 */

#include "API_BME280.h"

// Registros principales del BME280
#define BME280_REG_ID          0xD0
#define BME280_REG_RESET       0xE0
#define BME280_REG_CTRL_HUM    0xF2
#define BME280_REG_STATUS      0xF3
#define BME280_REG_CTRL_MEAS   0xF4
#define BME280_REG_CONFIG      0xF5
#define BME280_REG_DATA        0xF7

static I2C_HandleTypeDef *bme_hi2c;

// Parámetros de calibración leídos de la memoria del sensor
typedef struct {
    uint16_t dig_T1;
    int16_t  dig_T2;
    int16_t  dig_T3;
    uint16_t dig_P1;
    int16_t  dig_P2;
    int16_t  dig_P3;
    int16_t  dig_P4;
    int16_t  dig_P5;
    int16_t  dig_P6;
    int16_t  dig_P7;
    int16_t  dig_P8;
    int16_t  dig_P9;
    uint8_t  dig_H1;
    int16_t  dig_H2;
    uint8_t  dig_H3;
    int16_t  dig_H4;
    int16_t  dig_H5;
    int8_t   dig_H6;
} bme280_calib_data_t;

static bme280_calib_data_t calib;
static int32_t t_fine; // Variable global requerida para fórmulas de compensación

// Funciones auxiliares de comunicación I2C
static bool BME280_ReadReg(uint8_t reg, uint8_t *pData, uint16_t size) {
    return (HAL_I2C_Mem_Read(bme_hi2c, BME280_I2C_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, pData, size, HAL_MAX_DELAY) == HAL_OK);
}

static bool BME280_WriteReg(uint8_t reg, uint8_t value) {
    return (HAL_I2C_Mem_Write(bme_hi2c, BME280_I2C_ADDRESS, reg, I2C_MEMADD_SIZE_8BIT, &value, 1, HAL_MAX_DELAY) == HAL_OK);
}

// Lectura de los coeficientes de calibración de fábrica
static void BME280_ReadCalibData(void) {

    // Calibración de Temperatura y Presión (0x88 a 0xA1)
    uint8_t temp_press_calib[26];
    HAL_I2C_Mem_Read(bme_hi2c, BME280_I2C_ADDRESS, 0x88, I2C_MEMADD_SIZE_8BIT, temp_press_calib, 26, HAL_MAX_DELAY);

    calib.dig_T1 = (uint16_t)(((uint16_t)temp_press_calib[1] << 8) | temp_press_calib[0]);
    calib.dig_T2 = (int16_t)(((int16_t)temp_press_calib[3] << 8) | temp_press_calib[2]);
    calib.dig_T3 = (int16_t)(((int16_t)temp_press_calib[5] << 8) | temp_press_calib[4]);

    calib.dig_P1 = (uint16_t)(((uint16_t)temp_press_calib[7] << 8) | temp_press_calib[6]);
    calib.dig_P2 = (int16_t)(((int16_t)temp_press_calib[9] << 8) | temp_press_calib[8]);
    calib.dig_P3 = (int16_t)(((int16_t)temp_press_calib[11] << 8) | temp_press_calib[10]);
    calib.dig_P4 = (int16_t)(((int16_t)temp_press_calib[13] << 8) | temp_press_calib[12]);
    calib.dig_P5 = (int16_t)(((int16_t)temp_press_calib[15] << 8) | temp_press_calib[14]);
    calib.dig_P6 = (int16_t)(((int16_t)temp_press_calib[17] << 8) | temp_press_calib[16]);
    calib.dig_P7 = (int16_t)(((int16_t)temp_press_calib[19] << 8) | temp_press_calib[18]);
    calib.dig_P8 = (int16_t)(((int16_t)temp_press_calib[21] << 8) | temp_press_calib[20]);
    calib.dig_P9 = (int16_t)(((int16_t)temp_press_calib[23] << 8) | temp_press_calib[22]);

    // Calibración de Humedad
    BME280_ReadReg(0xA1, &calib.dig_H1, 1);

    uint8_t hum_calib[7];
    HAL_I2C_Mem_Read(bme_hi2c, BME280_I2C_ADDRESS, 0xE1, I2C_MEMADD_SIZE_8BIT, hum_calib, 7, HAL_MAX_DELAY);

    calib.dig_H2 = (int16_t)(((int16_t)hum_calib[1] << 8) | hum_calib[0]);
    calib.dig_H3 = hum_calib[2];
    calib.dig_H4 = (int16_t)(((int16_t)hum_calib[3] << 4) | (hum_calib[4] & 0x0F));
    calib.dig_H5 = (int16_t)(((int16_t)hum_calib[5] << 4) | ((hum_calib[4] >> 4) & 0x0F));
    calib.dig_H6 = (int8_t)hum_calib[6];
}

bool BME280_Init(I2C_HandleTypeDef *hi2c) {
    bme_hi2c = hi2c;
    uint8_t chip_id = 0;

    // Verificar que el sensor responde y es el BME280 (Chip ID debe ser 0x60)
    if (!BME280_ReadReg(BME280_REG_ID, &chip_id, 1) || chip_id != 0x60) {
        return false;
    }

    // Configurar sobremuestreo y modo Normal
    // Humedad x1 (ctrl_hum debe escribirse antes de ctrl_meas)
    BME280_WriteReg(BME280_REG_CTRL_HUM, 0x01);
    // Temp x1, Presión x1, Modo Normal (0x27)
    BME280_WriteReg(BME280_REG_CTRL_MEAS, 0x27);
    // Configuración de standby y filtro IIR
    BME280_WriteReg(BME280_REG_CONFIG, 0xA0);

    BME280_ReadCalibData();
    return true;
}

// Fórmulas estándar de compensación provistas por Bosch Sensortec
static int32_t BME280_CompensateT(int32_t adc_T) {
    int32_t var1, var2, T;
    var1 = ((((adc_T >> 3) - ((int32_t)calib.dig_T1 << 1))) * ((int32_t)calib.dig_T2)) >> 11;
    var2 = (((((adc_T >> 4) - ((int32_t)calib.dig_T1)) * ((adc_T >> 4) - ((int32_t)calib.dig_T1))) >> 12) * ((int32_t)calib.dig_T3)) >> 14;
    t_fine = var1 + var2;
    T = (t_fine * 5 + 128) >> 8;
    return T;
}

static uint32_t BME280_CompensateP(int32_t adc_P) {
    int64_t var1, var2, p;
    var1 = ((int64_t)t_fine) - 128000;
    var2 = var1 * var1 * (int64_t)calib.dig_P6;
    var2 = var2 + ((var1 * (int64_t)calib.dig_P5) << 17);
    var2 = var2 + (((int64_t)calib.dig_P4) << 35);
    var1 = ((var1 * var1 * (int64_t)calib.dig_P3) >> 8) + ((var1 * (int64_t)calib.dig_P2) << 12);
    var1 = (((int64_t)1 << 47) + var1) * ((int64_t)calib.dig_P1) >> 33;
    if (var1 == 0) return 0;
    p = 1048576 - adc_P;
    p = (((p << 31) - var2) * 3125) / var1;
    var1 = (((int64_t)calib.dig_P9) * (p >> 13) * (p >> 13)) >> 25;
    var2 = (((int64_t)calib.dig_P8) * p) >> 19;
    p = ((p + var1 + var2) >> 8) + (((int64_t)calib.dig_P7) << 4);
    return (uint32_t)p;
}

static uint32_t BME280_CompensateH(int32_t adc_H) {
    int32_t v_x1_u32r;
    v_x1_u32r = (t_fine - ((int32_t)76800));
    v_x1_u32r = (((((adc_H << 14) - (((int32_t)calib.dig_H4) << 20) - (((int32_t)calib.dig_H5) * v_x1_u32r)) +
                 ((int32_t)16384)) >> 15) * (((((((v_x1_u32r * ((int32_t)calib.dig_H6)) >> 10) *
                 (((v_x1_u32r * ((int32_t)calib.dig_H3)) >> 11) + ((int32_t)32768))) >> 10) + ((int32_t)2097152)) *
                 ((int32_t)calib.dig_H2) + 8192) >> 14));
    v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * ((int32_t)calib.dig_H1)) >> 4));
    v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
    v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);
    return (uint32_t)(v_x1_u32r >> 12);
}

bool BME280_ReadData(bme280_data_t *data) {
    uint8_t rx_data[8];

    // Leer los 8 bytes de registros de datos de una sola vez (Presión [0-2], Temp [3-5], Humedad [6-7])
    if (!BME280_ReadReg(BME280_REG_DATA, rx_data, 8)) {
        return false;
    }

    int32_t adc_P = (int32_t)(((uint32_t)rx_data[0] << 12) | ((uint32_t)rx_data[1] << 4) | ((rx_data[2] >> 4) & 0x0F));
    int32_t adc_T = (int32_t)(((uint32_t)rx_data[3] << 12) | ((uint32_t)rx_data[4] << 4) | ((rx_data[5] >> 4) & 0x0F));
    int32_t adc_H = (int32_t)(((uint32_t)rx_data[6] << 8) | rx_data[7]);

    int32_t temp_raw = BME280_CompensateT(adc_T);
    uint32_t press_raw = BME280_CompensateP(adc_P);
    uint32_t hum_raw = BME280_CompensateH(adc_H);

    // Formatear salidas a unidades legibles
    data->temperature = (float)temp_raw / 100.0f;
    data->pressure = (float)press_raw / 256.0f / 100.0f; // Convertir a hPa (mbar)
    data->humidity = (float)hum_raw / 1024.0f;           // Convertir a % RH

    return true;
}

