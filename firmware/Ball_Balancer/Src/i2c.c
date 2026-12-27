#include "i2c.h"

#define I2C_TIMEOUT 20000U

static void I2C_DelayShort(void) {
    for (volatile uint32_t d = 0U; d < 100U; d++) {
        __NOP();
    }
}

static bool I2C_WaitFlag(volatile uint32_t *reg, uint32_t flag, bool set) {
    uint32_t t = I2C_TIMEOUT;
    while ((((*reg & flag) != 0U) != set) && --t) {
    }
    return (t > 0U);
}

static void I2C1_ConfigureTiming(void) {
    I2C1->CR1 |=  I2C_CR1_SWRST;
    I2C1->CR1 &= ~I2C_CR1_SWRST;

    // APB1 = 16 MHz (HSI) -> Standard Mode 100 kHz
    I2C1->CR2   = 16U;
    I2C1->CCR   = 80U;
    I2C1->TRISE = 17U;
    I2C1->CR1  |= I2C_CR1_PE;
}

void I2C1_RecoverBus(void) {
    I2C1->CR1 &= ~I2C_CR1_PE;

    // PB8 (SCL) y PB9 (SDA) como salida Open-Drain para generar 9 pulsos de reloj
    GPIOB->MODER   &= ~((3U << (8U * 2U)) | (3U << (9U * 2U)));
    GPIOB->MODER   |=   (1U << (8U * 2U)) | (1U << (9U * 2U));
    GPIOB->OTYPER  |=   (1U << 8U) | (1U << 9U);
    GPIOB->BSRR     =   (1U << 8U) | (1U << 9U);
    I2C_DelayShort();

    for (uint8_t i = 0U; i < 9U; i++) {
        GPIOB->BSRR = GPIO_BSRR_BR8;
        I2C_DelayShort();
        GPIOB->BSRR = GPIO_BSRR_BS8;
        I2C_DelayShort();
    }

    // Condicion STOP manual
    GPIOB->BSRR = GPIO_BSRR_BR9;
    I2C_DelayShort();
    GPIOB->BSRR = GPIO_BSRR_BS8;
    I2C_DelayShort();
    GPIOB->BSRR = GPIO_BSRR_BS9;
    I2C_DelayShort();

    // Restaurar modo Alternate Function
    GPIOB->MODER &= ~((3U << (8U * 2U)) | (3U << (9U * 2U)));
    GPIOB->MODER |=   (2U << (8U * 2U)) | (2U << (9U * 2U));

    I2C1_ConfigureTiming();
}

void I2C1_Init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    // PB8 (SCL) y PB9 (SDA) -> AF4, Open-Drain, Alta velocidad, Pull-up
    GPIOB->MODER   &= ~((3U << (8U * 2U)) | (3U << (9U * 2U)));
    GPIOB->MODER   |=   (2U << (8U * 2U)) | (2U << (9U * 2U));
    GPIOB->OTYPER  |=   (1U << 8U) | (1U << 9U);
    GPIOB->OSPEEDR |=   (3U << (8U * 2U)) | (3U << (9U * 2U));
    GPIOB->PUPDR   &= ~((3U << (8U * 2U)) | (3U << (9U * 2U)));
    GPIOB->PUPDR   |=   (1U << (8U * 2U)) | (1U << (9U * 2U));

    GPIOB->AFR[1] &= ~((0x0FU << ((8U - 8U) * 4U)) | (0x0FU << ((9U - 8U) * 4U)));
    GPIOB->AFR[1] |=   (0x04U << ((8U - 8U) * 4U)) | (0x04U << ((9U - 8U) * 4U));

    I2C1_ConfigureTiming();
    if (I2C1->SR2 & I2C_SR2_BUSY) {
        I2C1_RecoverBus();
    }
}

bool I2C1_WriteByte(uint8_t dev_addr, uint8_t data) {
    if (!I2C_WaitFlag(&I2C1->SR2, I2C_SR2_BUSY, false)) {
        I2C1_RecoverBus();
        if (!I2C_WaitFlag(&I2C1->SR2, I2C_SR2_BUSY, false)) {
            return false;
        }
    }
    I2C1->SR1 &= ~I2C_SR1_AF;

    I2C1->CR1 |= I2C_CR1_START;
    if (!I2C_WaitFlag(&I2C1->SR1, I2C_SR1_SB, true)) {
        return false;
    }

    I2C1->DR = (uint8_t)(dev_addr << 1U);
    if (!I2C_WaitFlag(&I2C1->SR1, I2C_SR1_ADDR, true)) {
        I2C1->CR1 |= I2C_CR1_STOP;
        I2C1->SR1 &= ~I2C_SR1_AF;
        return false;
    }
    (void)I2C1->SR2;

    if (!I2C_WaitFlag(&I2C1->SR1, I2C_SR1_TXE, true)) {
        I2C1->CR1 |= I2C_CR1_STOP;
        return false;
    }

    I2C1->DR = data;
    bool ok = I2C_WaitFlag(&I2C1->SR1, I2C_SR1_BTF, true);
    I2C1->CR1 |= I2C_CR1_STOP;
    if (!ok) {
        I2C1->SR1 &= ~I2C_SR1_AF;
    }
    return ok;
}
