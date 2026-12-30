#ifndef POT_H_
#define POT_H_

// Pin del potenciometro de 20k: PB0 (A3 en Nucleo -> ADC1_IN8)
// Conectar extremos a 3.3V y GND, pin central a PB0
#define POT_ADC_CHANNEL     8U
#define POT_MIN_CM          0.0f
#define POT_MAX_CM          20.0f

// Cambia a 1 si al girar hacia la derecha disminuye en lugar de aumentar
#define POT_INVERT          1

void  Pot_Init(void);
float Pot_ReadSetpoint_cm(void);

#endif /* POT_H_ */
