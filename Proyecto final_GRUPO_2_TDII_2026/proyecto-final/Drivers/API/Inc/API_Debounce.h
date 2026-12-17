/*
 * API_Debounce.h
 *
 * Created on: oct 1, 2026
 * Author: Gandur Elias , Gandur Solana , Gandur Juan Ignacio.
 */

#ifndef API_INC_API_DEBOUNCE_H_
#define API_INC_API_DEBOUNCE_H_

#include <stdint.h>
#include <stdbool.h>

// -----------------------------------------------------------------------------
//  Definiciones y Tipos de Datos
// -----------------------------------------------------------------------------

typedef enum {
    BUTTON_UP,      // Botón liberado, estado estable.
    BUTTON_FALLING, // Transición de liberado a presionado (rebote en curso).
    BUTTON_DOWN,    // Botón presionado, estado estable.
    BUTTON_RISING   // Transición de presionado a liberado (rebote en curso).
} debounceState_t;

// Estructura para manejar la instancia de cada botón de forma independiente
typedef struct {
    debounceState_t currentState;
    uint32_t startTimeMs;
    bool isPressed;

    // Punteros a funciones (callbacks) específicos para este botón
    bool (*readKey)(void);         // Lee el pin físico del botón
    void (*onPressed)(void);       // Acción al confirmar que se presionó
    void (*onReleased)(void);      // Acción al confirmar que se soltó
} debounce_t;

// -----------------------------------------------------------------------------
//  Funciones de la Interfaz del Driver (API Pública)
// -----------------------------------------------------------------------------

// Inicializa una instancia de la MEF de anti-rebote para un botón específico
void debounceFSM_init(debounce_t *pButton, bool (*readPinFunc)(void), void (*pressFunc)(void), void (*releaseFunc)(void));

// Actualiza la MEF del botón pasado por referencia (llamar periódicamente en el while(1))
void debounceFSM_update(debounce_t *pButton);

// Consulta si el botón está presionado
bool debounceFSM_isPressed(debounce_t *pButton);

#endif /* API_INC_API_DEBOUNCE_H_ */
