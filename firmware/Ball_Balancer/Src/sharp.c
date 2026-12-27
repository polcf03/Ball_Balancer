#include "sharp.h"
#include "stm32f446xx.h"
#include <stdbool.h>

#define VREF_V              3.3f
#define ADC_MAX_COUNTS      4095.0f

// Offset del sensor hasta el inicio del carril (calibrado para que el centro marque 10.0 cm)
#define SENSOR_OFFSET_CM    0.3f
#define TRACK_LENGTH_CM     20.0f

// Sobremuestreo y filtro EMA para reducir el ruido tipico del Sharp analogico
#define SHARP_ADC_SAMPLES   16U
#define SHARP_EMA_ALPHA     0.35f

static float   sharp_filtered_cm = 10.0f;
static bool    sharp_initialized = false;
static uint8_t last_adc_channel  = 0xFFU;

// Tabla voltaje (V) -> distancia (cm) del datasheet GP2Y0A41SK0F (ED-05G101A)
// Ordenada de mayor voltaje (mas cerca) a menor voltaje (mas lejos)
static const float v_table[] = {
    3.10f, 2.30f, 1.65f, 1.30f, 1.05f, 0.90f, 0.78f, 0.65f, 0.55f, 0.48f, 0.42f
};
static const float d_table[] = {
    3.0f,  4.0f,  6.0f,  8.0f,  10.0f, 12.0f, 14.0f, 17.0f, 20.0f, 25.0f, 30.0f
};
#define TABLE_SIZE (sizeof(v_table) / sizeof(v_table[0]))

void GPIO_inicializar_sharp(void) {
    // 1. Habilitar reloj de GPIOA
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    // 2. Configurar PA0 en modo analogico (MODER0 = 11)
    GPIOA->MODER &= ~(3U << 0);
    GPIOA->MODER |=  (3U << 0);

    // 3. Sin pull-up ni pull-down
    GPIOA->PUPDR &= ~(3U << 0);
}

void ADC_inicializar(void) {
    // 1. Habilitar reloj de ADC1
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    // 2. Prescaler del reloj del ADC: PCLK2 / 4 (4 MHz con HSI = 16 MHz)
    ADC->CCR &= ~ADC_CCR_ADCPRE;
    ADC->CCR |=  ADC_CCR_ADCPRE_0;

    // 3. Resolucion 12 bits (por defecto RES = 00), alineacion derecha
    ADC1->CR1 = 0U;
    ADC1->CR2 = 0U;

    // 4. Tiempo de muestreo:
    //    - Canal 0 (PA0, Sharp): 84 ciclos (SMP0 = 100)
    //    - Canal 8 (PB0, Potenciometro 20k): 480 ciclos (SMP8 = 111)
    ADC1->SMPR2 &= ~((7U << 0) | (7U << 24));
    ADC1->SMPR2 |=   (4U << 0) | (7U << 24);

    // 5. Una sola conversion en la secuencia regular, canal 0 por defecto
    ADC1->SQR1 &= ~ADC_SQR1_L;
    ADC1->SQR3 &= ~ADC_SQR3_SQ1;

    // 6. Encender ADC1
    ADC1->CR2 |= ADC_CR2_ADON;
    last_adc_channel = 0xFFU;
}

uint16_t ADC_conversion_canal(uint8_t canal) {
    canal &= 0x1FU;

    if (canal != last_adc_channel) {
        ADC1->SQR3 = (uint32_t)canal;
        last_adc_channel = canal;

        // Descartar primera conversion tras cambiar de canal para estabilizar el S&H
        ADC1->CR2 |= ADC_CR2_SWSTART;
        while ((ADC1->SR & ADC_SR_EOC) == 0U) {
        }
        (void)ADC1->DR;
    }

    ADC1->CR2 |= ADC_CR2_SWSTART;
    while ((ADC1->SR & ADC_SR_EOC) == 0U) {
    }
    return (uint16_t)(ADC1->DR);
}

uint16_t ADC_conversion(void) {
    return ADC_conversion_canal(0U);
}

static float voltaje_a_distancia_cm(float v) {
    if (v >= v_table[0]) {
        return d_table[0];
    }
    if (v <= v_table[TABLE_SIZE - 1]) {
        return d_table[TABLE_SIZE - 1];
    }

    for (uint32_t i = 0; i < (TABLE_SIZE - 1); i++) {
        if (v <= v_table[i] && v >= v_table[i + 1]) {
            float t = (v - v_table[i]) / (v_table[i + 1] - v_table[i]);
            return d_table[i] + t * (d_table[i + 1] - d_table[i]);
        }
    }

    return d_table[TABLE_SIZE - 1];
}

float Sharp_medir_distancia_cm(void) {
    uint32_t sum = 0U;
    for (uint32_t i = 0U; i < SHARP_ADC_SAMPLES; i++) {
        sum += ADC_conversion_canal(0U);
    }

    float raw_avg = (float)sum / (float)SHARP_ADC_SAMPLES;
    float voltaje = (raw_avg / ADC_MAX_COUNTS) * VREF_V;
    float dist_sensor_cm = voltaje_a_distancia_cm(voltaje);

    // Convertir distancia desde el sensor a posicion en el carril (0 a TRACK_LENGTH_CM)
    float pos_cm = dist_sensor_cm - SENSOR_OFFSET_CM;
    if (pos_cm < 0.0f)            pos_cm = 0.0f;
    if (pos_cm > TRACK_LENGTH_CM) pos_cm = TRACK_LENGTH_CM;

    if (!sharp_initialized) {
        sharp_filtered_cm = pos_cm;
        sharp_initialized = true;
    } else {
        sharp_filtered_cm = (SHARP_EMA_ALPHA * pos_cm) + ((1.0f - SHARP_EMA_ALPHA) * sharp_filtered_cm);
    }

    return sharp_filtered_cm;
}
