#include "stm32f446xx.h"
#include <stdbool.h>
#include <stdio.h>
#include "sharp.h"
#include "pot.h"
#include "servo.h"
#include "pid.h"
#include "i2c.h"
#include "lcd.h"

#define DEFAULT_SETPOINT_CM 10.0f   // Centro del carril de 20 cm
#define LOOP_PERIOD_MS      20U     // 20 ms = 50 Hz exactos por SysTick
#define LOOP_DT_S           0.02f
#define MAX_ANGLE_DEG       50.0f   // Limite de giro del eje del servo (+/- grados)
#define LCD_REFRESH_MS      160U    // Refresco de la linea inferior del LCD
#define BTN_DEBOUNCE_MS     50U     // Antirrebote del boton Start/Stop

// Ganancias PID
#define KP_INIT             5.20f
#define KI_INIT             1.50f
#define KD_INIT             2.90f

// Cambia a 1.0f o -1.0f si el carril inclina hacia el lado contrario
#define SERVO_DIR           (-1.0f)

// Pines de interfaz de usuario (ajusta aqui si cambias el cableado):
// - Boton Start/Stop: PC5 (SW1 en el esquema, a GND -> activo en LOW)
//   (si quieres usar el boton azul de la Nucleo, cambia BTN_PIN a 13U)
// - LED Rojo (STOP):  PA1 (activo en HIGH, con resistencia de 220 Ohm a GND)
// - LED Verde (START): PA4 (activo en HIGH, con resistencia de 220 Ohm a GND)
// - Potenciometro 20k: PB0 (A3, 3.3V y GND en extremos)
#define BTN_PIN             5U
#define LED_RED_PIN         1U
#define LED_GREEN_PIN       4U

// Variables globales para ver en Live Expressions
volatile float dbg_setpoint_cm = DEFAULT_SETPOINT_CM;
volatile float dbg_pos_cm      = 0.0f;
volatile float dbg_angle       = 0.0f;

static volatile uint32_t ms_ticks = 0U;

void SysTick_Handler(void) {
    ms_ticks++;
}

static void UI_Init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN;

    // LED Rojo (PA1) y LED Verde (PA4) como salidas digitales push-pull
    GPIOA->MODER &= ~((3U << (LED_RED_PIN * 2U)) | (3U << (LED_GREEN_PIN * 2U)));
    GPIOA->MODER |=   (1U << (LED_RED_PIN * 2U)) | (1U << (LED_GREEN_PIN * 2U));

    // Boton Start/Stop (PC5) como entrada digital con pull-up interno
    GPIOC->MODER &= ~(3U << (BTN_PIN * 2U));
    GPIOC->PUPDR &= ~(3U << (BTN_PIN * 2U));
    GPIOC->PUPDR |=  (1U << (BTN_PIN * 2U));
}

static void UI_SetLEDs(bool running) {
    if (running) {
        GPIOA->BSRR = (1U << LED_GREEN_PIN) | (1U << (LED_RED_PIN + 16U));
    } else {
        GPIOA->BSRR = (1U << LED_RED_PIN) | (1U << (LED_GREEN_PIN + 16U));
    }
}

static bool UI_ButtonPressed(void) {
    return (GPIOC->IDR & (1U << BTN_PIN)) == 0U;
}

static unsigned int FloatToTenths(float val) {
    if (val <= 0.0f) return 0U;
    unsigned int t = (unsigned int)(val * 10.0f + 0.5f);
    if (t > 999U) t = 999U;
    return t;
}

static void LCD_ShowSetpointOnRow(uint8_t row, float setpoint_cm) {
    char line_buf[17];
    unsigned int sp_t = FloatToTenths(setpoint_cm);
    unsigned int sp_i = sp_t / 10U;
    unsigned int sp_d = sp_t % 10U;
    if (sp_i > 99U) sp_i = 99U;
    snprintf(line_buf, sizeof(line_buf), "Set Point:%2u.%1ucm", sp_i, sp_d);
    LCD_PrintLine(row, line_buf);
}

static void LCD_ShowStopScreen(float setpoint_cm) {
    LCD_PrintLine(0U, "Dale al Start");
    LCD_ShowSetpointOnRow(1U, setpoint_cm);
}

static void LCD_ShowRunningData(float setpoint_cm, float pos_cm) {
    char line_buf[17];
    float error_cm = setpoint_cm - pos_cm;

    unsigned int pos_t = FloatToTenths(pos_cm);
    unsigned int pos_i = pos_t / 10U;
    unsigned int pos_d = pos_t % 10U;
    if (pos_i > 99U) pos_i = 99U;

    float abs_err = (error_cm < 0.0f) ? -error_cm : error_cm;
    char err_sign = (error_cm < 0.0f) ? '-' : '+';
    unsigned int err_t = FloatToTenths(abs_err);
    unsigned int err_i = err_t / 10U;
    unsigned int err_d = err_t % 10U;
    if (err_i > 99U) err_i = 99U;

    if (err_i >= 10U) {
        snprintf(line_buf, sizeof(line_buf), "D:%2u.%1ucm E:%c%2u.%1u",
                 pos_i, pos_d, err_sign, err_i, err_d);
    } else {
        snprintf(line_buf, sizeof(line_buf), "D:%2u.%1ucm E:%c%1u.%1u ",
                 pos_i, pos_d, err_sign, err_i, err_d);
    }
    LCD_PrintLine(1U, line_buf);
}

int main(void) {
    // 0. Habilitar la unidad de coma flotante (FPU) en Cortex-M4
    SCB->CPACR |= (0xFU << 20);

    // Base de tiempo exacta de 1 ms con reloj HSI = 16 MHz
    SysTick_Config(16000U);

    // 1. Inicializar perifericos
    GPIO_inicializar_sharp();
    Pot_Init();
    ADC_inicializar();
    Servo_Init();
    UI_Init();
    I2C1_Init();
    LCD_Init();

    // 2. Inicializar controlador PID y arrancar en estado STOP
    PID_t pid;
    PID_Init(&pid, KP_INIT, KI_INIT, KD_INIT, -MAX_ANGLE_DEG, MAX_ANGLE_DEG);

    bool     is_running         = false;
    bool     last_btn_state     = UI_ButtonPressed();
    uint32_t last_btn_change_ms = ms_ticks;
    uint32_t last_loop_ms       = ms_ticks;
    uint32_t last_lcd_ms        = ms_ticks;
    unsigned int last_shown_sp_t    = 0xFFFFU;

    dbg_setpoint_cm = Pot_ReadSetpoint_cm();
    last_shown_sp_t = FloatToTenths(dbg_setpoint_cm);

    Servo_SetAngle(0.0f);
    UI_SetLEDs(false);
    LCD_ShowStopScreen(dbg_setpoint_cm);

    while (1) {
        uint32_t now = ms_ticks;

        // Lectura del boton Start/Stop con antirrebote
        bool btn_now = UI_ButtonPressed();
        if (btn_now != last_btn_state && (now - last_btn_change_ms) >= BTN_DEBOUNCE_MS) {
            last_btn_change_ms = now;
            last_btn_state     = btn_now;

            if (btn_now) {
                is_running = !is_running;
                UI_SetLEDs(is_running);

                if (is_running) {
                    PID_Init(&pid, KP_INIT, KI_INIT, KD_INIT, -MAX_ANGLE_DEG, MAX_ANGLE_DEG);
                    dbg_setpoint_cm = Pot_ReadSetpoint_cm();
                    dbg_pos_cm      = Sharp_medir_distancia_cm();
                    last_shown_sp_t = FloatToTenths(dbg_setpoint_cm);
                    LCD_ShowSetpointOnRow(0U, dbg_setpoint_cm);
                    LCD_ShowRunningData(dbg_setpoint_cm, dbg_pos_cm);
                    last_loop_ms = now;
                    last_lcd_ms  = now;
                } else {
                    dbg_angle       = 0.0f;
                    dbg_setpoint_cm = Pot_ReadSetpoint_cm();
                    last_shown_sp_t = FloatToTenths(dbg_setpoint_cm);
                    Servo_SetAngle(0.0f);
                    LCD_ShowStopScreen(dbg_setpoint_cm);
                }
            }
        }

        // Actualizacion cada 20 ms (50 Hz)
        if ((now - last_loop_ms) >= LOOP_PERIOD_MS) {
            last_loop_ms = now;

            float setpoint_cm = Pot_ReadSetpoint_cm();
            dbg_setpoint_cm   = setpoint_cm;
            unsigned int sp_t = FloatToTenths(setpoint_cm);

            if (is_running) {
                float pos_cm = Sharp_medir_distancia_cm();
                float angle  = PID_Update(&pid, setpoint_cm, pos_cm, LOOP_DT_S);

                dbg_pos_cm = pos_cm;
                dbg_angle  = angle;

                Servo_SetAngle(SERVO_DIR * angle);

                if (sp_t != last_shown_sp_t) {
                    last_shown_sp_t = sp_t;
                    LCD_ShowSetpointOnRow(0U, setpoint_cm);
                } else if ((now - last_lcd_ms) >= LCD_REFRESH_MS) {
                    last_lcd_ms = now;
                    LCD_ShowRunningData(setpoint_cm, pos_cm);
                }
            } else if (sp_t != last_shown_sp_t) {
                last_shown_sp_t = sp_t;
                LCD_ShowSetpointOnRow(1U, setpoint_cm);
            }
        }
    }
}
