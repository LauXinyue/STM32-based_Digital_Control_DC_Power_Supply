#ifndef __PWM_H
#define __PWM_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"
#include "tim.h"

// PWM通道定义
typedef enum {
    PWM_CHANNEL_BUCK = 0,   // BUCK电路PWM
    PWM_CHANNEL_BOOST,      // BOOST电路PWM
    PWM_CHANNEL_CURRENT     // 电流控制PWM
} PWM_Channel_t;

// PWM参数结构体
typedef struct {
    float max_voltage;      // 最大输出电压
    float min_voltage;      // 最小输出电压
    float max_duty;         // 最大占空比限制
    float min_duty;         // 最小占空比限制
} PWM_Params_t;

// 函数声明
void PWM_Init(void);
void PWM_SetVoltage(PWM_Channel_t channel, float voltage);
void PWM_SetDuty(PWM_Channel_t channel, float duty_cycle);
float PWM_GetDuty(PWM_Channel_t channel);
float PWM_VoltageToDuty(float voltage, float max_voltage);
void PWM_Stop(PWM_Channel_t channel);
void PWM_Start(PWM_Channel_t channel);
void PWM_SetChannelParams(PWM_Channel_t channel, PWM_Params_t params);

#ifdef __cplusplus
}
#endif

#endif /* __PWM_H */
