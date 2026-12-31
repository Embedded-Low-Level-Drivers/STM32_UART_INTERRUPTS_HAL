/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.h
  * @brief   This file contains all the function prototypes for
  *          the usart.c file
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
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
#ifndef __USART_H__
#define __USART_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

extern UART_HandleTypeDef huart2;

/* USER CODE BEGIN Private defines */

typedef enum
{
	UART_1 = 0,
	UART_2,
	UART_3,
	UART_4,
	UART_5,
	UART_6,
	MAX_UART_SUPPORTED,
	UART_NUM_INVALID
}e_UARTs;

typedef enum
{
	UART_TX_IDLE_STATE,
	UART_TX_ONGOING_STATE,
	UART_TX_CMPLT_STATE,
	UART_TX_ERROR_STATE
}e_uart_tx_state;

typedef enum
{
	UART_RX_SUCCESS = 0,
	UART_RX_ERROR
}e_uart_rx_status;

typedef enum
{
	UART_INIT_SUCCESS=0,
	UART_INIT_ERROR
}e_uart_init_status;

typedef struct
{
	uint16_t init_error_cnt;
	uint16_t tx_error_cnt;
	uint16_t rx_error_cnt;
}s_uart_error_cnts;

/* USER CODE END Private defines */

void MX_USART2_UART_Init(void);

/* USER CODE BEGIN Prototypes */

e_uart_init_status uart_2_init(void);
e_uart_tx_state trigger_uart_tx(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size, uint16_t timeout);
e_uart_rx_status trigger_uart_rx(UART_HandleTypeDef *huart, uint16_t Size);
void handle_uart_tx(void);
e_uart_tx_state get_uart_tx_state(UART_HandleTypeDef *huart);
void set_uart_tx_State(UART_HandleTypeDef *huart, e_uart_tx_state state);
void uart_get_error_counts(uint8_t uart_no, s_uart_error_cnts *error_counts);
void uart_tx_timeout_check(void);
void uart_data_rx_from_isr(uint8_t data);

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __USART_H__ */

