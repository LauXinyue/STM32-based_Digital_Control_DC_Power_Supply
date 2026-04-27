#ifndef __ENCODER_H
#define __ENCODER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

// 编码器类型定义
typedef enum {
    ENCODER_TYPE_VOLTAGE = 0,
    ENCODER_TYPE_CURRENT
} Encoder_Type_t;

// 编码器句柄结构体
typedef struct {
    Encoder_Type_t type;
    float step;
    float min_value;
    float max_value;
    int16_t last_count;
    uint32_t last_debounce_time;
    int16_t stable_count;
    int8_t last_direction;
    uint8_t limit_reached;  // 新增：是否达到极限值
} Encoder_HandleTypeDef;

// 外部变量声明
extern Encoder_HandleTypeDef hencoder_voltage;
extern Encoder_HandleTypeDef hencoder_current;

// 函数声明
void Encoder_Init(TIM_HandleTypeDef *htim_voltage, TIM_HandleTypeDef *htim_current);
void Encoder_ProcessVoltage(TIM_HandleTypeDef *htim, float *set_value);
void Encoder_ProcessCurrent(TIM_HandleTypeDef *htim, float *set_value);
float Encoder_GetVoltageStep(void);
float Encoder_GetCurrentStep(void);
void Encoder_ResetState(void);
void Encoder_SetCount(Encoder_Type_t type, int16_t count);  // 新增函数

#ifdef __cplusplus
}
#endif

#endif /* __ENCODER_H */
