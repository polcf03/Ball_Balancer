# Ball Balancer (STM32F446RE)

Closed-loop control system to balance a ball on a `20 cm` tilting beam, implemented in bare-metal C (CMSIS registers, no HAL) for the **STM32F446RE (NUCLEO-F446RE)** as part of the **IIEIA (Industrial Informatics)** course.

---

## Key Features

- **50 Hz (`20 ms`) PID Control Loop:** hardware-timed via `SysTick` (`HSI = 16 MHz`, hardware FPU enabled).
- **Analog Position Sensing:** Sharp **GP2Y0A41SK0F** infrared distance sensor read via `ADC1` with 16-sample averaging, piecewise linear interpolation, and an EMA filter.
- **Adjustable Set Point (`0.0` – `20.0 cm`):** `20 kΩ` potentiometer (`10.0 cm` at center) with EMA filtering and hysteresis to prevent display flicker.
- **Servo Actuation:** `50 Hz` PWM signal generated on `TIM3_CH1` (`1 µs` resolution).
- **User Interface:**
  - Debounced **Start/Stop** push button (`50 ms`).
  - **Red LED** (`STOP`) and **Green LED** (`START`).
  - **I2C 1602 LCD display** (`I2C1` at `100 kHz`) with automatic address detection (`0x27` or `0x3F`).

---

## Project Structure

```text
Ball_Balancer/
├── README.md
├── docs/
└── firmware/
    └── Ball_Balancer/
        ├── Ball_Balancer.launch        # Debug launch config (Live Expressions enabled)
        ├── STM32F446RETX_FLASH.ld
        ├── STM32F446RETX_RAM.ld
        ├── Startup/
        │   └── startup_stm32f446retx.s
        ├── Inc/
        │   ├── i2c.h                   # I2C1 driver (PB8/PB9)
        │   ├── lcd.h                   # I2C 1602 LCD driver (PCF8574)
        │   ├── pid.h                   # PID controller
        │   ├── pot.h                   # Potentiometer Set Point reader
        │   ├── servo.h                 # Servo PWM driver (TIM3_CH1)
        │   └── sharp.h                 # ADC1 + Sharp sensor linearization
        └── Src/
            ├── i2c.c
            ├── lcd.c
            ├── main.c                  # Main loop, Start/Stop state machine, and UI
            ├── pid.c
            ├── pot.c
            ├── servo.c
            ├── sharp.c
            ├── syscalls.c
            └── sysmem.c
```

---

## Wiring & Pinout (NUCLEO-F446RE)

| Peripheral | Signal | STM32 Pin | Nucleo Header / Notes |
|---|---|---|---|
| **Sharp GP2Y0A41SK0F Sensor** | Analog output | `PA0` (`ADC1_IN0`) | `A0` (`CN8`) — Power sensor with `5V` and `GND` |
| **20 kΩ Potentiometer** | Wiper (center pin) | `PB0` (`ADC1_IN8`) | `A3` (`CN8`) — Outer pins to **`3.3V`** and **`GND`** |
| **Servomotor** | PWM signal (`50 Hz`) | `PA6` (`TIM3_CH1`) | `D12` (`CN5`) — External `5V` supply recommended (shared `GND`) |
| **I2C 1602 LCD** | `SCL` / `SDA` | `PB8` / `PB9` (`I2C1`) | `D15` / `D14` (`CN5`) — Power module with `5V` and `GND` |
| **Start/Stop Button** | Digital input | `PC1` | `A4` (`CN8`) — Connected to `GND` (internal pull-up, active `LOW`) |
| **Red LED (`STOP`)** | Digital output | `PA1` | `A1` (`CN8`) — Active `HIGH` via `220 Ω` resistor to `GND` |
| **Green LED (`START`)** | Digital output | `PA4` | `A2` (`CN8`) — Active `HIGH` via `220 Ω` resistor to `GND` |

> **Power supply note:** connect the outer pins of the potentiometer strictly to **`3.3V`** and **`GND`** (never `5V`) to stay within the STM32 ADC input voltage range.

---

## Operation

The system always boots into **`STOP`** mode for safety:

1. **`STOP` State:**
   - The servo holds the beam horizontal (`0°`).
   - **Red LED** is ON and **Green LED** is OFF.
   - The LCD displays:
     - Line 1: `Dale al Start`
     - Line 2: `Set Point:10.0cm` (updates live as you turn the potentiometer).

2. **`START` State** (pressing the Start/Stop button):
   - Resets the PID controller and switches to **Green LED** ON / **Red LED** OFF.
   - Every `20 ms` (`50 Hz`), reads the Set Point (`pot.c`), measures ball position (`sharp.c`), computes the PID output (`pid.c`), and updates the servo (`servo.c`).
   - The LCD displays:
     - Line 1: `Set Point:10.0cm`
     - Line 2: `D:10.0cm E:+0.0 ` *(measured distance and `setpoint - position` error in cm)*.

3. **Pressing the button again:** returns to `STOP`, levels the beam back to `0°`, and restores the idle screen.

---

## Firmware Details

- **Multi-channel ADC (`Src/sharp.c`, `Src/pot.c`):** `ADC1` clocked at `4 MHz` (`PCLK2 / 4`, `12-bit`), using `84` sample cycles for the Sharp sensor (`PA0`) and `480` cycles for the `20 kΩ` potentiometer (`PB0`). Discards the first conversion whenever switching channels in `SQR3` to clear residual charge on the Sample & Hold capacitor.
- **PID Controller (`Src/pid.c`, `Src/main.c`):**
  - Gains configured in `main.c`: `KP_INIT = 5.20f`, `KI_INIT = 1.50f`, `KD_INIT = 2.90f`, output clamped to `MAX_ANGLE_DEG = 50.0f` (`±50°` at the servo shaft).
  - Integral anti-windup clamp (`I_TERM_LIMIT = 10.0f`) and low-pass derivative filter (`D_FILTER_ALPHA = 0.25f`) to attenuate IR sensor noise.
- **I2C & LCD (`Src/i2c.c`, `Src/lcd.c`):** `I2C1` in Standard Mode (`100 kHz`: `CR2 = 16`, `CCR = 80`, `TRISE = 17`) with automatic bus recovery if `SDA` is stuck low, and non-blocking nibble writes so LCD refreshes never delay the `20 ms` PID loop.

---

## Build & Debug

1. Open **STM32CubeIDE** and import the project from `firmware/Ball_Balancer`.
2. Build the **Debug** configuration (`Ball_Balancer.elf`).
3. Launch a **Debug** session using `Ball_Balancer.launch` (`Live Expressions` pre-enabled) to monitor in real time:
   - `dbg_setpoint_cm`: current potentiometer Set Point (`cm`).
   - `dbg_pos_cm`: filtered ball position (`cm`).
   - `dbg_angle`: PID output angle (`°`).

---

## Quick Calibration Parameters

- **Track physical center offset:** adjust `SENSOR_OFFSET_CM` (`0.3f`) in `firmware/Ball_Balancer/Src/sharp.c`.
- **Beam tilt polarity:** swap `SERVO_DIR` between `(-1.0f)` and `(1.0f)` in `firmware/Ball_Balancer/Src/main.c`.
- **Potentiometer rotation direction:** set `POT_INVERT` (`0` or `1`) in `firmware/Ball_Balancer/Inc/pot.h`.
- **Use the onboard Nucleo blue button (`PC13`):** change `BTN_PIN` from `1U` to `13U` in `firmware/Ball_Balancer/Src/main.c`.
- **PID tuning:** adjust `KP_INIT`, `KI_INIT`, `KD_INIT`, and `MAX_ANGLE_DEG` in `firmware/Ball_Balancer/Src/main.c`.
