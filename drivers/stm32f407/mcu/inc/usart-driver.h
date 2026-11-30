/**
 * File name: usart-driver.h
 * 
 * Created on: 30/11/2026
 * Author: Van Tung Dinh
 */

#ifndef INC_USART_DRIVER_H_
#define INC_USART_DRIVER_H_

#include <stdint.h>
#include "stm32f407xx.h"


/* ===================================================== MACROS ===================================================== */


/* ================================================== BIT POSITION ================================================== */


/* ===================================================== FLAGS ====================================================== */


/* ================================================== DEFINITIONS =================================================== */

/**
 * @USART_MODE
 */
typedef enum
{
    USART_MODE_ONLY_TX = 0U,
    USART_MODE_ONLY_RX,
    USART_MODE_TX_RX
} USART_Mode_t;


/**
 * @USART_BAUD_RATE
 */
typedef enum
{
    USART_BAUD_RATE_1200 = 1200U,
    USART_BAUD_RATE_2400 = 2400U,
    USART_BAUD_RATE_9600 = 9600U,
    USART_BAUD_RATE_19200 = 19200U,
    USART_BAUD_RATE_38400 = 38400U,
    USART_BAUD_RATE_57600 = 57600U,
    USART_BAUD_RATE_115200 = 115200U,
    USART_BAUD_RATE_230400 = 230400U,
    USART_BAUD_RATE_460800 = 460800U,
    USART_BAUD_RATE_921600 = 921600U,
    USART_BAUD_RATE_2M = 2000000U,
    USART_BAUD_RATE_3M = 3000000
} USART_BaudRate_t;


/**
 * @USART_NUM_STOPBIT
 */
typedef enum
{
    USART_NUM_STOPBIT_1 = 0U,
    USART_NUM_STOPBIT_0_5,
    USART_NUM_STOPBIT_2,
    USART_NUM_STOPBIT_1_5
} USART_NumStopBit_t;


/**
 * @USART_WORD_LEN
 */
typedef enum
{
    USART_WORD_LEN_8BITS = 0U,
    USART_WORD_LEN_9BITS
} USART_WordLength_t;


/**
 * @USART_PARITY
 */
typedef enum
{
    USART_PARITY_DISABLE = 0U,
    USART_PARITY_ENABLE_EVEN,
    USART_PARITY_ENABLE_ODD
} USART_ParityControl_t;


/**
 * @USART_HW_FLOW
 */
typedef enum
{
    USART_HW_FLOW_NONE = 0U,
    USART_HW_FLOW_CTS,
    USART_HW_FLOW_RTS,
    USART_HW_FLOW_CTS_RTS
} USART_HWFlowControl_t;


/**
 * @USART_FUNCTION_STATUS
 */
typedef enum
{
    USART_FUNC_STATUS_OK = 0U,
    USART_FUNC_STATUS_BUSY,
    USART_FUNC_STATUS_ERROR,
    USART_FUNC_STATUS_INVALID_PARAMETER
} USART_FunctionStatus_t;


/**
 * @USART_APP_STATE
 */
typedef enum
{
    USART_APP_STATE_READY = 0U,
    USART_APP_STATE_EV_TX,
    USART_APP_STATE_EV_RX,
    USART_APP_STATE_EV_TX_COMPLETE,
    USART_APP_STATE_EV_RX_COMPLETE
} USART_AppState_t;


/* =================================================== STRUCTURES =================================================== */

typedef struct
{
    USART_Mode_t USART_Mode;                        /*!< USART/UART mode            | Possible value: @USART_MODE */
    USART_BaudRate_t USART_BaudRate;                /*!< Baud rate                  | Possible value: @USART_BAUD_RATE */

    USART_NumStopBit_t USART_NumStopBit;            /*!< Number of Stop bit         | Possible value: @USART_NUM_STOPBIT */
    USART_WordLength_t USART_WordLength;            /*!< Word length                | Possible value: @USART_WORD_LEN */

    USART_ParityControl_t USART_ParityControl;      /*!< Parity control             | Possible value: @USART_PARITY */
    USART_HWFlowControl_t USART_HWFlowControl;      /*!< Hardware flow control      | Possible value: @USART_HW_FLOW */
} USART_Config_t;


typedef struct
{
    USART_RegDef_t *pUSARTx;            /*!< Pointer to USART/UART peripheral (USART1, USART2, UART4, UART5,...) */
    USART_Config_t USART_Config;        /*!< USART/UART configuration settings */
} USART_Handle_t;


/* ====================================================== APIs ====================================================== */

USART_FunctionStatus_t USART_PeripheralClockControl(USART_RegDef_t *pUSARTx, uint8_t EN_or_DI);


USART_FunctionStatus_t USART_PeripheralControl(USART_RegDef_t *pUSARTx, uint8_t EN_or_DI);


USART_FunctionStatus_t USART_Init(USART_Handle_t *pUSART_Handle);


USART_FunctionStatus_t USART_DeInit(USART_RegDef_t *pUSARTx);


uint8_t USART_GetFlagStatus(USART_RegDef_t *pUSARTx, uint32_t FlagName);


void USART_ClearFlag();


USART_FunctionStatus_t USARTSendData(USART_RegDef_t *pUSARTx, uint8_t *pTxBuffer, uint32_t DataLength);
USART_FunctionStatus_t USARTReceiveData(USART_RegDef_t *pUSARTx, uint8_t *pRxBuffer, uint32_t DataLength);
USART_FunctionStatus_t USARTSendDataIT(USART_Handle_t *pUSART_Handle,uint8_t *pTxBuffer, uint32_t DataLength);
USART_FunctionStatus_t USARTReceiveDataIT(USART_Handle_t *pUSART_Handle, uint8_t *pRxBuffer, uint32_t DataLength);

void USART_IRQHandling(USART_Handle_t *pUSART_Handle);

__weak void USART_AppEventCallBack(USART_Handle_t *pUSART_Handle, USART_AppState_t AppState);

#endif /* INC_USART_DRIVER_H_ */