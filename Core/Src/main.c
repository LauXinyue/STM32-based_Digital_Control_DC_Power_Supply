/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2025 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "adc.h"
#include "i2c.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "pwm.h"
#include "button4_4.h"
#include "oled.h"
#include "encoder.h"
#include "math.h"
#include "stdlib.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
// 定义全局变量存储设置值
float set_voltage = 0.0f;
float set_current = 0.0f;
float actual_voltage = 0.0f;
float actual_current = 0.0f;
float actual_BOOST_voltage = 0.0f;
float output_power = 0.0f;
float cal_voltage = 0.00f;
float cal_current = 0.0f;
float actual_show_voltage = 0.0f;
float actual_show_current = 0.0f;
float cal_former_voltage = 0.0f;
double actual_show_former_voltage = 0.0f;
double actual_show_former_current = 0.0f;
// ADC读取相关变量
uint32_t adc_buck_value = 0;
uint32_t adc_boost_value = 0;
uint32_t adc_current_value = 0;

uint8_t input_mode = 0; // 0:无输入, 1:输入电压, 2:输入电流
uint8_t on_off_state = 0;

uint32_t count_voltage = 0;
uint32_t count_current = 0;

char display_buffer[40]; // 显示缓冲区
char display_buffer_actual[40];
char display_buffer_power[40];

// ADC校准参数（根据实际硬件调整）
#define ADC_REF_VOLTAGE 3.3f     // ADC参考电压
#define ADC_RESOLUTION 4095.0f   // 12位ADC分辨率

// 电压分压比（根据实际电阻分压计算）
#define VOLTAGE_DIVIDER_RATIO_BUCK 4.0f
#define VOLTAGE_DIVIDER_RATIO_BOOST 5.0f

// 添加ADC通道定义
#define ADC_BUCK_CHANNEL ADC_CHANNEL_1
#define ADC_BOOST_CHANNEL ADC_CHANNEL_2
#define ADC_CURRENT_CHANNEL ADC_CHANNEL_3

//#define FILTER_SIZE 8  // 滤波窗口大小，可根据需要调整
// 改进的滤波参数
#define MOVING_AVG_SIZE 16       // 移动平均窗口大小
#define MEDIAN_FILTER_SIZE 5     // 中值滤波窗口大小
#define IIR_ALPHA 0.3f           // IIR滤波系数 (0-1, 越小滤波越强)
// 为每个ADC通道创建多级滤波缓冲区
typedef struct {
    uint32_t moving_avg_buffer[MOVING_AVG_SIZE];
    uint32_t median_buffer[MEDIAN_FILTER_SIZE];
    uint32_t moving_avg_index;
    uint32_t median_index;
    uint32_t moving_avg_sum;
    uint32_t iir_filtered;
    uint32_t final_value;
    uint8_t buffer_ready;
} ADC_Filter_t;

ADC_Filter_t adc_buck_filter = {0};
ADC_Filter_t adc_boost_filter = {0};
ADC_Filter_t adc_current_filter = {0};

// 滤波后的ADC值
uint32_t adc_buck_filtered = 0;
uint32_t adc_boost_filtered = 0;
uint32_t adc_current_filtered = 0;

//uint8_t filter_index = 0;  // 当前滤波索引
//uint8_t filter_ready = 0;  // 滤波缓冲区是否已填满
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void UpdateDisplay(uint8_t on_off_state);
void ProcessButtonInput(void);
void ProcessEncoderInput(void);
uint32_t ADC_ReadSingleChannel(uint32_t channel);
void ADC_ReadAllChannels(void);
float ADC_ConvertToVoltage(uint32_t adc_value, float divider_ratio);
float ADC_ConvertToCurrent(uint32_t adc_value);
void ProcessButtonInput_Imporove(void);
// 改进的滤波函数
void ADC_Filter_Init(ADC_Filter_t *filter);
void ADC_ApplyMultiStageFilter(ADC_Filter_t *filter, uint32_t new_value);
void UpdateADCFilters(void);
uint32_t Median_Filter(uint32_t new_value, uint32_t *buffer, uint32_t *index);
uint32_t Moving_Average_Filter(uint32_t new_value, uint32_t *buffer, uint32_t *index, uint32_t *sum, uint32_t size);
uint32_t IIR_Filter(uint32_t new_value, uint32_t *filtered, float alpha);
void BubbleSort(uint32_t *array, uint32_t size);
//float actual_to_theoretical_simple(float x);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  // 上电后不需要复位
  HAL_Delay(100);
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_ADC1_Init();
  MX_I2C1_Init();
  MX_TIM1_Init();
  MX_TIM2_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
  Button4_4_Init();
  ADC_Filter_Init(&adc_buck_filter);
  ADC_Filter_Init(&adc_boost_filter);
  ADC_Filter_Init(&adc_current_filter);
  HAL_TIM_Encoder_Start(&htim2, TIM_CHANNEL_ALL);
  HAL_TIM_Encoder_Start(&htim3, TIM_CHANNEL_ALL);
  Encoder_Init(&htim2, &htim3);

  PWM_Init();
  //Encoder_Init();
  // 初始化为0输出
  PWM_SetDuty(PWM_CHANNEL_BUCK, 0.00f);
  PWM_SetDuty(PWM_CHANNEL_BOOST, 0.00f);
  PWM_SetDuty(PWM_CHANNEL_CURRENT, 0.00f);

  HAL_Delay(20);
  OLED_Init();

  //开机界面
  OLED_NewFrame();
  OLED_PrintString(16, 0, "数控直流电源", &font16x16, OLED_COLOR_NORMAL);
  OLED_PrintString(8, 17, "刘欣悦23211433", &font16x16, OLED_COLOR_NORMAL);
  OLED_PrintString(8, 33, "叶冬青23211170", &font16x16, OLED_COLOR_NORMAL);
  OLED_PrintString(8, 49, "刘明卓23211480", &font16x16, OLED_COLOR_NORMAL);
  OLED_ShowFrame();
  HAL_Delay(2000);

  //初始化显示（没有任何输入时）
  /*
  OLED_NewFrame();
  OLED_PrintString(16, 0, "数控直流电源", &font16x16, OLED_COLOR_NORMAL);
  OLED_PrintString(0, 17, "设: 0.00V 0.00A", &font16x16, OLED_COLOR_NORMAL);
  OLED_PrintString(0, 33, "实: 0.00V 0.00A", &font16x16, OLED_COLOR_NORMAL);
  OLED_PrintString(0, 49, "实际功率:0.00W", &font16x16, OLED_COLOR_NORMAL);
  OLED_ShowFrame();
  */

  HAL_ADCEx_Calibration_Start(&hadc1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  //输入
	  ProcessButtonInput();
	  ProcessEncoderInput();
	  /*
	  if(set_voltage > 12.3)
	  {
		  set_voltage = 0.00f;
		  OLED_NewFrame();
		  sprintf(display_buffer, "设：电压超出范围！ %.2fA", set_current);
		  OLED_PrintString(0, 17, display_buffer, &font16x16, OLED_COLOR_NORMAL);
		  OLED_ShowFrame();
		  HAL_Delay(3000);
	  }
	  else if(set_current > 0.43)
	  {
		  set_current = 0.00f;
		  OLED_NewFrame();
		  sprintf(display_buffer, "设：%.2fV 电流超出范围！", set_voltage);
		  OLED_PrintString(0, 17, display_buffer, &font16x16, OLED_COLOR_NORMAL);
		  OLED_ShowFrame();
		  HAL_Delay(3000);
	  }
	  */
	  ADC_ReadAllChannels();
	  if(set_current > 0.40)
	  {
		  set_current = 0.40;
	  }
	  if(set_voltage > 12.00)
	  {
		  set_voltage = 12.00;
	  }

	  on_off_state = Button4_4_GetOnOffState();

	  // --------检查On/Off按键--------
	  if(on_off_state == 0)
	  {
	      HAL_GPIO_WritePin(LED_CC_GPIO_Port, LED_CC_Pin, GPIO_PIN_RESET);
	      HAL_GPIO_WritePin(LED_CV_GPIO_Port, LED_CV_Pin, GPIO_PIN_RESET);
	  }
	  else
	  {
	      // 恒流状态亮灯
	      if(abs(actual_show_voltage - set_voltage) > 0.2)
	      {
	          HAL_GPIO_WritePin(LED_CC_GPIO_Port, LED_CC_Pin, GPIO_PIN_SET);
	          HAL_GPIO_WritePin(LED_CV_GPIO_Port, LED_CV_Pin, GPIO_PIN_RESET);
	      }
	      // 恒压状态亮灯
	      else
	      {
	          HAL_GPIO_WritePin(LED_CC_GPIO_Port, LED_CC_Pin, GPIO_PIN_RESET);
	          HAL_GPIO_WritePin(LED_CV_GPIO_Port, LED_CV_Pin, GPIO_PIN_SET);
	      }
	  }

	  // --------更新显示--------
	  UpdateDisplay(on_off_state);

	  //0.000613*x^3 + -0.012827*x^2 + 1.120743*x + -0.165683
	  cal_voltage = 0.000613 * set_voltage * set_voltage * set_voltage - 0.012827 * set_voltage * set_voltage + 1.120743 * set_voltage - 0.165683;
	  //x_input = (x_target - 0.0207) / 0.9922
	  //cal_voltage = (cal_former_voltage - 0.0207) / 0.9922;
	  //y = 0.8531x + 0.0133
	  cal_current = (set_current - 0.0133) / 0.8531;

	  //恒流数控
	  PWM_SetVoltage(PWM_CHANNEL_CURRENT, cal_current);

	  //纯BUCK
	  if(cal_voltage < 3)
	  {
		  HAL_GPIO_WritePin(DELAY_V_GPIO_Port, DELAY_V_Pin, GPIO_PIN_SET);
		  PWM_SetVoltage(PWM_CHANNEL_BOOST, 3.3);
		  PWM_SetVoltage(PWM_CHANNEL_BUCK, cal_voltage / 4);
	  }
	  //BUCK+BOOST
	  else if(cal_voltage > 9)
	  {
		  HAL_GPIO_WritePin(DELAY_V_GPIO_Port, DELAY_V_Pin, GPIO_PIN_RESET);
		  //BOOST_OUT = 目标值 + 5
		  //Vboost = 15 + 4.583 * (1.25 - Vdac) = set_voltage + 5
		  PWM_SetVoltage(PWM_CHANNEL_BOOST, 1.25 - (cal_voltage - 10) / 4.583);
		  PWM_SetVoltage(PWM_CHANNEL_BUCK, cal_voltage / 4);
	  }
	  else
	  {
		  HAL_GPIO_WritePin(DELAY_V_GPIO_Port, DELAY_V_Pin, GPIO_PIN_RESET);
		  //Vboost = 15 + 4.583 * (1.25 - Vdac) = set_voltage + 3
		  PWM_SetVoltage(PWM_CHANNEL_BOOST, 1.25 - (cal_voltage - 12) / 4.583);
		  PWM_SetVoltage(PWM_CHANNEL_BUCK, cal_voltage / 4);
	  }

	  // --------检查On/Off按键--------
	  if(Button4_4_CheckOnOffPressed())
	  {
	      HAL_GPIO_TogglePin(DELAY_OnOff_GPIO_Port, DELAY_OnOff_Pin);
	      HAL_GPIO_TogglePin(LED_OnOff_GPIO_Port, LED_OnOff_Pin);
	  }

	  HAL_Delay(10);
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_ADC;
  PeriphClkInit.AdcClockSelection = RCC_ADCPCLK2_DIV6;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void UpdateDisplay(uint8_t on_off_state)
{
    OLED_NewFrame();
    OLED_PrintString(16, 0, "数控直流电源", &font16x16, OLED_COLOR_NORMAL);

    // 设置值显示
    if(input_mode == 1)
    {
        // 输入电压模式，显示实时输入
        sprintf(display_buffer, "设:%sV %.2fA", Button4_4_GetInputString(), set_current);
        OLED_PrintString(0, 17, display_buffer, &font16x16, OLED_COLOR_NORMAL);
    }
    else if(input_mode == 2)
    {
        // 输入电流模式，显示实时输入
        sprintf(display_buffer, "设:%.2fV %sA", set_voltage, Button4_4_GetInputString());
        OLED_PrintString(0, 17, display_buffer, &font16x16, OLED_COLOR_NORMAL);
    }
    else
    {
        // 正常显示模式
        sprintf(display_buffer, "设:%.2fV %.2fA", set_voltage, set_current);
        OLED_PrintString(0, 17, display_buffer, &font16x16, OLED_COLOR_NORMAL);
    }

    if(on_off_state == 0)
    {
    	sprintf(display_buffer, "实:%.2fV %.2fA", 0.00f, 0.00f);
    	OLED_PrintString(0, 33, display_buffer, &font16x16, OLED_COLOR_NORMAL);
    	sprintf(display_buffer, "实际功率:%.2fW", 0.00f);
    	OLED_PrintString(0, 49, display_buffer, &font16x16, OLED_COLOR_NORMAL);
    }
    else
    {
    	sprintf(display_buffer, "实:%.2fV %.2fA", actual_show_voltage, actual_show_current);
    	OLED_PrintString(0, 33, display_buffer, &font16x16, OLED_COLOR_NORMAL);
    	sprintf(display_buffer, "实际功率:%.2fW", output_power);
    	OLED_PrintString(0, 49, display_buffer, &font16x16, OLED_COLOR_NORMAL);
    }

    OLED_ShowFrame();
}

/**
  * @brief 处理按键输入
  */
/*
void ProcessButtonInput(void)
{
    int key_value = Button4_4_Scan();

    if(key_value != 16) // 有按键按下
    {
        HAL_Delay(50); // 按键去抖

        switch(key_value)
        {
            case 10: // A键 - 设置电压
                input_mode = 1;
                Button4_4_ClearInput();
                UpdateDisplay(on_off_state);
                set_voltage = Button4_4_GetFloat();
                input_mode = 0;
                UpdateDisplay(on_off_state);
                break;

            case 11: // B键 - 设置电流
                input_mode = 2;
                Button4_4_ClearInput();
                UpdateDisplay(on_off_state);
                set_current = Button4_4_GetFloat();
                input_mode = 0;
                UpdateDisplay(on_off_state);
                break;

            case 12: // C键 - 退格（在非输入模式下无效）
                break;

            default:
                // 其他按键暂时不处理
                break;
        }

        // 等待按键释放
        while(Button4_4_Scan() != 16)
        {
            HAL_Delay(10);
        }
        HAL_Delay(50);
    }
}
*/
void ProcessButtonInput(void)
{
    int key_value = Button4_4_Scan();

    if(key_value != 16) // 有按键按下
    {
        HAL_Delay(50); // 按键去抖

        switch(key_value)
        {
            case 10: // A键 - 设置电压
                input_mode = 1;
                Button4_4_ClearInput();
                UpdateDisplay(on_off_state);
                set_voltage = Button4_4_GetFloat();
                input_mode = 0;
                Encoder_ResetState(); // 新增：重置编码器状态
                UpdateDisplay(on_off_state);
                break;

            case 11: // B键 - 设置电流
                input_mode = 2;
                Button4_4_ClearInput();
                UpdateDisplay(on_off_state);
                set_current = Button4_4_GetFloat();
                input_mode = 0;
                Encoder_ResetState(); // 新增：重置编码器状态
                UpdateDisplay(on_off_state);
                break;

            case 12: // C键 - 退格（在非输入模式下无效）
                break;

            default:
                // 其他按键暂时不处理
                break;
        }

        // 等待按键释放
        while(Button4_4_Scan() != 16)
        {
            HAL_Delay(10);
        }
        HAL_Delay(50);
    }
}

/**
  * @brief 读取单个ADC通道
  * @param channel: ADC通道
  * @retval ADC转换值
  */
uint32_t ADC_ReadSingleChannel(uint32_t channel)
{
    ADC_ChannelConfTypeDef sConfig = {0};
    uint32_t adc_value = 0;

    // 配置ADC通道
    sConfig.Channel = channel;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_13CYCLES_5;

    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
    {
        Error_Handler();
    }

    // 启动ADC转换
    HAL_ADC_Start(&hadc1);

    // 等待转换完成
    if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)
    {
        adc_value = HAL_ADC_GetValue(&hadc1);
    }

    // 停止ADC转换
    HAL_ADC_Stop(&hadc1);

    return adc_value;
}

/**
  * @brief 读取所有ADC通道
  */
//加二级滤波版本
//修改ADC_ReadAllChannels函数
void ADC_ReadAllChannels(void)
{
    // 读取原始ADC值
    adc_buck_value = ADC_ReadSingleChannel(ADC_BUCK_CHANNEL);
    adc_boost_value = ADC_ReadSingleChannel(ADC_BOOST_CHANNEL);
    adc_current_value = ADC_ReadSingleChannel(ADC_CURRENT_CHANNEL);

    // 应用多级滤波
    UpdateADCFilters();

    // 使用滤波后的值进行转换
    actual_voltage = ADC_ConvertToVoltage(adc_buck_filtered, VOLTAGE_DIVIDER_RATIO_BUCK);
    actual_BOOST_voltage = ADC_ConvertToVoltage(adc_boost_filtered, VOLTAGE_DIVIDER_RATIO_BOOST);
    actual_current = ADC_ConvertToCurrent(adc_current_filtered);
    //acal_current = ADC_ConvertToCurrent(adc_current_value);
    actual_show_voltage = 0.000009 * actual_voltage * actual_voltage * actual_voltage + 0.000112 * actual_voltage * actual_voltage + 0.978895 * actual_voltage + 0.013299;
    actual_show_current = actual_current;
    // 计算功率
    output_power = actual_show_voltage * actual_show_current;
}

/**
  * @brief 将ADC值转换为电压值
  * @param adc_value: ADC原始值
  * @param divider_ratio: 分压比
  * @retval 实际电压值
  */
float ADC_ConvertToVoltage(uint32_t adc_value, float divider_ratio)
{
    float voltage = (adc_value / ADC_RESOLUTION) * ADC_REF_VOLTAGE * divider_ratio;
    return voltage;
}

/**
  * @brief 将ADC值转换为电流值
  * @param adc_value: ADC原始值
  * @retval 实际电流值
  */
float ADC_ConvertToCurrent(uint32_t adc_value)
{
    float current_sense_voltage = (adc_value / ADC_RESOLUTION) * ADC_REF_VOLTAGE;
    float current_sense_voltage_improved = 0.000009 * current_sense_voltage * current_sense_voltage * current_sense_voltage + 0.000112 * current_sense_voltage * current_sense_voltage +  0.978895 * current_sense_voltage + 0.013299;
    //actual_show_current = 0.000009 * actual_current * actual_current * actual_current + 0.000112 * actual_current * actual_current +  0.978895 * actual_current + 0.013299;
    float current = current_sense_voltage / 1.01;
    return current;
}

/**
  * @brief 初始化ADC滤波器
  * @param filter: 滤波器结构体指针
  */
void ADC_Filter_Init(ADC_Filter_t *filter)
{
    memset(filter, 0, sizeof(ADC_Filter_t));
    filter->iir_filtered = 0;
    filter->final_value = 0;
    filter->buffer_ready = 0;
}

/**
  * @brief 冒泡排序函数（用于中值滤波）
  * @param array: 要排序的数组
  * @param size: 数组大小
  */
void BubbleSort(uint32_t *array, uint32_t size)
{
    uint32_t i, j, temp;
    for(i = 0; i < size - 1; i++)
    {
        for(j = 0; j < size - i - 1; j++)
        {
            if(array[j] > array[j + 1])
            {
                temp = array[j];
                array[j] = array[j + 1];
                array[j + 1] = temp;
            }
        }
    }
}

/**
  * @brief 中值滤波
  * @param new_value: 新采样值
  * @param buffer: 滤波缓冲区
  * @param index: 缓冲区索引指针
  * @retval 中值滤波后的值
  */
uint32_t Median_Filter(uint32_t new_value, uint32_t *buffer, uint32_t *index)
{
    uint32_t temp_buffer[MEDIAN_FILTER_SIZE];

    // 更新缓冲区
    buffer[*index] = new_value;
    *index = (*index + 1) % MEDIAN_FILTER_SIZE;

    // 复制到临时数组进行排序
    memcpy(temp_buffer, buffer, sizeof(uint32_t) * MEDIAN_FILTER_SIZE);
    BubbleSort(temp_buffer, MEDIAN_FILTER_SIZE);

    // 返回中值
    return temp_buffer[MEDIAN_FILTER_SIZE / 2];
}

/**
  * @brief 移动平均滤波
  * @param new_value: 新采样值
  * @param buffer: 滤波缓冲区
  * @param index: 缓冲区索引指针
  * @param sum: 累加和指针
  * @param size: 窗口大小
  * @retval 移动平均后的值
  */
uint32_t Moving_Average_Filter(uint32_t new_value, uint32_t *buffer, uint32_t *index, uint32_t *sum, uint32_t size)
{
    // 减去最旧的值，加上最新的值
    *sum = *sum - buffer[*index] + new_value;

    // 更新缓冲区
    buffer[*index] = new_value;
    *index = (*index + 1) % size;

    // 返回平均值
    return *sum / size;
}

/**
  * @brief IIR低通滤波
  * @param new_value: 新采样值
  * @param filtered: 滤波后的值指针
  * @param alpha: 滤波系数
  * @retval IIR滤波后的值
  */
uint32_t IIR_Filter(uint32_t new_value, uint32_t *filtered, float alpha)
{
    if(*filtered == 0)
    {
        // 第一次滤波，直接使用当前值
        *filtered = new_value;
    }
    else
    {
        // IIR滤波公式: y(n) = α * x(n) + (1-α) * y(n-1)
        *filtered = (uint32_t)(alpha * new_value + (1.0f - alpha) * (*filtered));
    }
    return *filtered;
}

/**
  * @brief 应用多级滤波
  * @param filter: 滤波器结构体指针
  * @param new_value: 新采样值
  */
void ADC_ApplyMultiStageFilter(ADC_Filter_t *filter, uint32_t new_value)
{
    uint32_t stage1, stage2, stage3;

    // 第一级：中值滤波（去除脉冲噪声）
    stage1 = Median_Filter(new_value, filter->median_buffer, &filter->median_index);

    // 第二级：移动平均滤波（平滑数据）
    stage2 = Moving_Average_Filter(stage1, filter->moving_avg_buffer,
                                  &filter->moving_avg_index, &filter->moving_avg_sum,
                                  MOVING_AVG_SIZE);

    // 标记缓冲区已准备好
    if(!filter->buffer_ready && filter->moving_avg_index == 0)
    {
        filter->buffer_ready = 1;
    }

    // 第三级：IIR低通滤波（进一步平滑）
    stage3 = IIR_Filter(stage2, &filter->iir_filtered, IIR_ALPHA);

    filter->final_value = stage3;
}

/**
  * @brief 更新所有ADC通道的滤波
  */
void UpdateADCFilters(void)
{
    ADC_ApplyMultiStageFilter(&adc_buck_filter, adc_buck_value);
    ADC_ApplyMultiStageFilter(&adc_boost_filter, adc_boost_value);
    ADC_ApplyMultiStageFilter(&adc_current_filter, adc_current_value);

    adc_buck_filtered = adc_buck_filter.final_value;
    adc_boost_filtered = adc_boost_filter.final_value;
    adc_current_filtered = adc_current_filter.final_value;
}

void ProcessEncoderInput(void)
{
    // 仅在非输入模式下处理编码器（避免与键盘输入冲突）
    if(input_mode == 0)
    {
        // 处理电压编码器
        Encoder_ProcessVoltage(&htim2, &set_voltage);
        // 处理电流编码器
        Encoder_ProcessCurrent(&htim3, &set_current);
    }
}

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
