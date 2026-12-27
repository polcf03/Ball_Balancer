#ifndef SHARP_H_
#define SHARP_H_

#include <stdint.h>

void     GPIO_inicializar_sharp(void);
void     ADC_inicializar(void);
uint16_t ADC_conversion(void);
uint16_t ADC_conversion_canal(uint8_t canal);
float    Sharp_medir_distancia_cm(void);

#endif /* SHARP_H_ */
