#include "pwm.h"
#include <math.h>
#include "tim.h"

// PWM参数配置
static PWM_Params_t pwm_params[3] = {
    {3.3f, 0.0f, 1.0f, 0.0f},  // BUCK通道参数
    {3.3f, 0.0f, 1.0f, 0.0f},  // BOOST通道参数
    {3.3f, 0.0f, 1.0f, 0.0f}   // 电流通道参数
};

// 当前占空比存储
static float current_duty[3] = {0.0f, 0.0f, 0.0f};

// PWM初始化
void PWM_Init(void)
{
    // 启动PWM输出
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);

    // 初始化为0输出
    PWM_SetDuty(PWM_CHANNEL_BUCK, 0.0f);
    PWM_SetDuty(PWM_CHANNEL_BOOST, 0.0f);
    PWM_SetDuty(PWM_CHANNEL_CURRENT, 0.0f);
}

// 设置指定通道的电压
void PWM_SetVoltage(PWM_Channel_t channel, float voltage)
{
    PWM_Params_t *params = &pwm_params[channel];

    // 电压范围限制
    if (voltage < params->min_voltage) {
        voltage = params->min_voltage;
    }
    if (voltage > params->max_voltage) {
        voltage = params->max_voltage;
    }

    // 转换为占空比
    float duty_cycle = PWM_VoltageToDuty(voltage, params->max_voltage);

    // 设置占空比
    PWM_SetDuty(channel, duty_cycle);
}

// 设置指定通道的占空比
void PWM_SetDuty(PWM_Channel_t channel, float duty_cycle)
{
    PWM_Params_t *params = &pwm_params[channel];

    // 占空比范围限制
    if (duty_cycle < params->min_duty) {
        duty_cycle = params->min_duty;
    }
    if (duty_cycle > params->max_duty) {
        duty_cycle = params->max_duty;
    }

    // 计算PWM比较值
    uint32_t arr = htim1.Init.Period + 1;  // 自动重装载值
    uint32_t ccr = (uint32_t)(duty_cycle * arr);

    // 设置比较值
    switch (channel) {
        case PWM_CHANNEL_BOOST:
            __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, ccr);
            break;
        case PWM_CHANNEL_CURRENT:
            __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, ccr);
            break;
        case PWM_CHANNEL_BUCK:
            __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, ccr);
            break;
        default:
            break;
    }

    // 保存当前占空比
    current_duty[channel] = duty_cycle;
}

// 获取指定通道的占空比
float PWM_GetDuty(PWM_Channel_t channel)
{
    if (channel >= 0 && channel < 3) {
        return current_duty[channel];
    }
    return 0.0f;
}

// 电压到占空比的转换函数
float PWM_VoltageToDuty(float voltage, float max_voltage)
{
    if (max_voltage <= 0) return 0.0f;

    // 简单的线性转换
    float duty = voltage / max_voltage;

    return duty;
}

// 停止指定通道的PWM输出
void PWM_Stop(PWM_Channel_t channel)
{
    switch (channel) {
        case PWM_CHANNEL_BOOST:
            HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_1);
            break;
        case PWM_CHANNEL_CURRENT:
            HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_2);
            break;
        case PWM_CHANNEL_BUCK:
            HAL_TIM_PWM_Stop(&htim1, TIM_CHANNEL_3);
            break;
        default:
            break;
    }
}

// 启动指定通道的PWM输出
void PWM_Start(PWM_Channel_t channel)
{
    switch (channel) {
        case PWM_CHANNEL_BOOST:
            HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
            break;
        case PWM_CHANNEL_CURRENT:
            HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
            break;
        case PWM_CHANNEL_BUCK:
            HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);
            break;
        default:
            break;
    }
}

// 设置通道参数
void PWM_SetChannelParams(PWM_Channel_t channel, PWM_Params_t params)
{
    if (channel >= 0 && channel < 3) {
        pwm_params[channel] = params;
    }
}
