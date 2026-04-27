#include "encoder.h"
#include "main.h"
#include "stdlib.h"
#include "math.h"

#define ENCODER_VOLTAGE_COUNT_THRESHOLD 1    // 电压编码器计数阈值
#define ENCODER_CURRENT_COUNT_THRESHOLD 1    // 电流编码器计数阈值
#define ENCODER_VOLTAGE_DEBOUNCE_TIME 2      // 电压编码器消抖时间
#define ENCODER_CURRENT_DEBOUNCE_TIME 2      // 电流编码器消抖时间

// 编码器句柄
Encoder_HandleTypeDef hencoder_voltage = {
    .type = ENCODER_TYPE_VOLTAGE,
    .step = 0.05f,
    .min_value = 0.0f,
    .max_value = 12.0f,
    .last_count = 0,
    .last_debounce_time = 0,
    .stable_count = 0,
    .last_direction = 0,
    .limit_reached = 0
};

Encoder_HandleTypeDef hencoder_current = {
    .type = ENCODER_TYPE_CURRENT,
    .step = 0.01f,
    .min_value = 0.0f,
    .max_value = 0.4f,
    .last_count = 0,
    .last_debounce_time = 0,
    .stable_count = 0,
    .last_direction = 0,
    .limit_reached = 0
};

// 优化灵敏度参数（核心修改）
#define ENCODER_DEBOUNCE_TIME 2     // 缩短消抖时间（原8ms→2ms）
#define STABLE_COUNT_THRESHOLD 0    // 无需稳定计数，一次转动即可（原1→0）
#define ENCODER_COUNT_THRESHOLD 1   // 降低计数差值阈值（原3→1）
#define ENCODER_OVERFLOW_THRESHOLD 32760  // 保留溢出预警

// TIM句柄指针
static TIM_HandleTypeDef *voltage_tim = NULL;
static TIM_HandleTypeDef *current_tim = NULL;

/**
  * @brief 编码器初始化
  */
void Encoder_Init(TIM_HandleTypeDef *htim_voltage, TIM_HandleTypeDef *htim_current)
{
    voltage_tim = htim_voltage;
    current_tim = htim_current;

    // 初始化到16位计数中间值
    if (voltage_tim != NULL) {
        __HAL_TIM_SET_COUNTER(voltage_tim, 32768);
        hencoder_voltage.last_count = 32768;
        hencoder_voltage.last_debounce_time = HAL_GetTick();
        hencoder_voltage.stable_count = 0;
        hencoder_voltage.limit_reached = 0;
    }
    if (current_tim != NULL) {
        __HAL_TIM_SET_COUNTER(current_tim, 32768);
        hencoder_current.last_count = 32768;
        hencoder_current.last_debounce_time = HAL_GetTick();
        hencoder_current.stable_count = 0;
        hencoder_current.limit_reached = 0;
    }
}

static void Encoder_ProcessImproved(Encoder_HandleTypeDef *hencoder, TIM_HandleTypeDef *htim, float *set_value)
{
    if (htim == NULL || set_value == NULL) return;

    // 1. 读取计数并处理16位溢出
    int16_t current_count = (int16_t)__HAL_TIM_GET_COUNTER(htim);
    int16_t diff = current_count - hencoder->last_count;

    // 修正溢出
    if (diff > ENCODER_OVERFLOW_THRESHOLD) {
        diff -= 65536;
    } else if (diff < -ENCODER_OVERFLOW_THRESHOLD) {
        diff += 65536;
    }

    // 2. 按编码器类型适配计数阈值
    int count_threshold = (hencoder->type == ENCODER_TYPE_VOLTAGE) ?
                          ENCODER_VOLTAGE_COUNT_THRESHOLD : ENCODER_CURRENT_COUNT_THRESHOLD;
    if (abs(diff) < count_threshold) {
        hencoder->last_count = current_count;
        return;
    }

    // 3. 按编码器类型适配消抖时间
    uint32_t debounce_time = (hencoder->type == ENCODER_TYPE_VOLTAGE) ?
                             ENCODER_VOLTAGE_DEBOUNCE_TIME : ENCODER_CURRENT_DEBOUNCE_TIME;
    uint32_t current_time = HAL_GetTick();
    if (current_time - hencoder->last_debounce_time < debounce_time) {
        hencoder->last_count = current_count;
        return;
    }

    // 4. 方向判断（取消多次验证，一次即可）
    int8_t current_direction = (diff > 0) ? 1 : -1;
    // 无需累计稳定计数，直接判断是否达到门槛（0次即可）
    if (hencoder->stable_count < STABLE_COUNT_THRESHOLD) {
        hencoder->stable_count++;
        hencoder->last_count = current_count;
        return;
    }

    // 5. 极限状态处理（反向操作立即响应）
    if (hencoder->limit_reached) {
        if ((current_direction == -1 && *set_value >= hencoder->max_value) ||
            (current_direction == 1 && *set_value <= hencoder->min_value)) {
            hencoder->limit_reached = 0;  // 反向操作清除限制
        } else {
            hencoder->last_count = current_count;
            return;
        }
    }

    // 6. 更新数值（步进一次）
    /*
    hencoder->last_debounce_time = current_time;
    float new_value = *set_value + (current_direction * hencoder->step);

    // 强制限幅
    if (new_value < hencoder->min_value) {
        new_value = hencoder->min_value;
        hencoder->limit_reached = 1;
    } else if (new_value > hencoder->max_value) {
        new_value = hencoder->max_value;
        hencoder->limit_reached = 1;
    } else {
        hencoder->limit_reached = 0;
    }
    *set_value = roundf(new_value / hencoder->step) * hencoder->step;
    *set_value */

    // 6. 更新数值（步进一次）
    hencoder->last_debounce_time = current_time;
    float new_value = *set_value + (current_direction * hencoder->step);

    // 强制限幅（修复：先限幅再取整）
    new_value = fmaxf(hencoder->min_value, fminf(new_value, hencoder->max_value));
    // 取整到步进值的整数倍
    *set_value = roundf(new_value / hencoder->step) * hencoder->step;

    // 修正极限状态标记
    if (fabs(*set_value - hencoder->min_value) < 0.001f) {
        hencoder->limit_reached = 1;
    } else if (fabs(*set_value - hencoder->max_value) < 0.001f) {
        hencoder->limit_reached = 1;
    } else {
        hencoder->limit_reached = 0;
    }
    *set_value = roundf(new_value / hencoder->step) * hencoder->step;

    // 7. 重置状态
    hencoder->stable_count = 0;
    hencoder->last_count = current_count;
    hencoder->last_direction = current_direction;  // 记录方向，优化连续转动
}

/**
  * @brief 处理电压编码器输入
  */
void Encoder_ProcessVoltage(TIM_HandleTypeDef *htim, float *set_value)
{
    Encoder_ProcessImproved(&hencoder_voltage, htim, set_value);
}

/**
  * @brief 处理电流编码器输入
  */
void Encoder_ProcessCurrent(TIM_HandleTypeDef *htim, float *set_value)
{
    Encoder_ProcessImproved(&hencoder_current, htim, set_value);
}

/**
  * @brief 获取电压步进值
  */
float Encoder_GetVoltageStep(void)
{
    return hencoder_voltage.step;
}

/**
  * @brief 获取电流步进值
  */
float Encoder_GetCurrentStep(void)
{
    return hencoder_current.step;
}

/**
  * @brief 重置编码器状态（键盘输入后调用）
  */
void Encoder_ResetState(void)
{
    if (voltage_tim != NULL) {
        // 重置到中间值，避免溢出判断异常
        __HAL_TIM_SET_COUNTER(voltage_tim, 32768);
        hencoder_voltage.last_count = 32768;
        hencoder_voltage.stable_count = 0;
        hencoder_voltage.limit_reached = 0;
        hencoder_voltage.last_debounce_time = HAL_GetTick();
    }
    if (current_tim != NULL) {
        __HAL_TIM_SET_COUNTER(current_tim, 32768);
        hencoder_current.last_count = 32768;
        hencoder_current.stable_count = 0;
        hencoder_current.limit_reached = 0;
        hencoder_current.last_debounce_time = HAL_GetTick();
    }
}

/**
  * @brief 强制设置编码器计数（同步硬件/软件）
  */
void Encoder_SetCount(Encoder_Type_t type, int16_t count)
{
    if (type == ENCODER_TYPE_VOLTAGE && voltage_tim != NULL) {
        count = count < 1000 ? 32768 : (count > 64535 ? 32768 : count);
        __HAL_TIM_SET_COUNTER(voltage_tim, count);
        hencoder_voltage.last_count = count;
    } else if (type == ENCODER_TYPE_CURRENT && current_tim != NULL) {
        count = count < 1000 ? 32768 : (count > 64535 ? 32768 : count);
        __HAL_TIM_SET_COUNTER(current_tim, count);
        hencoder_current.last_count = count;
    }
}
