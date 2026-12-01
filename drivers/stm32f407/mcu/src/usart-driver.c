/**
 * File name: usart-driver.c
 * 
 * Created on: 30/11/2026
 * Author: Van Tung Dinh
 */
#include <stdint.h>
#include "stm32f407xx.h"
#include "usart-driver.h"
#include "rcc-driver.h"

static uint8_t USART_IsValidInstance(const USART_RegDef_t *pUSARTx);
static USART_FunctionStatus_t USART_CalculateBRR(const USART_RegDef_t *pUSARTx,
                                                 USART_BaudRate_t BaudRate,
                                                 USART_OverSampling_t OverSampling,
                                                 uint32_t *pBRRValue);


/* ================================================ STATIC HELPERS ================================================== */

/**
 * @brief Verify whether pUSARTx points to a valid STM32F407 USART/UART instance
 */
static uint8_t USART_IsValidInstance(const USART_RegDef_t *pUSARTx)
{
    if (pUSARTx == USART1 || pUSARTx == USART2 || pUSARTx == USART3 ||
        pUSARTx == UART4  || pUSARTx == UART5  || pUSARTx == USART6)
    {
        return SET;
    }

    return CLEAR;
}


/**
 * @brief Compute the USART_BRR register value using 32-bit integer rounding
 *
 * @details Per RM0090 Section 30.3.4 & 30.6.3:
 *          USARTDIV = f_PCLK / (8 * (2 - OVER8) * BaudRate)
 *
 *          Multiplying USARTDIV by the oversampling factor (16 or 8) yields:
 *          divider = round(f_PCLK / BaudRate) = (f_PCLK + (BaudRate / 2)) / BaudRate
 *
 *          - OVER8 = 0 (16x): Mantissa = divider >> 4, Fraction[3:0] = divider & 0x0F
 *          - OVER8 = 1 (8x) : Mantissa = divider >> 3, Fraction[2:0] = divider & 0x07
 *                             (DIV_Fraction[3] is automatically kept cleared to 0)
 *
 *          This avoids 64-bit software division on Cortex-M4 while handling fraction
 *          rounding carry into DIV_Mantissa and checking 12-bit mantissa bounds [1..4095].
 */
static USART_FunctionStatus_t USART_CalculateBRR(const USART_RegDef_t *pUSARTx,
                                                 USART_BaudRate_t BaudRate,
                                                 USART_OverSampling_t OverSampling,
                                                 uint32_t *pBRRValue)
{
    if (BaudRate == 0U || pBRRValue == NULL)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    uint32_t f_pclkx = 0U;
    if (pUSARTx == USART1 || pUSARTx == USART6)
        f_pclkx = RCC_GetPCLK2Freq();
    else if (pUSARTx == USART2 || pUSARTx == USART3 || pUSARTx == UART4 || pUSARTx == UART5)
        f_pclkx = RCC_GetPCLK1Freq();
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Rounded integer representation of (USARTDIV * oversampling)
    uint32_t divider = (f_pclkx + ((uint32_t)BaudRate / 2U)) / (uint32_t)BaudRate;
    uint32_t mantissa_part = 0U;
    uint32_t fraction_part = 0U;

    if (OverSampling == USART_OVERSAMPLING_16)
    {
        mantissa_part = divider >> 4U;
        fraction_part = divider & 0x0FU;
    }
    else if (OverSampling == USART_OVERSAMPLING_8)
    {
        mantissa_part = divider >> 3U;
        fraction_part = divider & 0x07U; // Keep DIV_Fraction[3] cleared when OVER8 = 1 (RM0090 30.6.3)
    }
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // DIV_Mantissa[11:0] must be within [1, 0xFFF]; 0 disables baud generation and >0xFFF overflows BRR
    if (mantissa_part == 0U || mantissa_part > 0x0FFFU)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    *pBRRValue = (mantissa_part << USART_BRR_DIV_MANTISSA_Pos) | (fraction_part << USART_BRR_DIV_FRACTION_Pos);

    return USART_FUNC_STATUS_OK;
}


/* ====================================================== APIs ====================================================== */

USART_FunctionStatus_t USART_PeripheralClockControl(USART_RegDef_t *pUSARTx, uint8_t EN_or_DI)
{
    // Validate enable/disable state before touching RCC registers
    if (EN_or_DI != ENABLE && EN_or_DI != DISABLE)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    if (pUSARTx == USART1)
    {
        RCC_PeripheralClockControl(RCC_PERIPHERAL_USART1, EN_or_DI);
        return USART_FUNC_STATUS_OK;
    }
    else if (pUSARTx == USART2)
    {
        RCC_PeripheralClockControl(RCC_PERIPHERAL_USART2, EN_or_DI);
        return USART_FUNC_STATUS_OK;
    }
    else if (pUSARTx == USART3)
    {
        RCC_PeripheralClockControl(RCC_PERIPHERAL_USART3, EN_or_DI);
        return USART_FUNC_STATUS_OK;
    }
    else if (pUSARTx == UART4)
    {
        RCC_PeripheralClockControl(RCC_PERIPHERAL_UART4, EN_or_DI);
        return USART_FUNC_STATUS_OK;
    }
    else if (pUSARTx == UART5)
    {
        RCC_PeripheralClockControl(RCC_PERIPHERAL_UART5, EN_or_DI);
        return USART_FUNC_STATUS_OK;
    }
    else if (pUSARTx == USART6)
    {
        RCC_PeripheralClockControl(RCC_PERIPHERAL_USART6, EN_or_DI);
        return USART_FUNC_STATUS_OK;
    }

    return USART_FUNC_STATUS_ERROR;
}


USART_FunctionStatus_t USART_PeripheralControl(USART_RegDef_t *pUSARTx, uint8_t EN_or_DI)
{
    // Guard against NULL or invalid peripheral base address before dereferencing CR1
    if (USART_IsValidInstance(pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_ERROR;

    if (EN_or_DI == ENABLE)
    {
        SET_BIT(pUSARTx->CR1, USART_CR1_UE_Pos);
        return USART_FUNC_STATUS_OK;
    }
    else if (EN_or_DI == DISABLE)
    {
        CLEAR_BIT(pUSARTx->CR1, USART_CR1_UE_Pos);
        return USART_FUNC_STATUS_OK;
    }

    return USART_FUNC_STATUS_INVALID_PARAMETER;
}


USART_FunctionStatus_t USART_Init(USART_Handle_t *pUSART_Handle)
{
    if (pUSART_Handle == NULL)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (USART_IsValidInstance(pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_Mode_t Mode = pUSART_Handle->USART_Config.USART_Mode;
    USART_BaudRate_t BaudRate = pUSART_Handle->USART_Config.USART_BaudRate;
    USART_NumStopBit_t NumStopBit = pUSART_Handle->USART_Config.USART_NumStopBit;
    USART_WordLength_t WordLength = pUSART_Handle->USART_Config.USART_WordLength;
    USART_ParityControl_t ParityControl = pUSART_Handle->USART_Config.USART_ParityControl;
    USART_OverSampling_t OverSampling = pUSART_Handle->USART_Config.USART_OverSampling;
    USART_HWFlowControl_t HWFlowControl = pUSART_Handle->USART_Config.USART_HWFlowControl;

    uint32_t tempreg_cr1 = USART_CR1_RESET_VALUE;
    uint32_t tempreg_cr2 = USART_CR2_RESET_VALUE;
    uint32_t tempreg_cr3 = USART_CR3_RESET_VALUE;
    uint32_t tempreg_brr = USART_BRR_RESET_VALUE;

    // Configure USART Mode
    if (Mode == USART_MODE_ONLY_TX)
    {
        SET_BIT(tempreg_cr1, USART_CR1_TE_Pos);
        CLEAR_BIT(tempreg_cr1, USART_CR1_RE_Pos);
    }
    else if (Mode == USART_MODE_ONLY_RX)
    {
        CLEAR_BIT(tempreg_cr1, USART_CR1_TE_Pos);
        SET_BIT(tempreg_cr1, USART_CR1_RE_Pos);
    }
    else if (Mode == USART_MODE_TX_RX)
    {
        SET_BIT(tempreg_cr1, USART_CR1_TE_Pos);
        SET_BIT(tempreg_cr1, USART_CR1_RE_Pos);
    }
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Configure number of stop bit (0.5 and 1.5 stop bits are not supported on UART4 & UART5)
    tempreg_cr2 &= ~(3U << USART_CR2_STOP_Pos);
    if (NumStopBit == USART_NUM_STOPBIT_1)
        tempreg_cr2 |= (0U << USART_CR2_STOP_Pos);
    else if (NumStopBit == USART_NUM_STOPBIT_0_5)
    {
        if (pUSARTx == UART4 || pUSARTx == UART5)
            return USART_FUNC_STATUS_INVALID_PARAMETER;

        tempreg_cr2 |= (1U << USART_CR2_STOP_Pos);
    }
    else if (NumStopBit == USART_NUM_STOPBIT_2)
        tempreg_cr2 |= (2U << USART_CR2_STOP_Pos);
    else if (NumStopBit == USART_NUM_STOPBIT_1_5)
    {
        if (pUSARTx == UART4 || pUSARTx == UART5)
            return USART_FUNC_STATUS_INVALID_PARAMETER;

        tempreg_cr2 |= (3U << USART_CR2_STOP_Pos);
    }
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Configure Word Length
    if (WordLength == USART_WORD_LEN_8BITS)
        CLEAR_BIT(tempreg_cr1, USART_CR1_M_Pos);
    else if (WordLength == USART_WORD_LEN_9BITS)
        SET_BIT(tempreg_cr1, USART_CR1_M_Pos);
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Configure Parity Control
    if (ParityControl == USART_PARITY_DISABLE)
    {
        CLEAR_BIT(tempreg_cr1, USART_CR1_PCE_Pos);
        CLEAR_BIT(tempreg_cr1, USART_CR1_PS_Pos);
    }
    else if (ParityControl == USART_PARITY_ENABLE_EVEN)
    {
        SET_BIT(tempreg_cr1, USART_CR1_PCE_Pos);
        CLEAR_BIT(tempreg_cr1, USART_CR1_PS_Pos);
    }
    else if (ParityControl == USART_PARITY_ENABLE_ODD)
    {
        SET_BIT(tempreg_cr1, USART_CR1_PCE_Pos);
        SET_BIT(tempreg_cr1, USART_CR1_PS_Pos);
    }
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Configure Oversampling
    if (OverSampling == USART_OVERSAMPLING_16)
        CLEAR_BIT(tempreg_cr1, USART_CR1_OVER8_Pos);
    else if (OverSampling == USART_OVERSAMPLING_8)
        SET_BIT(tempreg_cr1, USART_CR1_OVER8_Pos);
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Configure Hardware Flow Control (CTS/RTS are not supported on UART4 & UART5)
    if (HWFlowControl == USART_HW_FLOW_NONE)
    {
        CLEAR_BIT(tempreg_cr3, USART_CR3_CTSE_Pos);
        CLEAR_BIT(tempreg_cr3, USART_CR3_RTSE_Pos);
    }
    else if (HWFlowControl == USART_HW_FLOW_CTS)
    {
        if (pUSARTx == UART4 || pUSARTx == UART5)
            return USART_FUNC_STATUS_INVALID_PARAMETER;

        SET_BIT(tempreg_cr3, USART_CR3_CTSE_Pos);
        CLEAR_BIT(tempreg_cr3, USART_CR3_RTSE_Pos);
    }
    else if (HWFlowControl == USART_HW_FLOW_RTS)
    {
        if (pUSARTx == UART4 || pUSARTx == UART5)
            return USART_FUNC_STATUS_INVALID_PARAMETER;

        CLEAR_BIT(tempreg_cr3, USART_CR3_CTSE_Pos);
        SET_BIT(tempreg_cr3, USART_CR3_RTSE_Pos);
    }
    else if (HWFlowControl == USART_HW_FLOW_CTS_RTS)
    {
        if (pUSARTx == UART4 || pUSARTx == UART5)
            return USART_FUNC_STATUS_INVALID_PARAMETER;

        SET_BIT(tempreg_cr3, USART_CR3_CTSE_Pos);
        SET_BIT(tempreg_cr3, USART_CR3_RTSE_Pos);
    }
    else
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Compute and validate Baud Rate register (BRR) before enabling clock / writing hardware registers
    if (USART_CalculateBRR(pUSARTx, BaudRate, OverSampling, &tempreg_brr) != USART_FUNC_STATUS_OK)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    // Enable clock for the USART peripheral and apply all validated register configurations
    USART_PeripheralClockControl(pUSARTx, ENABLE);

    pUSARTx->CR1 = tempreg_cr1;
    pUSARTx->CR2 = tempreg_cr2;
    pUSARTx->CR3 = tempreg_cr3;
    pUSARTx->BRR = tempreg_brr;

    return USART_FUNC_STATUS_OK;
}


USART_FunctionStatus_t USART_DeInit(USART_RegDef_t *pUSARTx)
{
    if (pUSARTx == USART1)
    {
        RCC_ResetPeripheral(RCC_PERIPHERAL_USART1);
        return USART_FUNC_STATUS_OK;
    }
    else if (pUSARTx == USART2)
    {
        RCC_ResetPeripheral(RCC_PERIPHERAL_USART2);
        return USART_FUNC_STATUS_OK;
    }
    else if (pUSARTx == USART3)
    {
        RCC_ResetPeripheral(RCC_PERIPHERAL_USART3);
        return USART_FUNC_STATUS_OK;
    }
    else if (pUSARTx == UART4)
    {
        RCC_ResetPeripheral(RCC_PERIPHERAL_UART4);
        return USART_FUNC_STATUS_OK;
    }
    else if (pUSARTx == UART5)
    {
        RCC_ResetPeripheral(RCC_PERIPHERAL_UART5);
        return USART_FUNC_STATUS_OK;
    }
    else if (pUSARTx == USART6)
    {
        RCC_ResetPeripheral(RCC_PERIPHERAL_USART6);
        return USART_FUNC_STATUS_OK;
    }
    
    return USART_FUNC_STATUS_ERROR;
}


uint8_t USART_GetFlagStatus(USART_RegDef_t *pUSARTx, uint8_t FlagName)
{
    // Guard against NULL pointer and out-of-range flag bit position (valid SR flags: bits 0..9)
    if (pUSARTx == NULL || FlagName > USART_FLAG_CTS)
        return CLEAR;

    return (uint8_t)READ_BIT(pUSARTx->SR, FlagName);
}


USART_FunctionStatus_t USART_SendData(USART_Handle_t *pUSART_Handle, uint8_t *pTxBuffer, uint32_t DataLength)
{
    // Validate input pointers and non-zero transfer length (consistent with I2C/SPI blocking APIs)
    if (pUSART_Handle == NULL || pTxBuffer == NULL || DataLength == 0U)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (USART_IsValidInstance(pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_WordLength_t WordLength = pUSART_Handle->USART_Config.USART_WordLength;
    USART_ParityControl_t ParityControl = pUSART_Handle->USART_Config.USART_ParityControl;

    /*
     * Only 9-bit word length WITH parity disabled consumes 2 bytes per frame (9 data bits).
     * When parity is enabled in 9-bit mode, the frame carries 8 data bits + 1 hardware parity bit,
     * so each character in pTxBuffer is 1 byte (odd DataLength is completely valid).
     */
    if (WordLength == USART_WORD_LEN_9BITS &&
        ParityControl == USART_PARITY_DISABLE &&
        ((DataLength % 2U) != 0U))
    {
        return USART_FUNC_STATUS_INVALID_PARAMETER;
    }

    while (DataLength > 0U)
    {
        // Wait until TXE flag is set in SR
        while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TXE) == CLEAR);

        if (WordLength == USART_WORD_LEN_9BITS)
        {
            if (ParityControl == USART_PARITY_DISABLE)
            {
                // Assemble 9-bit frame byte-by-byte (little-endian) to avoid unaligned uint16_t pointer faults
                uint16_t tx_frame = ((uint16_t)pTxBuffer[0] | ((uint16_t)pTxBuffer[1] << 8U)) & 0x01FFU;
                pUSARTx->DR = tx_frame;
                pTxBuffer += 2;
                DataLength -= 2U;
            }
            else
            {
                // 8 data bits + 1 parity bit (MSB bit 8 is replaced by hardware parity generator)
                pUSARTx->DR = ((uint16_t)(*pTxBuffer) & 0x00FFU);
                pTxBuffer++;
                DataLength--;
            }
        }
        else if (WordLength == USART_WORD_LEN_8BITS)
        {
            if (ParityControl == USART_PARITY_DISABLE)
            {
                // 8 data bits, no parity
                pUSARTx->DR = ((uint16_t)(*pTxBuffer) & 0x00FFU);
            }
            else
            {
                // 7 data bits + 1 parity bit (MSB bit 7 is replaced by hardware parity generator)
                pUSARTx->DR = ((uint16_t)(*pTxBuffer) & 0x007FU);
            }

            pTxBuffer++;
            DataLength--;
        }
        else
        {
            return USART_FUNC_STATUS_INVALID_PARAMETER;
        }
    }

    // Wait until TC (Transmission Complete) flag is set so the last frame finishes shifting out
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TC) == CLEAR);

    return USART_FUNC_STATUS_OK;
}


USART_FunctionStatus_t USART_ReceiveData(USART_Handle_t *pUSART_Handle, uint8_t *pRxBuffer, uint32_t DataLength)
{
    // Validate input pointers and non-zero transfer length (consistent with I2C/SPI blocking APIs)
    if (pUSART_Handle == NULL || pRxBuffer == NULL || DataLength == 0U)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_RegDef_t *pUSARTx = pUSART_Handle->pUSARTx;
    if (USART_IsValidInstance(pUSARTx) == CLEAR)
        return USART_FUNC_STATUS_INVALID_PARAMETER;

    USART_WordLength_t WordLength = pUSART_Handle->USART_Config.USART_WordLength;
    USART_ParityControl_t ParityControl = pUSART_Handle->USART_Config.USART_ParityControl;

    /*
     * Only 9-bit word length WITH parity disabled stores 2 bytes per received frame (9 data bits).
     * When parity is enabled in 9-bit mode, bit 8 is the received parity bit and bits [7:0] carry
     * 1 data byte per frame (odd DataLength is valid).
     */
    if (WordLength == USART_WORD_LEN_9BITS &&
        ParityControl == USART_PARITY_DISABLE &&
        ((DataLength % 2U) != 0U))
    {
        return USART_FUNC_STATUS_INVALID_PARAMETER;
    }

    while (DataLength > 0U)
    {
        // Wait until RXNE flag is set in SR
        while (USART_GetFlagStatus(pUSARTx, USART_FLAG_RXNE) == CLEAR);

        if (WordLength == USART_WORD_LEN_9BITS)
        {
            if (ParityControl == USART_PARITY_DISABLE)
            {
                // Store 9-bit data frame byte-by-byte (little-endian) to avoid unaligned uint16_t pointer faults
                uint16_t rx_frame = (uint16_t)(pUSARTx->DR & 0x01FFU);
                pRxBuffer[0] = (uint8_t)(rx_frame & 0xFFU);
                pRxBuffer[1] = (uint8_t)((rx_frame >> 8U) & 0x01U);
                pRxBuffer += 2U;
                DataLength -= 2U;
            }
            else
            {
                // 8 data bits + 1 parity bit (strip MSB bit 8 parity)
                *pRxBuffer = (uint8_t)(pUSARTx->DR & 0xFFU);
                pRxBuffer++;
                DataLength--;
            }
        }
        else if (WordLength == USART_WORD_LEN_8BITS)
        {
            if (ParityControl == USART_PARITY_DISABLE)
            {
                // 8 data bits, no parity
                *pRxBuffer = (uint8_t)(pUSARTx->DR & 0xFFU);
            }
            else
            {
                // 7 data bits + 1 parity bit (strip MSB bit 7 parity)
                *pRxBuffer = (uint8_t)(pUSARTx->DR & 0x7FU);
            }

            pRxBuffer++;
            DataLength--;
        }
        else
        {
            return USART_FUNC_STATUS_INVALID_PARAMETER;
        }
    }

    return USART_FUNC_STATUS_OK;
}


/**
 * @brief Default weak implementation of the application event callback
 *
 * @note Matches the weak callback pattern in i2c-driver.c and spi-driver.c;
 *       override this function without __weak in application code.
 */
__weak void USART_AppEventCallBack(USART_Handle_t *pUSART_Handle, USART_AppState_t AppState)
{
    (void)(pUSART_Handle);
    (void)(AppState);
}