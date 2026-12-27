#ifndef PID_H_
#define PID_H_

#include <stdbool.h>

typedef struct {
    float kp;
    float ki;
    float kd;

    float out_min;
    float out_max;

    float integral;
    float prev_error;
    float d_filtered;
    bool  initialized;
} PID_t;

void  PID_Init(PID_t *pid, float kp, float ki, float kd, float out_min, float out_max);
float PID_Update(PID_t *pid, float setpoint, float measurement, float dt);

#endif /* PID_H_ */
