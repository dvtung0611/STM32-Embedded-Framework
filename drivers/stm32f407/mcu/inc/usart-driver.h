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

/**
 * @USART_RESET_REGISTER_VALUE
 */
#define USART_SR_RESET_VALUE                (0x00C0U)
#define USART_BRR_RESET_VALUE               (0x0000U)
#define USART_CR1_RESET_VALUE               (0x0000U)
#define USART_CR2_RESET_VALUE               (0x0000U)
#define USART_CR3_RESET_VALUE               (0x0000U)
#define USART_GTPR_RESET_VALUE              (0x0000U)


/* ================================================== BIT POSITION ================================================== */

/**
 * @USART_SR
 */
#define USART_SR_PE_Pos                 (0U)    /*!< Parity error                       | Bit 0 */
#define USART_SR_FE_Pos                 (1U)    /*!< Framing error                      | Bit 1 */
#define USART_SR_NF_Pos                 (2U)    /*!< Noise detected flag                | Bit 2 */
#define USART_SR_ORE_Pos                (3U)    /*!< Overrun error                      | Bit 3 */
#define USART_SR_IDLE_Pos               (4U)    /*!< IDLE line detected                 | Bit 4 */
#define USART_SR_RXNE_Pos               (5U)    /*!< Read data register not empty       | Bit 5 */
#define USART_SR_TC_Pos                 (6U)    /*!< Transmission complete              | Bit 6 */
#define USART_SR_TXE_Pos                (7U)    /*!< Transmit data register empty       | Bit 7 */
#define USART_SR_LBD_Pos                (8U)    /*!< LIN break detection flag           | Bit 8 */
#define USART_SR_CTS_Pos                (9U)    /*!< CTS flag                           | Bit 9 */


/**
 * @USART_DR
 */
#define USART_DR_DR_Pos                 (0U)    /*!< Data value                         | Bits 8:0 */


/**
 * @USART_BRR
 */
#define USART_BRR_DIV_FRACTION_Pos      (0U)    /*!< Fraction of USARTDIV               | Bits 3:0 */
#define USART_BRR_DIV_MANTISSA_Pos      (4U)    /*!< Mantissa of USARTDIV               | Bits 15:4 */


/**
 * @USART_CR1
 */
#define USART_CR1_SBK_Pos               (0U)    /*!< Send break                                 | Bit 0 */
#define USART_CR1_RWU_Pos               (1U)    /*!< Receiver wake-up                           | Bit 1 */
#define USART_CR1_RE_Pos                (2U)    /*!< Receiver enable                            | Bit 2 */
#define USART_CR1_TE_Pos                (3U)    /*!< Transmitter enable                         | Bit 3 */
#define USART_CR1_IDLEIE_Pos            (4U)    /*!< IDLE interrupt enable                      | Bit 4 */
#define USART_CR1_RXNEIE_Pos            (5U)    /*!< RXNE interrupt enable                      | Bit 5 */
#define USART_CR1_TCIE_Pos              (6U)    /*!< Transmission complete interrupt enable     | Bit 6 */
#define USART_CR1_TXEIE_Pos             (7U)    /*!< TXE interrupt enable                       | Bit 7 */
#define USART_CR1_PEIE_Pos              (8U)    /*!< PE interrupt enable                        | Bit 8 */
#define USART_CR1_PS_Pos                (9U)    /*!< Parity selection                           | Bit 9 */
#define USART_CR1_PCE_Pos               (10U)   /*!< Parity control enable                      | Bit 10 */
#define USART_CR1_WAKE_Pos              (11U)   /*!< Wake-up method                             | Bit 11 */
#define USART_CR1_M_Pos                 (12U)   /*!< Word length                                | Bit 12 */
#define USART_CR1_UE_Pos                (13U)   /*!< USART enable                               | Bit 13 */
#define USART_CR1_OVER8_Pos             (15U)   /*!< Oversampling mode                          | Bit 15 */


/**
 * @USART_CR2
 */
#define USART_CR2_ADD_Pos               (0U)    /*!< Address of the USART node                  | Bits 3:0 */
#define USART_CR2_LBDL_Pos              (5U)    /*!< LIN break detection length                 | Bit 5 */
#define USART_CR2_LBDIE_Pos             (6U)    /*!< LIN break detection interrupt enable       | Bit 6 */
#define USART_CR2_LBCL_Pos              (8U)    /*!< Last bit clock pulse                       | Bit 8 */
#define USART_CR2_CPHA_Pos              (9U)    /*!< Clock phase                                | Bit 9 */
#define USART_CR2_CPOL_Pos              (10U)   /*!< Clock polarity                             | Bit 10 */
#define USART_CR2_CLKEN_Pos             (11U)   /*!< Clock enable                               | Bit 11 */
#define USART_CR2_STOP_Pos              (12U)   /*!< STOP bits                                  | Bits 13:12 */
#define USART_CR2_LINEN_Pos             (14U)   /*!< LIN mode enable                            | Bit 14 */


/**
 * @USART_CR3
 */
#define USART_CR3_EIE_Pos               (0U)    /*!< Error interrupt enable             | Bit 0 */
#define USART_CR3_IREN_Pos              (1U)    /*!< IrDA mode enable                   | Bit 1 */
#define USART_CR3_IRLP_Pos              (2U)    /*!< IrDA low-power                     | Bit 2 */
#define USART_CR3_HDSEL_Pos             (3U)    /*!< Half-duplex selection              | Bit 3 */
#define USART_CR3_NACK_Pos              (4U)    /*!< Smartcard NACK enable              | Bit 4 */
#define USART_CR3_SCEN_Pos              (5U)    /*!< Smartcard mode enable              | Bit 5 */
#define USART_CR3_DMAR_Pos              (6U)    /*!< DMA enable receiver                | Bit 6 */
#define USART_CR3_DMAT_Pos              (7U)    /*!< DMA enable transmitter             | Bit 7 */
#define USART_CR3_RTSE_Pos              (8U)    /*!< RTS enable                         | Bit 8 */
#define USART_CR3_CTSE_Pos              (9U)    /*!< CTS enable                         | Bit 9 */
#define USART_CR3_CTSIE_Pos             (10U)   /*!< CTS interrupt enable               | Bit 10 */
#define USART_CR3_ONEBIT_Pos            (11U)   /*!< One sample bit method enable       | Bit 11 */


/**
 * @USART_GTPR
 */
#define USART_GTPR_PSC_Pos              (0U)    /*!< Prescaler value                | Bits 7:0 */
#define USART_GTPR_GT_Pos               (8U)    /*!< Guard time value               | Bits 15:8 */


/* ===================================================== FLAGS ====================================================== */

/**
 * @USART_FLAG
 */
#define USART_FLAG_PE                   USART_SR_PE_Pos         /*!< Parity error                       | Bit 0 */
#define USART_FLAG_FE                   USART_SR_FE_Pos         /*!< Framing error                      | Bit 1 */
#define USART_FLAG_NF                   USART_SR_NF_Pos         /*!< Noise detected flag                | Bit 2 */
#define USART_FLAG_ORE                  USART_SR_ORE_Pos        /*!< Overrun error                      | Bit 3 */
#define USART_FLAG_IDLE                 USART_SR_IDLE_Pos       /*!< IDLE line detected                 | Bit 4 */
#define USART_FLAG_RXNE                 USART_SR_RXNE_Pos       /*!< Read data register not empty       | Bit 5 */
#define USART_FLAG_TC                   USART_SR_TC_Pos         /*!< Transmission complete              | Bit 6 */
#define USART_FLAG_TXE                  USART_SR_TXE_Pos        /*!< Transmit data register empty       | Bit 7 */
#define USART_FLAG_LBD                  USART_SR_LBD_Pos        /*!< LIN break detection flag           | Bit 8 */
#define USART_FLAG_CTS                  USART_SR_CTS_Pos        /*!< CTS flag                           | Bit 9 */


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
    USART_BAUD_RATE_3M = 3000000U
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
 * @USART_OVERSAMPLING
 */
typedef enum
{
    USART_OVERSAMPLING_16 = 0U,
    USART_OVERSAMPLING_8
} USART_OverSampling_t;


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

/**
 * @brief USART configuration structure
 *
 * @details This structure holds configuration parameters for a USART/UART peripheral
 *          including transfer direction mode, baud rate, stop bits, word length,
 *          parity control, oversampling mode, and hardware flow control.
 */
typedef struct
{
    USART_Mode_t USART_Mode;                        /*!< USART/UART mode            | Possible value: @USART_MODE */
    USART_BaudRate_t USART_BaudRate;                /*!< Baud rate                  | Possible value: @USART_BAUD_RATE */

    USART_NumStopBit_t USART_NumStopBit;            /*!< Number of Stop bit         | Possible value: @USART_NUM_STOPBIT */
    USART_WordLength_t USART_WordLength;            /*!< Word length                | Possible value: @USART_WORD_LEN */

    USART_ParityControl_t USART_ParityControl;      /*!< Parity control             | Possible value: @USART_PARITY */
    USART_OverSampling_t USART_OverSampling;        /*!< Oversampling               | Possible value: @USART_OVERSAMPLING */

    USART_HWFlowControl_t USART_HWFlowControl;      /*!< Hardware flow control      | Possible value: @USART_HW_FLOW */
} USART_Config_t;


/**
 * @brief USART handle structure
 *
 * @details Bundles the target USART/UART register base pointer with its
 *          configuration settings for driver API calls.
 */
typedef struct
{
    USART_RegDef_t *pUSARTx;            /*!< Pointer to USART/UART peripheral (USART1..USART6, UART4, UART5) */
    USART_Config_t USART_Config;        /*!< USART/UART configuration settings */
} USART_Handle_t;


/* ====================================================== APIs ====================================================== */

/**
 * @brief Enable or disable the peripheral clock for a USART/UART instance
 *
 * @param pUSARTx  Pointer to USART/UART peripheral (USART1, USART2, USART3, UART4, UART5, USART6)
 * @param EN_or_DI ENABLE or DISABLE macro
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Clock operation succeeded
 *         - USART_FUNC_STATUS_ERROR             : Unknown peripheral pointer
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : Invalid EN_or_DI value
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 7.3.13 RCC APB1 peripheral clock enable register (RCC_APB1ENR)
 *                              Section 7.3.14 RCC APB2 peripheral clock enable register (RCC_APB2ENR)
 */
USART_FunctionStatus_t USART_PeripheralClockControl(USART_RegDef_t *pUSARTx, uint8_t EN_or_DI);


/**
 * @brief Enable or disable the USART/UART peripheral (CR1.UE bit)
 *
 * @param pUSARTx  Pointer to USART/UART peripheral
 * @param EN_or_DI ENABLE or DISABLE macro
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Enable/Disable succeeded
 *         - USART_FUNC_STATUS_ERROR             : Invalid peripheral pointer
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : Invalid EN_or_DI value
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 30.6.4 Control register 1 (USART_CR1)
 */
USART_FunctionStatus_t USART_PeripheralControl(USART_RegDef_t *pUSARTx, uint8_t EN_or_DI);


/**
 * @brief Initialize and configure a USART/UART peripheral
 *
 * @param pUSART_Handle Pointer to USART handle structure
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Initialization completed successfully
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : Invalid handle, peripheral, or unsupported parameter
 *
 * @note Configures CR1, CR2, CR3, and BRR while leaving UE = 0.
 *       Call USART_PeripheralControl(pUSARTx, ENABLE) afterwards to activate the peripheral.
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 30.3 USART functional description
 *                              Section 30.6 USART registers
 */
USART_FunctionStatus_t USART_Init(USART_Handle_t *pUSART_Handle);


/**
 * @brief Reset a USART/UART peripheral to its default register state via RCC
 *
 * @param pUSARTx Pointer to USART/UART peripheral
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK    : Reset succeeded
 *         - USART_FUNC_STATUS_ERROR : Invalid peripheral pointer
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 7.3.8 RCC APB1 peripheral reset register (RCC_APB1RSTR)
 *                              Section 7.3.9 RCC APB2 peripheral reset register (RCC_APB2RSTR)
 */
USART_FunctionStatus_t USART_DeInit(USART_RegDef_t *pUSARTx);


/**
 * @brief Read a status flag from USART_SR
 *
 * @param pUSARTx  Pointer to USART/UART peripheral
 * @param FlagName Flag bit position macro | @USART_FLAG
 *
 * @return uint8_t SET (1) or CLEAR (0)
 *
 * Refer to:
 * - RM0090 Reference Manual,   Section 30.6.1 Status register (USART_SR)
 */
uint8_t USART_GetFlagStatus(USART_RegDef_t *pUSARTx, uint8_t FlagName);


/**
 * @brief Transmit data over USART/UART in blocking (polling) mode
 *
 * @param pUSART_Handle Pointer to USART handle structure
 * @param pTxBuffer     Pointer to transmit buffer
 * @param DataLength    Total number of bytes to transmit (must be even in 9-bit no-parity mode)
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Transmission completed (TC = 1)
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : NULL pointer, zero length, or odd byte length in 9-bit no-parity mode
 */
USART_FunctionStatus_t USART_SendData(USART_Handle_t *pUSART_Handle, uint8_t *pTxBuffer, uint32_t DataLength);


/**
 * @brief Receive data over USART/UART in blocking (polling) mode
 *
 * @param pUSART_Handle Pointer to USART handle structure
 * @param pRxBuffer     Pointer to receive buffer
 * @param DataLength    Total number of bytes to receive (must be even in 9-bit no-parity mode)
 *
 * @return USART_FunctionStatus_t
 *         - USART_FUNC_STATUS_OK                : Reception completed
 *         - USART_FUNC_STATUS_INVALID_PARAMETER : NULL pointer, zero length, or odd byte length in 9-bit no-parity mode
 */
USART_FunctionStatus_t USART_ReceiveData(USART_Handle_t *pUSART_Handle, uint8_t *pRxBuffer, uint32_t DataLength);


USART_FunctionStatus_t USART_SendDataIT(USART_Handle_t *pUSART_Handle, uint8_t *pTxBuffer, uint32_t DataLength);
USART_FunctionStatus_t USART_ReceiveDataIT(USART_Handle_t *pUSART_Handle, uint8_t *pRxBuffer, uint32_t DataLength);

void USART_IRQHandling(USART_Handle_t *pUSART_Handle);


/**
 * @brief Application event callback invoked by the USART driver
 *
 * @param pUSART_Handle Pointer to USART handle structure
 * @param AppState      Event identifier | @USART_APP_STATE
 *
 * @note Defined as __weak in usart-driver.c so the application can override it.
 */
void USART_AppEventCallBack(USART_Handle_t *pUSART_Handle, USART_AppState_t AppState);

#endif /* INC_USART_DRIVER_H_ */