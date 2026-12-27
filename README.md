# Ball Balancer (STM32F446RE)

Sistema de control en lazo cerrado para equilibrar una bola sobre un carril basculante de `20 cm`, desarrollado en C *bare-metal* (registros CMSIS, sin HAL) para **STM32F446RE (NUCLEO-F446RE)** en el marco de la asignatura **IIEIA (Informática Industrial)**.

---

## Características principales

- **Control PID a 50 Hz (`20 ms`):** temporizado por hardware mediante `SysTick` (`HSI = 16 MHz`, FPU habilitada).
- **Medida de posición analógica:** sensor infrarrojo Sharp **GP2Y0A41SK0F** leído con `ADC1`, promedio de 16 muestras, interpolación lineal por tramos y filtro EMA.
- **Set Point regulable (`0.0` – `20.0 cm`):** potenciómetro de `20 kΩ` (centro en `10.0 cm`) con filtrado e histéresis para evitar parpadeos.
- **Actuación por servomotor:** señal PWM de `50 Hz` generada por `TIM3_CH1` (`1 µs` de resolución).
- **Interfaz de usuario:**
  - Botón **Start/Stop** con antirrebote (`50 ms`).
  - **LED rojo** (`STOP`) y **LED verde** (`START`).
  - **Pantalla LCD 1602 por I2C** (`I2C1` a `100 kHz`) con auto-detección de dirección (`0x27` o `0x3F`).

---

## Estructura del proyecto

```text
Ball_Balancer/
├── README.md
├── docs/
└── firmware/
    └── Ball_Balancer/
        ├── Ball_Balancer.launch        # Configuración Debug (Live Expressions activado)
        ├── STM32F446RETX_FLASH.ld
        ├── STM32F446RETX_RAM.ld
        ├── Startup/
        │   └── startup_stm32f446retx.s
        ├── Inc/
        │   ├── i2c.h                   # Driver I2C1 (PB8/PB9)
        │   ├── lcd.h                   # Controlador LCD 1602 I2C (PCF8574)
        │   ├── pid.h                   # Controlador PID
        │   ├── pot.h                   # Lectura de Set Point por potenciómetro
        │   ├── servo.h                 # PWM de servo (TIM3_CH1)
        │   └── sharp.h                 # ADC1 + linealización Sharp
        └── Src/
            ├── i2c.c
            ├── lcd.c
            ├── main.c                  # Bucle principal, máquina Start/Stop y UI
            ├── pid.c
            ├── pot.c
            ├── servo.c
            ├── sharp.c
            ├── syscalls.c
            └── sysmem.c
```

---

## Conexiones y mapa de pines (NUCLEO-F446RE)

| Periférico | Señal | Pin STM32 | Conector Nucleo / Notas |
|---|---|---|---|
| **Sensor Sharp GP2Y0A41SK0F** | Salida analógica | `PA0` (`ADC1_IN0`) | `A0` (`CN8`) — Alimentar sensor a `5V` y `GND` |
| **Potenciómetro 20 kΩ** | Cursor (centro) | `PB0` (`ADC1_IN8`) | `A3` (`CN8`) — Extremos a **`3.3V`** y **`GND`** |
| **Servomotor** | Señal PWM (`50 Hz`) | `PA6` (`TIM3_CH1`) | `D12` (`CN5`) — Recomendado `5V` externo (GND común) |
| **LCD 1602 I2C** | `SCL` / `SDA` | `PB8` / `PB9` (`I2C1`) | `D15` / `D14` (`CN5`) — Alimentar a `5V` y `GND` |
| **Botón Start/Stop** | Entrada digital | `PC5` | `CN10` — Conectado a `GND` (pull-up interno, activo en `LOW`) |
| **LED Rojo (`STOP`)** | Salida digital | `PA1` | `A1` (`CN8`) — Activo en `HIGH` con resistencia de `220 Ω` a `GND` |
| **LED Verde (`START`)** | Salida digital | `PA4` | `A2` (`CN8`) — Activo en `HIGH` con resistencia de `220 Ω` a `GND` |

> **Nota de alimentación:** conecta los extremos del potenciómetro exclusivamente a **`3.3V`** y **`GND`** (nunca a `5V`) para respetar el rango de entrada del ADC del STM32.

---

## Funcionamiento

El sistema arranca siempre en estado **`STOP`** por seguridad:

1. **Estado `STOP`:**
   - El servo se mantiene horizontal (`0°`).
   - Se enciende el **LED rojo** y se apaga el verde.
   - El LCD muestra:
     - Línea 1: `Dale al Start`
     - Línea 2: `Set Point:10.0cm` (se actualiza en vivo al girar el potenciómetro).

2. **Estado `START`** (al pulsar el botón Start/Stop):
   - Se reinicia el PID y se cambia a **LED verde** encendido / **LED rojo** apagado.
   - Cada `20 ms` (`50 Hz`) se lee el Set Point (`pot.c`), la posición de la bola (`sharp.c`), se calcula la corrección (`pid.c`) y se actualiza el servo (`servo.c`).
   - El LCD muestra:
     - Línea 1: `Set Point:10.0cm`
     - Línea 2: `D:10.0cm E:+0.0 ` *(distancia medida y error `setpoint - posicion` en cm)*.

3. **Al volver a pulsar el botón:** regresa a `STOP`, nivela el carril a `0°` y vuelve a mostrar la pantalla inicial.

---

## Detalles del firmware

- **ADC multicanal (`Src/sharp.c`, `Src/pot.c`):** `ADC1` a `4 MHz` (`PCLK2 / 4`, `12 bits`), `84` ciclos de muestreo para el Sharp (`PA0`) y `480` ciclos para el potenciómetro de `20 kΩ` (`PB0`). Al cambiar de canal en `SQR3` se descarta la primera lectura para estabilizar el condensador *Sample & Hold*.
- **Controlador PID (`Src/pid.c`, `Src/main.c`):**
  - Ganancias configuradas en `main.c`: `KP_INIT = 5.20f`, `KI_INIT = 1.50f`, `KD_INIT = 2.90f`, límite de salida `MAX_ANGLE_DEG = 50.0f` (`±50°` en eje del servo).
  - Anti-windup en la integral (`I_TERM_LIMIT = 10.0f`) y filtro paso-bajo en la derivada (`D_FILTER_ALPHA = 0.25f`) para atenuar el ruido del sensor infrarrojo.
- **Bus I2C y LCD (`Src/i2c.c`, `Src/lcd.c`):** `I2C1` en modo estándar (`100 kHz`: `CR2 = 16`, `CCR = 80`, `TRISE = 17`) con recuperación automática de bus si `SDA` queda bloqueada y escritura sin retardos bloqueantes por nibble para no retrasar el lazo PID.

---

## Compilación y depuración

1. Abrir **STM32CubeIDE** e importar el proyecto existente en `firmware/Ball_Balancer`.
2. Compilar en configuración **Debug** (`Ball_Balancer.elf`).
3. Ejecutar en modo **Debug** usando `Ball_Balancer.launch` (incluye `Live Expressions` habilitado) para monitorizar en tiempo real:
   - `dbg_setpoint_cm`: Set Point actual del potenciómetro (`cm`).
   - `dbg_pos_cm`: posición filtrada de la bola (`cm`).
   - `dbg_angle`: ángulo de salida calculado por el PID (`°`).

---

## Parámetros rápidos de calibración

- **Centro físico del carril:** ajustar `SENSOR_OFFSET_CM` (`0.3f`) en `firmware/Ball_Balancer/Src/sharp.c`.
- **Sentido de inclinación del carril:** cambiar `SERVO_DIR` entre `(-1.0f)` y `(1.0f)` en `firmware/Ball_Balancer/Src/main.c`.
- **Sentido de giro del potenciómetro:** cambiar `POT_INVERT` (`0` o `1`) en `firmware/Ball_Balancer/Inc/pot.h`.
- **Usar el botón azul integrado de la Nucleo (`PC13`):** cambiar `BTN_PIN` de `5U` a `13U` en `firmware/Ball_Balancer/Src/main.c`.
- **Ajuste del PID:** modificar `KP_INIT`, `KI_INIT`, `KD_INIT` y `MAX_ANGLE_DEG` en `firmware/Ball_Balancer/Src/main.c`.
