/*
 * API_Debounce.c
 *
 * Created on: oct 1, 2026
 * Author: Gandur Elias , Gandur Solana , Gandur Juan Ignacio.
 */
#include "API_Debounce.h"
#include "main.h"

// -----------------------Definiciones Privadas-------------------------------//
#define DEBOUNCE_TIME_MS 40
// Función interna para obtener los milisegundos de la HAL
static uint32_t getCurrentMs(void) {
    return HAL_GetTick();
}

// -----------------Implementación de las Funciones de la API Pública---------//

void debounceFSM_init(debounce_t *pButton, bool (*readPinFunc)(void), void (*pressFunc)(void), void (*releaseFunc)(void)) {
    if (pButton == NULL) return;

    pButton->currentState = BUTTON_UP;
    pButton->startTimeMs = 0;
    pButton->isPressed = false;
    pButton->readKey = readPinFunc;
    pButton->onPressed = pressFunc;
    pButton->onReleased = releaseFunc;
}

void debounceFSM_update(debounce_t *pButton) {
    if (pButton == NULL || pButton->readKey == NULL) return;

    // 1. Leer las entradas usando la función asociada a este botón
    bool currentInput = pButton->readKey();

    // 2. Resolver la lógica de transición de estados y actualizar las salidas.
    switch (pButton->currentState) {
        case BUTTON_UP:
            // Estado estable: Botón Liberado
            if (currentInput == true) {
                // Se detecta presión (posible rebote)
                pButton->currentState = BUTTON_FALLING;
                pButton->startTimeMs = getCurrentMs(); // Cargar el tiempo de inicio
            }
            break;

        case BUTTON_FALLING:
            // Rebote en curso: Esperando 40 ms para confirmar presión
            if (currentInput == false) {
                // Se libera antes de los 40 ms (falso positivo/rebote)
                pButton->currentState = BUTTON_UP;
            } else if ((getCurrentMs() - pButton->startTimeMs) >= DEBOUNCE_TIME_MS) {
                // Botón presionado por 40 ms (Confirmado)
                pButton->currentState = BUTTON_DOWN;
                pButton->isPressed = true;

                // Ejecuta la acción del usuario para la pulsación
                if (pButton->onPressed != NULL) {
                    pButton->onPressed();
                }
            }
            break;

        case BUTTON_DOWN:
            // Estado estable: Botón Presionado
            if (currentInput == false) {
                // Se detecta liberación (posible rebote)
                pButton->currentState = BUTTON_RISING;
                pButton->startTimeMs = getCurrentMs(); // Cargar el tiempo de inicio
            }
            break;

        case BUTTON_RISING:
            // Rebote en curso: Esperando 40 ms para confirmar liberación
            if (currentInput == true) {
                // Se vuelve a presionar antes de los 40 ms (falso positivo/rebote)
                pButton->currentState = BUTTON_DOWN;
            } else if ((getCurrentMs() - pButton->startTimeMs) >= DEBOUNCE_TIME_MS) {
                // Botón liberado por 40 ms (Confirmado)
                pButton->currentState = BUTTON_UP;
                pButton->isPressed = false;

                // Ejecuta la acción del usuario para la liberación
                if (pButton->onReleased != NULL) {
                    pButton->onReleased();
                }
            }
            break;

        default:
            // Estado no válido: Reiniciar MEF
            pButton->currentState = BUTTON_UP;
            pButton->startTimeMs = 0;
            pButton->isPressed = false;
            break;
    }
}

bool debounceFSM_isPressed(debounce_t *pButton) {
    if (pButton == NULL) return false;
    return pButton->isPressed;
}
