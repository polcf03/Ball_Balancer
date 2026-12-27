#include "pid.h"

#define I_TERM_LIMIT    10.0f   // Tope simple para evitar windup excesivo (grados)
#define D_FILTER_ALPHA  0.25f   // Suavizado de la derivada para filtrar ruido del sensor

void PID_Init(PID_t *pid, float kp, float ki, float kd, float out_min, float out_max) {
    pid->kp          = kp;
    pid->ki          = ki;
    pid->kd          = kd;
    pid->out_min     = out_min;
    pid->out_max     = out_max;
    pid->integral    = 0.0f;
    pid->prev_error  = 0.0f;
    pid->d_filtered  = 0.0f;
    pid->initialized = false;
}

float PID_Update(PID_t *pid, float setpoint, float measurement, float dt) {
    float error = setpoint - measurement;

    // 1. Termino Proporcional
    float p_term = pid->kp * error;

    // 2. Termino Integral con limite simple (anti-windup)
    pid->integral += error * dt;
    float i_term = pid->ki * pid->integral;
    if (i_term > I_TERM_LIMIT) {
        i_term = I_TERM_LIMIT;
        pid->integral = (pid->ki != 0.0f) ? (I_TERM_LIMIT / pid->ki) : 0.0f;
    } else if (i_term < -I_TERM_LIMIT) {
        i_term = -I_TERM_LIMIT;
        pid->integral = (pid->ki != 0.0f) ? (-I_TERM_LIMIT / pid->ki) : 0.0f;
    }

    // 3. Termino Derivativo suavizado (evita pico en la primera muestra)
    if (!pid->initialized) {
        pid->prev_error  = error;
        pid->d_filtered  = 0.0f;
        pid->initialized = true;
    } else {
        float deriv = (error - pid->prev_error) / dt;
        pid->d_filtered = (D_FILTER_ALPHA * deriv) + ((1.0f - D_FILTER_ALPHA) * pid->d_filtered);
        pid->prev_error = error;
    }
    float d_term = pid->kd * pid->d_filtered;

    // 4. Suma total y saturacion de salida
    float output = p_term + i_term + d_term;
    if (output > pid->out_max) output = pid->out_max;
    if (output < pid->out_min) output = pid->out_min;

    return output;
}
