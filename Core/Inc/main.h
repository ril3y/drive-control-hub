/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.cpp file.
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
#define CAN_LED_1_Y_Pin GPIO_PIN_0
#define CAN_LED_1_Y_GPIO_Port GPIOA
#define CAN_LED_1_G_Pin GPIO_PIN_1
#define CAN_LED_1_G_GPIO_Port GPIOA
#define M2_UART_TX_Pin GPIO_PIN_2
#define M2_UART_TX_GPIO_Port GPIOA
#define M2_UART_RX_Pin GPIO_PIN_3
#define M2_UART_RX_GPIO_Port GPIOA
#define CAN_LED_2_Y_Pin GPIO_PIN_4
#define CAN_LED_2_Y_GPIO_Port GPIOA
#define CAN_LED_2_G_Pin GPIO_PIN_5
#define CAN_LED_2_G_GPIO_Port GPIOA
#define METER_M2_Pin GPIO_PIN_6
#define METER_M2_GPIO_Port GPIOA
#define METER_M1_Pin GPIO_PIN_7
#define METER_M1_GPIO_Port GPIOA
#define BRAKE_UC_IN_Pin GPIO_PIN_0
#define BRAKE_UC_IN_GPIO_Port GPIOB
#define ECO_UC_IN_Pin GPIO_PIN_1
#define ECO_UC_IN_GPIO_Port GPIOB
#define ECO_UC_GATE_Pin GPIO_PIN_2
#define ECO_UC_GATE_GPIO_Port GPIOB
#define DEBUG_TX_Pin GPIO_PIN_10
#define DEBUG_TX_GPIO_Port GPIOB
#define DEBUG_RX_Pin GPIO_PIN_11
#define DEBUG_RX_GPIO_Port GPIOB
#define REV_UC_IN_Pin GPIO_PIN_13
#define REV_UC_IN_GPIO_Port GPIOB
#define FOOTSW_UC_IN_Pin GPIO_PIN_14
#define FOOTSW_UC_IN_GPIO_Port GPIOB
#define FWD_UC_IN_Pin GPIO_PIN_15
#define FWD_UC_IN_GPIO_Port GPIOB
#define M1_UART_TX_Pin GPIO_PIN_9
#define M1_UART_TX_GPIO_Port GPIOA
#define M1_UART_RX_Pin GPIO_PIN_10
#define M1_UART_RX_GPIO_Port GPIOA
#define USER_BTN_IN_Pin GPIO_PIN_15
#define USER_BTN_IN_GPIO_Port GPIOA
#define PBRAKE_UC_IN_Pin GPIO_PIN_6
#define PBRAKE_UC_IN_GPIO_Port GPIOB
#define EFLASH_UC_IN_Pin GPIO_PIN_7
#define EFLASH_UC_IN_GPIO_Port GPIOB
#define RBLINK_UC_IN_Pin GPIO_PIN_8
#define RBLINK_UC_IN_GPIO_Port GPIOB
#define LBLINK_UC_IN_Pin GPIO_PIN_9
#define LBLINK_UC_IN_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
