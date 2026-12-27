#include "pot.h"
#include "sharp.h"
#include "stm32f446xx.h"
#include <stdbool.h>
#include <math.h>

#define POT_ADC_SAMPLES     16U
#define POT_EMA_ALPHA       0.20f
#define POT_HYST_CM         0.15f   // Evita parpadeos en el LCD si no se toca el mando

static float pot_filtered_cm = 10.0f;
static float pot_stable_cm   = 10.0f;
static bool  pot_initialized = false;

void Pot_Init(void) {
    // PB0 (ADC1_IN8) en modo analogico, sin pull-up/pull-down
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

    GPIOB->MODER &= ~(3U << (0U * 2U));
    GPIOB->MODER |=  (3U << (0U * 2U));
    GPIOB->PUPDR &= ~(3U << (0U * 2U));

    pot_initialized = false;
}

float Pot_ReadSetpoint_cm(void) {
    uint32_t sum = 0U;
    for (uint32_t i = 0U; i < POT_ADC_SAMPLES; i++) {
        sum += ADC_conversion_canal(POT_ADC_CHANNEL);
    }

    float norm = ((float)sum / (float)POT_ADC_SAMPLES) / 4095.0f;
#if POT_INVERT
    norm = 1.0f - norm;
#endif

    float raw_cm = POT_MIN_CM + norm * (POT_MAX_CM - POT_MIN_CM);
    if (raw_cm < POT_MIN_CM) raw_cm = POT_MIN_CM;
    if (raw_cm > POT_MAX_CM) raw_cm = POT_MAX_CM;

    if (!pot_initialized) {
        pot_filtered_cm = raw_cm;
        pot_stable_cm   = raw_cm;
        pot_initialized = true;
    } else {
        pot_filtered_cm = (POT_EMA_ALPHA * raw_cm) + ((1.0f - POT_EMA_ALPHA) * pot_filtered_cm);
        if (fabsf(pot_filtered_cm - pot_stable_cm) >= POT_HYST_CM) {
            pot_stable_cm = pot_filtered_cm;
        }
    }

    return pot_stable_cm;
}
