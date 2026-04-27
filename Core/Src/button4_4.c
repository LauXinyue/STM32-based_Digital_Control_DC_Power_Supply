#include "button4_4.h"
#include "main.h"
#include <string.h>
#include <stdlib.h>

// 定义按键矩阵结构
struct IO_PORT
{
    GPIO_TypeDef *GPIO_x;
    uint16_t GPIO_pin;
};

// 按键行输出引脚定义
static struct IO_PORT KEY_OUT[4] = {
    {BUTTON_ROW1_GPIO_Port, BUTTON_ROW1_Pin},
    {BUTTON_ROW2_GPIO_Port, BUTTON_ROW2_Pin},
    {BUTTON_ROW3_GPIO_Port, BUTTON_ROW3_Pin},
    {BUTTON_ROW4_GPIO_Port, BUTTON_ROW4_Pin}
};

// 按键列输入引脚定义
static struct IO_PORT KEY_IN[4] = {
    {BUTTON_COL1_GPIO_Port, BUTTON_COL1_Pin},
    {BUTTON_COL2_GPIO_Port, BUTTON_COL2_Pin},
    {BUTTON_COL3_GPIO_Port, BUTTON_COL3_Pin},
    {BUTTON_COL4_GPIO_Port, BUTTON_COL4_Pin}
};

// 按键状态数组
static uint8_t key[4][4];

// 输入缓冲区相关变量
static char input_buffer[16];
static uint8_t buffer_index = 0;
static uint8_t decimal_entered = 0;

// ******** 修复1：删除局部on_off_state，改用外部全局变量 ********
extern uint8_t on_off_state; // 引用main.c中的全局状态变量

// 非阻塞按键处理函数
uint8_t Button4_4_ProcessInput(void);
void Button4_4_StartInput(uint8_t input_type);
void Button4_4_EndInput(void);
uint8_t Button4_4_IsInputMode(void);

/**
  * @brief 按键初始化函数
  */
void Button4_4_Init(void)
{
    // 设置所有行输出为高电平（默认状态）
    for(uint8_t i = 0; i < 4; i++)
    {
        HAL_GPIO_WritePin(KEY_OUT[i].GPIO_x, KEY_OUT[i].GPIO_pin, GPIO_PIN_SET);
    }

    // 初始化按键状态数组
    for(uint8_t i = 0; i < 4; i++)
    {
        for(uint8_t j = 0; j < 4; j++)
        {
            key[i][j] = 0;
        }
    }

    // 初始化输入缓冲区
    memset(input_buffer, 0, sizeof(input_buffer));
    buffer_index = 0;
    decimal_entered = 0;
    // 初始化全局On/Off状态为关闭
    on_off_state = 0;
}

/**
  * @brief 简单的延时函数
  * @param ms: 延时毫秒数
  */
static void button_delay(uint32_t ms)
{
    HAL_Delay(ms);
}

/**
  * @brief 4x4矩阵按键扫描函数
  * @retval 按下的按键编号，无按键按下返回16
  */
int Button4_4_Scan(void)
{
    uint8_t i, j;

    // 扫描所有行
    for(i = 0; i < 4; i++)
    {
        HAL_Delay(5);
        // 将当前行设置为低电平
        HAL_GPIO_WritePin(KEY_OUT[i].GPIO_x, KEY_OUT[i].GPIO_pin, GPIO_PIN_RESET);

        // 扫描所有列
        for(j = 0; j < 4; j++)
        {
            button_delay(5);
            // 读取列引脚状态
            if(HAL_GPIO_ReadPin(KEY_IN[j].GPIO_x, KEY_IN[j].GPIO_pin) == GPIO_PIN_RESET)
            {
                key[i][j] = 1;
            }
            else
            {
                key[i][j] = 0;
            }
        }

        // 将当前行恢复为高电平
        HAL_GPIO_WritePin(KEY_OUT[i].GPIO_x, KEY_OUT[i].GPIO_pin, GPIO_PIN_SET);
    }

    // 根据按键状态返回对应的键值
    if(key[0][0]==1) return 14; //"*"，小数点
    else if(key[0][1]==1) return 0;
    else if(key[0][2]==1) return 15;//"#"，结束符号
    else if(key[0][3]==1) return 13;//D，On/Off标识
    else if(key[1][0]==1) return 7;
    else if(key[1][1]==1) return 8;
    else if(key[1][2]==1) return 9;
    else if(key[1][3]==1) return 12;//C
    else if(key[2][0]==1) return 4;
    else if(key[2][1]==1) return 5;
    else if(key[2][2]==1) return 6;
    else if(key[2][3]==1) return 11;//B
    else if(key[3][0]==1) return 1;
    else if(key[3][1]==1) return 2;
    else if(key[3][2]==1) return 3;
    else if(key[3][3]==1) return 10;//A
    else return 16;
}

/**
  * @brief 处理按键输入并更新缓冲区
  * @param key_value: 扫描到的按键值
  */
static void ProcessKeyInput(int key_value)
{
    // 数字键0-9
    if(key_value >= 0 && key_value <= 9)
    {
        if(buffer_index < sizeof(input_buffer) - 1)
        {
            // 检查小数点后位数限制（最多2位）
            if(decimal_entered)
            {
                char *decimal_point = strchr(input_buffer, '.');
                if(decimal_point && (buffer_index - (decimal_point - input_buffer)) < 3)
                {
                    input_buffer[buffer_index++] = '0' + key_value;
                }
            }
            else
            {
                input_buffer[buffer_index++] = '0' + key_value;
            }
        }
    }
    // 小数点键（*）
    else if(key_value == 14 && !decimal_entered)
    {
        if(buffer_index < sizeof(input_buffer) - 1)
        {
            input_buffer[buffer_index++] = '.';
            decimal_entered = 1;
        }
    }
    // 退格键（C-不是Backspace）
    else if(key_value == 12)
    {
        if(buffer_index > 0)
        {
            buffer_index--;
            if(input_buffer[buffer_index] == '.')
            {
                decimal_entered = 0;
            }
            input_buffer[buffer_index] = '\0';
        }
    }
}

/**
  * @brief 获取On/Off状态
  * @retval 当前On/Off状态 (0:关闭, 1:开启)
  */
uint8_t Button4_4_GetOnOffState(void)
{
    return on_off_state; // 返回全局变量
}

/**
  * @brief 设置On/Off状态
  * @param state: 要设置的状态 (0:关闭, 1:开启)
  */
void Button4_4_SetOnOffState(uint8_t state)
{
    on_off_state = state; // 更新全局变量
}

/**
  * @brief 检测On/Off按键是否按下
  * @retval 1:按键按下并切换状态, 0:未按下
  * @note 修复：增加按键释放检测，避免多次触发
  */
uint8_t Button4_4_CheckOnOffPressed(void)
{
    static uint8_t last_state = 0;
    static uint32_t last_press_time = 0;
    uint32_t current_time = HAL_GetTick();

    int key_value = Button4_4_Scan();

    if(key_value == 13) // D键（On/Off）
    {
        // 防连按 + 上升沿检测
        if(!last_state && (current_time - last_press_time > 200))
        {
            last_state = 1;
            last_press_time = current_time;

            // 切换全局状态
            on_off_state = !on_off_state;

            // 等待按键释放（关键：避免多次触发）
            while(Button4_4_Scan() == 13)
            {
                HAL_Delay(10);
            }
            return 1;
        }
    }
    else
    {
        last_state = 0;
    }

    return 0;
}

/**
  * @brief 从键盘获取浮点数输入
  * @retval 输入的浮点数值
  * @note 此函数会阻塞直到用户按下"#"确认键
  */
float Button4_4_GetFloat(void)
{
    int key_value;
    uint8_t input_complete = 0;

    // 重置输入状态
    memset(input_buffer, 0, sizeof(input_buffer));
    buffer_index = 0;
    decimal_entered = 0;

    while(!input_complete)
    {
        key_value = Button4_4_Scan();

        if(key_value != 16) // 16表示无按键按下
        {
            HAL_Delay(200); // 按键去抖

            // 确认键（#）
            if(key_value == 15)
            {
                input_complete = 1;
            }
            else
            {
                ProcessKeyInput(key_value);
            }

            // 等待按键释放
            while(Button4_4_Scan() != 16)
            {
                HAL_Delay(10);
            }
            HAL_Delay(50);
        }

        HAL_Delay(10);
    }

    // 转换字符串为浮点数
    if(strlen(input_buffer) > 0)
    {
        return atof(input_buffer);
    }
    else
    {
        return 0.0f;
    }
}

/**
  * @brief 获取当前输入缓冲区的字符串（用于显示）
  * @retval 输入缓冲区的字符串
  */
const char* Button4_4_GetInputString(void)
{
    return input_buffer;
}

/**
  * @brief 清除输入缓冲区
  */
void Button4_4_ClearInput(void)
{
    memset(input_buffer, 0, sizeof(input_buffer));
    buffer_index = 0;
    decimal_entered = 0;
}
