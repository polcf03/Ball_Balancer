#ifndef LCD_H_
#define LCD_H_

#include <stdint.h>

// Direccion I2C habitual del modulo PCF8574 (auto-detecta 0x27 o 0x3F en LCD_Init)
#define LCD_I2C_ADDR    0x27U

void LCD_Init(void);
void LCD_Clear(void);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Print(const char *str);
void LCD_PrintLine(uint8_t row, const char *str);

#endif /* LCD_H_ */
