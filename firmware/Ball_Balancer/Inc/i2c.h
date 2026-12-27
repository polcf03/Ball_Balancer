#ifndef I2C_H_
#define I2C_H_

#include "stm32f446xx.h"
#include <stdint.h>
#include <stdbool.h>

// Inicializa I2C1 en PB8 (SCL) y PB9 (SDA) a 100 kHz (APB1 = 16 MHz)
void I2C1_Init(void);

// Libera el bus I2C1 si algun dispositivo quedo reteniendo SDA
void I2C1_RecoverBus(void);

// Escribe un byte al dispositivo esclavo (direccion de 7 bits)
bool I2C1_WriteByte(uint8_t dev_addr, uint8_t data);

#endif /* I2C_H_ */
