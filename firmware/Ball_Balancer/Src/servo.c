#include "servo.h"
#include "stm32f446xx.h"

#define SERVO_CENTER_US     1500.0f   // Pulso neutro (0 grados = carril recto)
#define SERVO_US_PER_DEG    11.11f    // ~1000 us para 90 grados (500 a 2500 us)
#define SERVO_MIN_US        500.0f
#define SERVO_MAX_US        2500.0f

void Servo_Init(void) {
    // 1. Habilitar reloj de GPIOA y TIM3
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    // 2. Configurar PA6 en modo Alternate Function (MODER6 = 10)
    GPIOA->MODER &= ~(3U << 12);
    GPIOA->MODER |=  (2U << 12);

    // 3. Asignar AF2 (TIM3_CH1) a PA6 en AFRL (bits 27:24)
    GPIOA->AFR[0] &= ~(0xFU << 24);
    GPIOA->AFR[0] |=  (2U << 24);

    // 4. Configurar TIM3 a 50 Hz (reloj por defecto HSI = 16 MHz)
    //    16 MHz / (15 + 1) = 1 MHz -> 1 tick = 1 us
    //    ARR = 19999 -> periodo de 20000 us = 20 ms (50 Hz)
    TIM3->PSC = 15U;
    TIM3->ARR = 19999U;

    // 5. Configurar canal 1 en PWM Mode 1 con preload habilitado
    TIM3->CCMR1 &= ~(0xFFU << 0);
    TIM3->CCMR1 |=  (6U << 4) | TIM_CCMR1_OC1PE;

    // 6. Habilitar salida del canal 1
    TIM3->CCER |= TIM_CCER_CC1E;

    // 7. Posición inicial en el centro (0 grados)
    TIM3->CCR1 = (uint32_t)SERVO_CENTER_US;

    // 8. Cargar registros y arrancar el timer
    TIM3->EGR |= TIM_EGR_UG;
    TIM3->CR1 |= TIM_CR1_ARPE | TIM_CR1_CEN;
}

void Servo_SetAngle(float angle_deg) {
    float pulse_us = SERVO_CENTER_US + (angle_deg * SERVO_US_PER_DEG);

    if (pulse_us < SERVO_MIN_US) pulse_us = SERVO_MIN_US;
    if (pulse_us > SERVO_MAX_US) pulse_us = SERVO_MAX_US;

    TIM3->CCR1 = (uint32_t)pulse_us;
}
