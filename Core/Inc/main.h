/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f1xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define ADC_BUCK_Pin GPIO_PIN_1
#define ADC_BUCK_GPIO_Port GPIOA
#define ADC_BOOST_Pin GPIO_PIN_2
#define ADC_BOOST_GPIO_Port GPIOA
#define ADC_CURRENT_Pin GPIO_PIN_3
#define ADC_CURRENT_GPIO_Port GPIOA
#define DELAY_OnOff_Pin GPIO_PIN_4
#define DELAY_OnOff_GPIO_Port GPIOA
#define DELAY_V_Pin GPIO_PIN_5
#define DELAY_V_GPIO_Port GPIOA
#define ENCODER_C_A_Pin GPIO_PIN_6
#define ENCODER_C_A_GPIO_Port GPIOA
#define ENCODER_C_B_Pin GPIO_PIN_7
#define ENCODER_C_B_GPIO_Port GPIOA
#define LED_OnOff_Pin GPIO_PIN_0
#define LED_OnOff_GPIO_Port GPIOB
#define LED_CV_Pin GPIO_PIN_10
#define LED_CV_GPIO_Port GPIOB
#define LED_CC_Pin GPIO_PIN_11
#define LED_CC_GPIO_Port GPIOB
#define BUTTON_ROW3_Pin GPIO_PIN_12
#define BUTTON_ROW3_GPIO_Port GPIOB
#define BUTTON_ROW4_Pin GPIO_PIN_13
#define BUTTON_ROW4_GPIO_Port GPIOB
#define BUTTON_COL1_Pin GPIO_PIN_14
#define BUTTON_COL1_GPIO_Port GPIOB
#define BUTTON_COL2_Pin GPIO_PIN_15
#define BUTTON_COL2_GPIO_Port GPIOB
#define PWM_BOOST_Pin GPIO_PIN_8
#define PWM_BOOST_GPIO_Port GPIOA
#define PWM_CURRENT_Pin GPIO_PIN_9
#define PWM_CURRENT_GPIO_Port GPIOA
#define PWM_BUCK_Pin GPIO_PIN_10
#define PWM_BUCK_GPIO_Port GPIOA
#define ENCODER_V_A_Pin GPIO_PIN_15
#define ENCODER_V_A_GPIO_Port GPIOA
#define ENCODER_V_B_Pin GPIO_PIN_3
#define ENCODER_V_B_GPIO_Port GPIOB
#define BUTTON_COL3_Pin GPIO_PIN_4
#define BUTTON_COL3_GPIO_Port GPIOB
#define BUTTON_COL4_Pin GPIO_PIN_5
#define BUTTON_COL4_GPIO_Port GPIOB
#define BUTTON_ROW2_Pin GPIO_PIN_8
#define BUTTON_ROW2_GPIO_Port GPIOB
#define BUTTON_ROW1_Pin GPIO_PIN_9
#define BUTTON_ROW1_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */
// 定时器中断相关变量
extern volatile uint8_t adc_update_flag;
extern volatile uint8_t button_scan_flag;
extern volatile uint8_t display_update_flag;
extern volatile uint8_t encoder_process_flag;
extern volatile uint32_t system_tick;
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
