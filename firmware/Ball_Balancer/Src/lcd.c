#include "lcd.h"
#include "i2c.h"

#define LCD_BACKLIGHT   0x08U
#define LCD_ENABLE      0x04U
#define LCD_RS          0x01U

static uint8_t detected_addr = LCD_I2C_ADDR;

// Retardo aproximado en ms para reloj HSI = 16 MHz
static void LCD_DelayMs(uint32_t ms) {
    for (volatile uint32_t i = 0U; i < ms * 1600U; i++) {
        __NOP();
    }
}

static void LCD_SendNibble(uint8_t nibble, uint8_t mode) {
    uint8_t data = (nibble & 0xF0U) | mode | LCD_BACKLIGHT;
    // A 100 kHz cada trama I2C tarda ~200 us (>450 ns de pulso EN y >37 us de ejecucion)
    I2C1_WriteByte(detected_addr, (uint8_t)(data | LCD_ENABLE));
    I2C1_WriteByte(detected_addr, (uint8_t)(data & ~LCD_ENABLE));
}

static void LCD_SendByte(uint8_t val, uint8_t mode) {
    LCD_SendNibble((uint8_t)(val & 0xF0U), mode);
    LCD_SendNibble((uint8_t)((val << 4U) & 0xF0U), mode);
}

static void LCD_Command(uint8_t cmd) {
    LCD_SendByte(cmd, 0x00U);
}

void LCD_Init(void) {
    // Auto-deteccion entre 0x27 y 0x3F
    if (!I2C1_WriteByte(0x27U, LCD_BACKLIGHT)) {
        if (I2C1_WriteByte(0x3FU, LCD_BACKLIGHT)) {
            detected_addr = 0x3FU;
        }
    }

    LCD_DelayMs(50U);

    // Secuencia de arranque HD44780 en modo 4 bits
    LCD_SendNibble(0x30U, 0x00U);
    LCD_DelayMs(5U);
    LCD_SendNibble(0x30U, 0x00U);
    LCD_DelayMs(1U);
    LCD_SendNibble(0x30U, 0x00U);
    LCD_DelayMs(1U);
    LCD_SendNibble(0x20U, 0x00U);
    LCD_DelayMs(1U);

    LCD_Command(0x28U); // 4 bits, 2 lineas, fuente 5x8
    LCD_Command(0x0CU); // Display ON, cursor OFF
    LCD_Command(0x06U); // Auto-incremento de cursor
    LCD_Clear();
}

void LCD_Clear(void) {
    LCD_Command(0x01U);
    LCD_DelayMs(2U);
}

void LCD_SetCursor(uint8_t row, uint8_t col) {
    uint8_t row_offsets[] = {0x00U, 0x40U};
    if (row > 1U) row = 1U;
    LCD_Command((uint8_t)(0x80U | (col + row_offsets[row])));
}

void LCD_Print(const char *str) {
    while (*str) {
        LCD_SendByte((uint8_t)(*str++), LCD_RS);
    }
}

void LCD_PrintLine(uint8_t row, const char *str) {
    LCD_SetCursor(row, 0U);
    for (uint8_t col = 0U; col < 16U; col++) {
        char c = (*str != '\0') ? *str++ : ' ';
        LCD_SendByte((uint8_t)c, LCD_RS);
    }
}
