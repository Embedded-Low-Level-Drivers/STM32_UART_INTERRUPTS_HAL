/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    usart.c
  * @brief   This file provides code for the configuration
  *          of the USART instances.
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
/* Includes ------------------------------------------------------------------*/
#include "usart.h"

/* USER CODE BEGIN 0 */
#include "main.h"
#include "stdbool.h"

#define MAX_ERROR_CNT				(65535u)	/* uin16_t -> 0-65535 */

static s_uart_error_cnts uart_error_cnts[MAX_UART_SUPPORTED];
static volatile e_uart_tx_state uart_tx_state[MAX_UART_SUPPORTED] = {UART_TX_IDLE_STATE};
static volatile bool is_uart_tx_completed[MAX_UART_SUPPORTED] = {0};
static volatile uint8_t rx_byte[MAX_UART_SUPPORTED] = {0};
static uint16_t tx_timeout_ms_cntr[MAX_UART_SUPPORTED] = {0};
static uint32_t error_code[MAX_UART_SUPPORTED] = {0};

static void prepare_uart_2_init(void);
static e_uart_init_status uart_init_using_interrupts(UART_HandleTypeDef *huart);
static uint8_t get_uart_no(UART_HandleTypeDef *huart);
static UART_HandleTypeDef* get_huart(uint8_t uart_no);
static void handle_uart_init_error(UART_HandleTypeDef *huart);
static void handle_uart_tx_error(UART_HandleTypeDef *huart);
static void handle_uart_rx_error(UART_HandleTypeDef *huart);

/* USER CODE END 0 */

UART_HandleTypeDef huart2;

/* USART2 init function */

void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

void HAL_UART_MspInit(UART_HandleTypeDef* uartHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(uartHandle->Instance==USART2)
  {
  /* USER CODE BEGIN USART2_MspInit 0 */

  /* USER CODE END USART2_MspInit 0 */
    /* USART2 clock enable */
    __HAL_RCC_USART2_CLK_ENABLE();

    __HAL_RCC_GPIOA_CLK_ENABLE();
    /**USART2 GPIO Configuration
    PA2     ------> USART2_TX
    PA3     ------> USART2_RX
    */
    GPIO_InitStruct.Pin = USART_TX_Pin|USART_RX_Pin;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    /* USART2 interrupt Init */
    HAL_NVIC_SetPriority(USART2_IRQn, 0, 0);
    HAL_NVIC_EnableIRQ(USART2_IRQn);
  /* USER CODE BEGIN USART2_MspInit 1 */

  /* USER CODE END USART2_MspInit 1 */
  }
}

void HAL_UART_MspDeInit(UART_HandleTypeDef* uartHandle)
{

  if(uartHandle->Instance==USART2)
  {
  /* USER CODE BEGIN USART2_MspDeInit 0 */

  /* USER CODE END USART2_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_USART2_CLK_DISABLE();

    /**USART2 GPIO Configuration
    PA2     ------> USART2_TX
    PA3     ------> USART2_RX
    */
    HAL_GPIO_DeInit(GPIOA, USART_TX_Pin|USART_RX_Pin);

    /* USART2 interrupt Deinit */
    HAL_NVIC_DisableIRQ(USART2_IRQn);
  /* USER CODE BEGIN USART2_MspDeInit 1 */

  /* USER CODE END USART2_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

void HAL_UART_TxCpltCallback(UART_HandleTypeDef *huart)
{
	uint8_t uart_no = 0;

	if(huart != NULL)
	{
		uart_no = get_uart_no(huart);

		if(uart_no < MAX_UART_SUPPORTED)
		{
			if(huart == &huart2)
			{
				is_uart_tx_completed[uart_no] = 1;
			}
		}
	}
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	uint8_t uart_no = 0;

	if(huart != NULL)
	{
		uart_no = get_uart_no(huart);

		if(uart_no < MAX_UART_SUPPORTED)
		{
			if(huart == &huart2)
			{
				uart_data_rx_from_isr(rx_byte[uart_no]);
				trigger_uart_rx(&huart2, 1);
			}
		}
	}
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
	uint8_t uart_no = 0;

	if(huart != NULL)
	{
		uart_no = get_uart_no(huart);

		if(uart_no < MAX_UART_SUPPORTED)
		{
			if(huart == &huart2)
			{
				error_code[uart_no] = HAL_UART_GetError(&huart2);

				if(error_code[uart_no] != HAL_UART_ERROR_NONE)
				{
					if(error_code[uart_no] == HAL_UART_ERROR_PE)
					{
						__HAL_UART_CLEAR_PEFLAG(&huart2);
					}
					if(error_code[uart_no] == HAL_UART_ERROR_FE)
					{
						__HAL_UART_CLEAR_FEFLAG(&huart2);
					}
					if(error_code[uart_no] == HAL_UART_ERROR_NE)
					{
						__HAL_UART_CLEAR_NEFLAG(&huart2);
					}
					if(error_code[uart_no] == HAL_UART_ERROR_ORE)
					{
						__HAL_UART_CLEAR_OREFLAG(&huart2);
					}

					trigger_uart_rx(&huart2, 1);
				}
			}
		}
	}
}

e_uart_init_status uart_2_init(void)
{
	e_uart_init_status init_status = UART_INIT_SUCCESS;

	prepare_uart_2_init();
	init_status = uart_init_using_interrupts(&huart2);

	return init_status;
}

static void prepare_uart_2_init(void)
{
	huart2.Instance = USART2;
	huart2.Init.BaudRate = 115200;
	huart2.Init.WordLength = UART_WORDLENGTH_8B;
	huart2.Init.StopBits = UART_STOPBITS_1;
	huart2.Init.Parity = UART_PARITY_NONE;
	huart2.Init.Mode = UART_MODE_TX_RX;
	huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart2.Init.OverSampling = UART_OVERSAMPLING_16;
}

static e_uart_init_status uart_init_using_interrupts(UART_HandleTypeDef *huart)
{
	e_uart_init_status init_status = UART_INIT_ERROR;

	if(huart != NULL)
	{
		if(HAL_UART_Init(huart) != HAL_OK)
		{
			/* If UART init fails, then De-init and re-init again,
			 * if further failed than declare init error */
			if(HAL_UART_DeInit(huart) == HAL_OK)
			{
				if(HAL_UART_Init(huart) != HAL_OK)
				{
					init_status = UART_INIT_ERROR;
					handle_uart_init_error(huart);
				}
			}
			else
			{
				init_status = UART_INIT_ERROR;
				handle_uart_init_error(huart);
			}
		}
		else
		{
			init_status = UART_INIT_SUCCESS;
		}
	}

	return init_status;
}

e_uart_tx_state trigger_uart_tx(UART_HandleTypeDef *huart, uint8_t *pData, uint16_t Size, uint16_t timeout)
{
	HAL_StatusTypeDef uart_tx_status = HAL_ERROR;
	uint8_t uart_no =0;

	if((huart!= NULL) && (pData != NULL) && (Size != 0))
	{
		uart_no = get_uart_no(huart);

		if(uart_no < MAX_UART_SUPPORTED && uart_tx_state[uart_no] == UART_TX_IDLE_STATE)
		{
			uart_tx_status = HAL_UART_Transmit_IT(huart, pData, Size);

			if(uart_tx_status == HAL_OK)
			{
				uart_tx_state[uart_no] = UART_TX_ONGOING_STATE;
				is_uart_tx_completed[uart_no] = 0;
				tx_timeout_ms_cntr[uart_no] = timeout;
			}
			else
			{
				handle_uart_tx_error(huart);
				uart_tx_state[uart_no] = UART_TX_ERROR_STATE;
			}
		}
	}

	if(uart_no >= MAX_UART_SUPPORTED)
	{
		uart_tx_state[uart_no] = UART_TX_ERROR_STATE;
	}

	return uart_tx_state[uart_no];
}

e_uart_rx_status trigger_uart_rx(UART_HandleTypeDef *huart, uint16_t Size)
{
	e_uart_rx_status rx_status = UART_RX_ERROR;
	HAL_StatusTypeDef rx_status_hal = HAL_ERROR;
	uint8_t uart_no = 0;

	if((huart!= NULL) && (Size != 0))
	{
		uart_no = get_uart_no(huart);

		if(uart_no < MAX_UART_SUPPORTED)
		{
			rx_status_hal = HAL_UART_Receive_IT(huart, (uint8_t *)&(rx_byte[uart_no]), Size);

			if(rx_status_hal == HAL_OK)
			{
				rx_status = UART_RX_SUCCESS;
			}
			else
			{
				handle_uart_rx_error(huart);
			}
		}
	}

	return rx_status;
}

void handle_uart_tx(void)
{
	uint8_t uart_no = 0;

	for(uart_no = UART_1; uart_no < MAX_UART_SUPPORTED; uart_no++)
	{
		switch(uart_tx_state[uart_no])
		{
			case UART_TX_IDLE_STATE:
			{
				break;
			}

			case UART_TX_ONGOING_STATE:
			{
				if(is_uart_tx_completed[uart_no] == 1)
				{
					uart_tx_state[uart_no] = UART_TX_CMPLT_STATE;
				}
				break;
			}

			case UART_TX_CMPLT_STATE:
			{
				is_uart_tx_completed[uart_no] = 0;
				/* Application to poll for this state after calling trigger_uart_tx
				* If found complete, then return back to IDLE state */
				break;
			}

			case UART_TX_ERROR_STATE:
			{
				/* Application to poll for this state, if occured then take action if required
				 * and return back to IDLE state */
				break;
			}

			default:
			{
				break;
			}
		}
	}
}

static void handle_uart_init_error(UART_HandleTypeDef *huart)
{
	uint8_t uart_no = 0;

	if(huart != NULL)
	{
		uart_no = get_uart_no(huart);

		if(uart_no < MAX_UART_SUPPORTED)
		{
			if( uart_error_cnts[uart_no].init_error_cnt < MAX_ERROR_CNT)
			{
				uart_error_cnts[uart_no].init_error_cnt++;
			}
		}
	}
}

static void handle_uart_tx_error(UART_HandleTypeDef *huart)
{
	uint8_t uart_no = 0;

	if(huart != NULL)
	{
		uart_no = get_uart_no(huart);

		if(uart_no < MAX_UART_SUPPORTED)
		{
			if( uart_error_cnts[uart_no].tx_error_cnt < MAX_ERROR_CNT)
			{
				uart_error_cnts[uart_no].tx_error_cnt++;
			}

			/* Abort/ Discard transmission */
			HAL_UART_AbortTransmit_IT(huart);

			/* De-init and re-init again */
			HAL_UART_DeInit(huart);

			HAL_UART_Init(huart);

		}
	}
}

static void handle_uart_rx_error(UART_HandleTypeDef *huart)
{
	uint8_t uart_no = 0;

	if(huart != NULL)
	{
		uart_no = get_uart_no(huart);

		if(uart_no < MAX_UART_SUPPORTED)
		{
			if( uart_error_cnts[uart_no].rx_error_cnt < MAX_ERROR_CNT)
			{
				uart_error_cnts[uart_no].rx_error_cnt++;
			}

			/* Abort/ Discard Reception */
			HAL_UART_AbortReceive_IT(huart);

			/* De-init and re-init again */
			HAL_UART_DeInit(huart);

			HAL_UART_Init(huart);

		}
	}
}

uint8_t get_uart_no(UART_HandleTypeDef *huart)
{
	uint8_t uart_no = UART_NUM_INVALID;

	if(huart != NULL)
	{
		if(huart == &huart2)
		{
			uart_no = UART_2;
		}
	}

	return uart_no;
}

static UART_HandleTypeDef* get_huart(uint8_t uart_no)
{
	UART_HandleTypeDef* huart = NULL;

	if(uart_no < MAX_UART_SUPPORTED)
	{
		if(uart_no == UART_2)
		{
			huart = &huart2;
		}
	}

	return huart;
}

e_uart_tx_state get_uart_tx_state(UART_HandleTypeDef *huart)
{
	e_uart_tx_state state = UART_TX_ERROR_STATE;
	uint8_t uart_no = 0;

	if(huart != NULL)
	{
		uart_no = get_uart_no(huart);

		if(uart_no < MAX_UART_SUPPORTED)
		{
			state = uart_tx_state[uart_no];
		}
	}

	return state;
}

void set_uart_tx_State(UART_HandleTypeDef *huart, e_uart_tx_state state)
{
	uint8_t uart_no = 0;

	if(huart != NULL)
	{
		uart_no = get_uart_no(huart);

		if(uart_no < MAX_UART_SUPPORTED)
		{
			uart_tx_state[uart_no] = state;

			if(state == UART_TX_IDLE_STATE)
			{
				tx_timeout_ms_cntr[uart_no] = 0;
			}
		}
	}
}

void uart_get_error_counts(uint8_t uart_no, s_uart_error_cnts *error_counts)
{
	if(uart_no < MAX_UART_SUPPORTED)
	{
		*error_counts = uart_error_cnts[uart_no];
	}
}

void uart_tx_timeout_check(void)
{
	uint8_t uart_no = 0;
	UART_HandleTypeDef* huart = NULL;

	for(uart_no = UART_1; uart_no < MAX_UART_SUPPORTED; uart_no++)
	{
		if(tx_timeout_ms_cntr[uart_no] > 0)
		{
			tx_timeout_ms_cntr[uart_no]--;

			if(tx_timeout_ms_cntr[uart_no] == 0)
			{
				/* Tx Timeout occured */
				huart = get_huart(uart_no);
				handle_uart_tx_error(huart);
				uart_tx_state[uart_no] = UART_TX_ERROR_STATE;
			}
		}
	}
}

__weak void uart_data_rx_from_isr(uint8_t data)
{
  /* NOTE: This function should not be modified, when data from isr is needed,
		   the function uart_data_rx_from_isr could be implemented in the application file
   */
}

/* USER CODE END 1 */

