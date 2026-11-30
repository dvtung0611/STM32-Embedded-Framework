/**
 * File name: i2c-driver.c
 *
 * Created on: 31/05/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include "stm32f407xx.h"
#include "i2c-driver.h"
#include "rcc-driver.h"

static I2C_FunctionStatus_t I2C_ExecuteAddressPhaseWrite(I2C_Handle_t *pI2C_Handle, uint16_t SlaveAddress);
static I2C_FunctionStatus_t I2C_ExecuteAddressPhaseRead(I2C_Handle_t *pI2C_Handle, uint16_t SlaveAddress);
static void I2C_ExecuteAddressPhaseWriteIT(I2C_Handle_t *pI2C_Handle, uint16_t SlaveAddress);
static void I2C_ExecuteAddressPhaseReadIT(I2C_Handle_t *pI2C_Handle, uint16_t SlaveAddress);

static inline void I2C_ClearADDRFlag(I2C_RegDef_t *pI2Cx);
static inline void I2C_ClearAFFlag(I2C_RegDef_t *pI2Cx);

static uint32_t I2C_GetPendingEvents(I2C_RegDef_t *pI2Cx);
static uint32_t I2C_GetPendingErrors(I2C_RegDef_t *pI2Cx);

static void I2C_EV_SB_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_EV_ADDR_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_EV_ADD10_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_EV_STOPF_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_EV_BTF_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_EV_RXNE_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_EV_TXE_Handler(I2C_Handle_t *pI2C_Handle);

static void I2C_ER_BERR_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_ER_ARLO_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_ER_AF_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_ER_OVR_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_ER_PECERR_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_ER_TIMEOUT_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_ER_SMBALERT_Handler(I2C_Handle_t *pI2C_Handle);


/* ====================================================== APIs ====================================================== */

I2C_FunctionStatus_t I2C_PeripheralClockControl(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI)
{
    if (pI2Cx == I2C1)
    {
        RCC_PeripheralClockControl(RCC_PERIPHERAL_I2C1, EN_or_DI);
        return I2C_FUNC_STATUS_OK;
    }
    else if (pI2Cx == I2C2)
    {
        RCC_PeripheralClockControl(RCC_PERIPHERAL_I2C2, EN_or_DI);
        return I2C_FUNC_STATUS_OK;
    }
    else if (pI2Cx == I2C3)
    {
        RCC_PeripheralClockControl(RCC_PERIPHERAL_I2C3, EN_or_DI);
        return I2C_FUNC_STATUS_OK;
    }

    return I2C_FUNC_STATUS_ERROR;
}


I2C_FunctionStatus_t I2C_Init(I2C_Handle_t *pI2C_Handle)
{
    if (pI2C_Handle == NULL)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;
    
    I2C_RegDef_t *pI2Cx = pI2C_Handle->pI2Cx;
    I2C_ACKControl_t ACKControl = pI2C_Handle->I2C_Config.I2C_ACKControl;
    I2C_AddressMode_t AddressMode = pI2C_Handle->I2C_Config.I2C_AddressMode;
    I2C_DualAddress_t DualAddressMode = pI2C_Handle->I2C_Config.I2C_DualAddressMode;
    uint16_t DeviceAddress = pI2C_Handle->I2C_Config.I2C_DeviceAddress;
    uint16_t SecondaryAddress = pI2C_Handle->I2C_Config.I2C_SecondaryAddress;
    I2C_SCLSpeed_t SCLSpeed = pI2C_Handle->I2C_Config.I2C_SCLSpeed;
    I2C_FMDutyCycle_t FMDutyCycle = pI2C_Handle->I2C_Config.I2C_FMDutyCycle;
    I2C_ClockStretch_t ClockStretch = pI2C_Handle->I2C_Config.I2C_ClockStretch;
    I2C_GeneralCall_t GeneralCall = pI2C_Handle->I2C_Config.I2C_GeneralCall;
    
    // Enable clock for the I2C peripheral
    I2C_PeripheralClockControl(pI2Cx, ENABLE);

    // Configure ACK
    if (ACKControl == I2C_ACK_CONTROL_ENABLE)
        I2C_ACKConfig(pI2Cx, ENABLE);
    else if (ACKControl == I2C_ACK_CONTROL_DISABLE)
        I2C_ACKConfig(pI2Cx, DISABLE);
    else
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    // Configure address mode (7 or 10 bits) and dual address mode
    pI2Cx->OAR1 &= ~(1023U << I2C_OAR1_ADD10_Pos);
    pI2Cx->OAR1 |= (1U << 14); // Bit 14 should always be kept at 1 by software (RM0090 Reference Manual)
    if (AddressMode == I2C_ADDRESS_MODE_7BIT)
    {
        pI2Cx->OAR1 |= (DeviceAddress << I2C_OAR1_ADD7_Pos);
        pI2Cx->OAR1 &= ~(1U << I2C_OAR1_ADDMODE_Pos);

        if (DualAddressMode == I2C_DUAL_ADDRESS_MODE_ENABLE)
        {
            pI2Cx->OAR2 &= ~(127U << I2C_OAR2_ADD2_Pos);
            pI2Cx->OAR2 |= (SecondaryAddress << I2C_OAR2_ADD2_Pos);
            pI2Cx->OAR2 |= (1U << I2C_OAR2_ENDUAL_Pos);
        }
        else if (DualAddressMode == I2C_DUAL_ADDRESS_MODE_DISABLE)
        {
            pI2Cx->OAR2 &= ~(127U << I2C_OAR2_ADD2_Pos);
            pI2Cx->OAR2 &= ~(1U << I2C_OAR2_ENDUAL_Pos);
        }
        else
            return I2C_FUNC_STATUS_INVALID_PARAMETER;
    }
    else if (AddressMode == I2C_ADDRESS_MODE_10BIT)
    {
        pI2Cx->OAR1 |= (DeviceAddress << I2C_OAR1_ADD10_Pos);
        pI2Cx->OAR1 |= (1U << I2C_OAR1_ADDMODE_Pos);
    }
    else
        return I2C_FUNC_STATUS_INVALID_PARAMETER;
    
    // Configure the FREQ field
    uint32_t freq = (RCC_GetI2CClockFreq() / 1000000U);
    pI2Cx->CR2 &= ~(63U << I2C_CR2_FREQ_Pos);
    pI2Cx->CR2 |= (freq << I2C_CR2_FREQ_Pos);

    // CCR calculations
    pI2Cx->CCR &= ~(4095U << I2C_CCR_CCR_Pos);
    uint32_t f_pclk1 = RCC_GetPCLK1Freq();
    uint32_t ccr_value = 0;

    if (SCLSpeed == I2C_SCL_SPEED_STANDARD_MODE)
    {
        pI2Cx->CCR &= ~(1U << I2C_CCR_FS_Pos);

        ccr_value = f_pclk1 / SCLSpeed / 2;
    }
    else if (SCLSpeed == I2C_SCL_SPEED_FAST_MODE_200K || SCLSpeed == I2C_SCL_SPEED_FAST_MODE_400K)
    {
        pI2Cx->CCR |= (1U << I2C_CCR_FS_Pos);

        if (FMDutyCycle == I2C_FM_DUTY_CYCLE_2)
        {
            pI2Cx->CCR &= ~(1U << I2C_CCR_DUTY_Pos);
            ccr_value = f_pclk1 / SCLSpeed / 3;
        }
        else if (FMDutyCycle == I2C_FM_DUTY_CYCLE_16_9)
        {
            pI2Cx->CCR |= (1U << I2C_CCR_DUTY_Pos);
            ccr_value = f_pclk1 / SCLSpeed / 25;
        }
        else
            return I2C_FUNC_STATUS_INVALID_PARAMETER;
    }
    else
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    pI2Cx->CCR |= (ccr_value << I2C_CCR_CCR_Pos);

    // Configure general call
    if (GeneralCall == I2C_GENERAL_CALL_DISABLE)
        pI2Cx->CR1 &= ~(1U << I2C_CR1_ENGC_Pos);
    else if (GeneralCall == I2C_GENERAL_CALL_ENABLE)
        pI2Cx->CR1 |= (1U << I2C_CR1_ENGC_Pos);
    else
        return I2C_FUNC_STATUS_INVALID_PARAMETER;
    
    // Configure clock stretching
    if (ClockStretch == I2C_CLOCK_STRETCH_DISABLE)
        pI2Cx->CR1 |= (1U << I2C_CR1_NOSTRETCH_Pos);
    else if (ClockStretch == I2C_CLOCK_STRETCH_ENABLE)
        pI2Cx->CR1 &= ~(1U << I2C_CR1_NOSTRETCH_Pos);
    else
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    // TRISE Configuration
    uint32_t pclk1_mhz = RCC_GetPCLK1Freq() / 1000000U;
    uint32_t trise_value;
    if (SCLSpeed == I2C_SCL_SPEED_STANDARD_MODE)
        trise_value = (pclk1_mhz * I2C_MAX_RISE_TIME_STANDARD_NS / 1000U) + 1U; // 1000ns
    else if (SCLSpeed == I2C_SCL_SPEED_FAST_MODE_200K || SCLSpeed == I2C_SCL_SPEED_FAST_MODE_400K)
        trise_value = (pclk1_mhz * I2C_MAX_RISE_TIME_FAST_NS / 1000U) + 1U; // 300ns
    else
        return I2C_FUNC_STATUS_INVALID_PARAMETER;
    
    pI2Cx->TRISE = (uint8_t)(trise_value & I2C_TRISE_MASK);

    return I2C_FUNC_STATUS_OK;
}


I2C_FunctionStatus_t I2C_DeInit(I2C_RegDef_t *pI2Cx)
{
    if (pI2Cx == I2C1)
    {
        RCC_ResetPeripheral(RCC_PERIPHERAL_I2C1);
        return I2C_FUNC_STATUS_OK;
    }
    else if (pI2Cx == I2C2)
    {
        RCC_ResetPeripheral(RCC_PERIPHERAL_I2C2);
        return I2C_FUNC_STATUS_OK;
    }
    else if (pI2Cx == I2C3)
    {
        RCC_ResetPeripheral(RCC_PERIPHERAL_I2C3);
        return I2C_FUNC_STATUS_OK;
    }
    
    return I2C_FUNC_STATUS_ERROR;
}


I2C_FunctionStatus_t I2C_PeripheralControl(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI)
{
    if (EN_or_DI == ENABLE)
    {
        pI2Cx->CR1 |= (1U << I2C_CR1_PE_Pos);
        return I2C_FUNC_STATUS_OK;
    }
    else if (EN_or_DI == DISABLE)
    {
        pI2Cx->CR1 &= ~(1U << I2C_CR1_PE_Pos);
        return I2C_FUNC_STATUS_OK;
    }

    return I2C_FUNC_STATUS_ERROR;
}


uint8_t I2C_GetFlagStatus(I2C_RegDef_t *pI2Cx, uint32_t FlagName)
{
    uint32_t SR1_or_SR2 = FlagName & I2C_SR_MASK;
    uint32_t flag_position = FlagName & I2C_FLAGPOS_MASK;

    if (SR1_or_SR2 == I2C_FLAG_SR1)
        return ((pI2Cx->SR1 >> flag_position) & 1U);
    else if (SR1_or_SR2 == I2C_FLAG_SR2)
        return ((pI2Cx->SR2 >> flag_position) & 1U);
    
    return 0;
}


I2C_FunctionStatus_t I2C_ACKConfig(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI)
{
    if (EN_or_DI == ENABLE)
    {
        pI2Cx->CR1 |= (1U << I2C_CR1_ACK_Pos);
        return I2C_FUNC_STATUS_OK;
    }
    else if (EN_or_DI == DISABLE)
    {
        pI2Cx->CR1 &= ~(1U << I2C_CR1_ACK_Pos);
        return I2C_FUNC_STATUS_OK;
    }

    return I2C_FUNC_STATUS_ERROR;
}


I2C_FunctionStatus_t I2C_POSConfig(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI)
{
    if (EN_or_DI == ENABLE)
    {
        pI2Cx->CR1 |= (1U << I2C_CR1_POS_Pos);
        return I2C_FUNC_STATUS_OK;
    }
    else if (EN_or_DI == DISABLE)
    {
        pI2Cx->CR1 &= ~(1U << I2C_CR1_POS_Pos);
        return I2C_FUNC_STATUS_OK;
    }

    return I2C_FUNC_STATUS_ERROR;
}


uint8_t I2C_IsBusy(I2C_RegDef_t *pI2Cx)
{
    return (pI2Cx->SR2 >> I2C_SR2_BUSY_Pos) & 1U;
}


void I2C_GeneratStartCondition(I2C_RegDef_t *pI2Cx)
{
    pI2Cx->CR1 |= (1U << I2C_CR1_START_Pos);
}


void I2C_GenerateStopCondition(I2C_RegDef_t *pI2Cx)
{
    pI2Cx->CR1 |= (1U << I2C_CR1_STOP_Pos);
}


static I2C_FunctionStatus_t I2C_ExecuteAddressPhaseWrite(I2C_Handle_t *pI2C_Handle, uint16_t SlaveAddress)
{
    if (pI2C_Handle->I2C_Config.I2C_AddressMode == I2C_ADDRESS_MODE_7BIT)
    {
        SlaveAddress = (SlaveAddress << 1U);
        pI2C_Handle->pI2Cx->DR = SlaveAddress;
    }
    else if (pI2C_Handle->I2C_Config.I2C_AddressMode == I2C_ADDRESS_MODE_10BIT)
    {
        // Coming soon
    }

    // Clear ADDR flag
    while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_ADDR) == CLEAR)
    {
        if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_AF) == SET)
        {
            I2C_ClearAFFlag(pI2C_Handle->pI2Cx);
            I2C_GenerateStopCondition(pI2C_Handle->pI2Cx);
            return I2C_FUNC_STATUS_ERROR;
        }
    }

    I2C_ClearADDRFlag(pI2C_Handle->pI2Cx);
    
    return I2C_FUNC_STATUS_OK;
}


static I2C_FunctionStatus_t I2C_ExecuteAddressPhaseRead(I2C_Handle_t *pI2C_Handle, uint16_t SlaveAddress)
{
    if (pI2C_Handle->I2C_Config.I2C_AddressMode == I2C_ADDRESS_MODE_7BIT)
    {
        SlaveAddress = (SlaveAddress << 1U) | (1U);
        pI2C_Handle->pI2Cx->DR = SlaveAddress;
    }
    else if (pI2C_Handle->I2C_Config.I2C_AddressMode == I2C_ADDRESS_MODE_10BIT)
    {
        // Coming soon
    }

    // Clear ADDR flag
    while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_ADDR) == CLEAR)
    {
        if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_AF) == SET)
        {
            I2C_ClearAFFlag(pI2C_Handle->pI2Cx);
            I2C_GenerateStopCondition(pI2C_Handle->pI2Cx);
            return I2C_FUNC_STATUS_ERROR;
        }
    }

    I2C_ClearADDRFlag(pI2C_Handle->pI2Cx);
    
    return I2C_FUNC_STATUS_OK;
}


static inline void I2C_ClearADDRFlag(I2C_RegDef_t *pI2Cx)
{
    volatile uint32_t dummy_read = pI2Cx->SR1;
    dummy_read = pI2Cx->SR2;
    (void)dummy_read;
}


static inline void I2C_ClearAFFlag(I2C_RegDef_t *pI2Cx)
{
    pI2Cx->SR1 &= ~(1U << I2C_SR1_AF_Pos);
}


I2C_FunctionStatus_t I2C_MasterSendData(I2C_Handle_t *pI2C_Handle, uint8_t *pTxBuffer, uint32_t DataLength, uint16_t SlaveAddress, I2C_SR_t Sr)
{
    if (pI2C_Handle == NULL || pTxBuffer == NULL || DataLength == 0)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    // Start phase
    I2C_GeneratStartCondition(pI2C_Handle->pI2Cx);
    while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_SB) == CLEAR);

    // Address phase
    if (I2C_ExecuteAddressPhaseWrite(pI2C_Handle, SlaveAddress) != I2C_FUNC_STATUS_OK)
        return I2C_FUNC_STATUS_ERROR;

    // Send data until DataLength = 0
    while (DataLength > 0)
    {
        while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_TXE) == CLEAR);

        pI2C_Handle->pI2Cx->DR = *pTxBuffer;
        pTxBuffer++;
        DataLength--;
    }

    // Wait for TxE = 1 and BTF = 1
    while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_TXE) == CLEAR);
    while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_BTF) == CLEAR);
    
    // Stop phase
    if (Sr == I2C_SR_DISABLE)
        I2C_GenerateStopCondition(pI2C_Handle->pI2Cx);

    return I2C_FUNC_STATUS_OK;
}


I2C_FunctionStatus_t I2C_MasterReceiveData(I2C_Handle_t *pI2C_Handle, uint8_t *pRxBuffer, uint32_t DataLength, uint16_t SlaveAddress, I2C_SR_t Sr)
{
    if (pI2C_Handle == NULL || pRxBuffer == NULL || DataLength == 0)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    // Start phase
    I2C_GeneratStartCondition(pI2C_Handle->pI2Cx);
    while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_SB) == CLEAR);

    if (DataLength == 1)
    {
        // Disable ACK
        I2C_ACKConfig(pI2C_Handle->pI2Cx, DISABLE);

        // Address phase
        if (I2C_ExecuteAddressPhaseRead(pI2C_Handle, SlaveAddress) != I2C_FUNC_STATUS_OK)
            return I2C_FUNC_STATUS_ERROR;

        // Stop phase
        if (Sr == I2C_SR_DISABLE)
            I2C_GenerateStopCondition(pI2C_Handle->pI2Cx);

        // Wait for RxNE = 1
        while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_RXNE) == CLEAR);

        // Read data 1
        *(pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
        pRxBuffer++;
        DataLength--;
    }
    else if (DataLength == 2)
    {
        I2C_ACKConfig(pI2C_Handle->pI2Cx, DISABLE);
        I2C_POSConfig(pI2C_Handle->pI2Cx, ENABLE);

        // Address phase
        if (I2C_ExecuteAddressPhaseRead(pI2C_Handle, SlaveAddress) != I2C_FUNC_STATUS_OK)
            return I2C_FUNC_STATUS_ERROR;

        // Wait for BTF = 1
        while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_BTF) == CLEAR);

        // Stop phase
        if (Sr == I2C_SR_DISABLE)
            I2C_GenerateStopCondition(pI2C_Handle->pI2Cx);

        // Read data 1 and data 2
        while (DataLength > 0)
        {
            *(pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
            pRxBuffer++;
            DataLength--;
        }

        I2C_POSConfig(pI2C_Handle->pI2Cx, DISABLE);
    }
    else
    {
        // Address phase
        if (I2C_ExecuteAddressPhaseRead(pI2C_Handle, SlaveAddress) != I2C_FUNC_STATUS_OK)
            return I2C_FUNC_STATUS_ERROR;
        
        while (DataLength > 3)
        {
            // Wait for RxNE = 1
            while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_RXNE) == CLEAR);

            *(pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
            pRxBuffer++;
            DataLength--;
        }

        // Wait for BTF = 1
        while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_BTF) == CLEAR);

        // Disable ACK
        I2C_ACKConfig(pI2C_Handle->pI2Cx, DISABLE);

        // Read data N - 2
        *(pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
        pRxBuffer++;
        DataLength--;
        
        // Wait for BTF = 1
        while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_BTF) == CLEAR);

        // Stop phase
        if (Sr == I2C_SR_DISABLE)
            I2C_GenerateStopCondition(pI2C_Handle->pI2Cx);

        // Read data N - 1 and N
        while (DataLength > 0)
        {
            *(pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
            pRxBuffer++;
            DataLength--;
        }
    }

    if (pI2C_Handle->I2C_Config.I2C_ACKControl == I2C_ACK_CONTROL_ENABLE)
        I2C_ACKConfig(pI2C_Handle->pI2Cx, ENABLE);
    
    return I2C_FUNC_STATUS_OK;
}


I2C_FunctionStatus_t I2C_MasterSendDataIT(I2C_Handle_t *pI2C_Handle, uint8_t *pTxBuffer, uint32_t DataLength, uint16_t SlaveAddress, I2C_SR_t Sr)
{
    if (pI2C_Handle == NULL || pTxBuffer == NULL || DataLength == 0)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    if (pI2C_Handle->TxRxState != I2C_APP_STATUS_READY)
        return I2C_FUNC_STATUS_BUSY;
    
    pI2C_Handle->pTxBuffer = pTxBuffer;
    pI2C_Handle->TxLen = DataLength;
    pI2C_Handle->TxRxState = I2C_APP_STATUS_EV_TX;
    pI2C_Handle->DevAddr = SlaveAddress;
    pI2C_Handle->Sr = Sr;

    // Start phase
    I2C_GeneratStartCondition(pI2C_Handle->pI2Cx);

    // Enable Error interrupt enable bit
    SET_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITERREN_Pos);

    // Enable Event interrupt enable bit
    SET_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITEVTEN_Pos);

    // Enable Buffer interrupt enable bit
    SET_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITBUFEN_Pos);

    return I2C_FUNC_STATUS_OK;
}


I2C_FunctionStatus_t I2C_MasterReceiveDataIT(I2C_Handle_t *pI2C_Handle, uint8_t *pRxBuffer, uint32_t DataLength, uint16_t SlaveAddress, I2C_SR_t Sr)
{
    if (pI2C_Handle == NULL || pRxBuffer == NULL || DataLength == 0)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    if (pI2C_Handle->TxRxState != I2C_APP_STATUS_READY)
        return I2C_FUNC_STATUS_BUSY;

    pI2C_Handle->pRxBuffer = pRxBuffer;
    pI2C_Handle->RxLen = DataLength;
    pI2C_Handle->TxRxState = I2C_APP_STATUS_EV_RX;
    pI2C_Handle->DevAddr = SlaveAddress;
    pI2C_Handle->Sr = Sr;

    // Start phase
    I2C_GeneratStartCondition(pI2C_Handle->pI2Cx);

    // Enable Error interrupt enable bit
    SET_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITERREN_Pos);

    // Enable Event interrupt enable bit
    SET_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITEVTEN_Pos);

    // Enable Buffer interrupt enable bit
    SET_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITBUFEN_Pos);

    return I2C_FUNC_STATUS_OK;
}


static uint32_t I2C_GetPendingEvents(I2C_RegDef_t *pI2Cx)
{
    uint32_t events = 0;
    uint8_t active_ITEVTEN = READ_BIT(pI2Cx->CR2, I2C_CR2_ITEVTEN_Pos);
    uint8_t active_ITBUFEN = READ_BIT(pI2Cx->CR2, I2C_CR2_ITBUFEN_Pos);

    // Active only ITEVTEN bit
    if (active_ITEVTEN)
    {
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_SB))
            events |= I2C_IRQ_EVENT_SB;
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_ADDR))
            events |= I2C_IRQ_EVENT_ADDR;
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_ADD10))
            events |= I2C_IRQ_EVENT_ADD10;
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_STOPF))
            events |= I2C_IRQ_EVENT_STOPF;
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_BTF))
            events |= I2C_IRQ_EVENT_BTF;
    }

    // Active ITEVTEN and ITBUFEN bits
    if (active_ITEVTEN && active_ITBUFEN)
    {
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_RXNE))
            events |= I2C_IRQ_EVENT_RXNE;
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_TXE))
            events |= I2C_IRQ_EVENT_TXE;
    }

    return events;
}


static uint32_t I2C_GetPendingErrors(I2C_RegDef_t *pI2Cx)
{
    uint32_t errors = 0;
    uint8_t active_ITERREN = READ_BIT(pI2Cx->CR2, I2C_CR2_ITERREN_Pos);

    if (active_ITERREN)
    {
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_BERR))
            errors |= I2C_IRQ_ERROR_BERR;
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_ARLO))
            errors |= I2C_IRQ_ERROR_ARLO;
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_AF))
            errors |= I2C_IRQ_ERROR_AF;
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_OVR))
            errors |= I2C_IRQ_ERROR_OVR;
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_PECERR))
            errors |= I2C_IRQ_ERROR_PECERR;
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_TIMEOUT))
            errors |= I2C_IRQ_ERROR_TIMEOUT;
        if (I2C_GetFlagStatus(pI2Cx, I2C_FLAG_SMBALERT))
            errors |= I2C_IRQ_ERROR_SMBALERT;
    }

    return errors;
}


static void I2C_ExecuteAddressPhaseWriteIT(I2C_Handle_t *pI2C_Handle, uint16_t SlaveAddress)
{
    if (pI2C_Handle->I2C_Config.I2C_AddressMode == I2C_ADDRESS_MODE_7BIT)
    {
        SlaveAddress = (SlaveAddress << 1U);
        pI2C_Handle->pI2Cx->DR = SlaveAddress;
    }
    else if (pI2C_Handle->I2C_Config.I2C_AddressMode == I2C_ADDRESS_MODE_10BIT)
    {
        // Coming soon
    }
}


static void I2C_ExecuteAddressPhaseReadIT(I2C_Handle_t *pI2C_Handle, uint16_t SlaveAddress)
{
    if (pI2C_Handle->I2C_Config.I2C_AddressMode == I2C_ADDRESS_MODE_7BIT)
    {
        SlaveAddress = (SlaveAddress << 1U) | (1U);
        pI2C_Handle->pI2Cx->DR = SlaveAddress;
    }
    else if (pI2C_Handle->I2C_Config.I2C_AddressMode == I2C_ADDRESS_MODE_10BIT)
    {
        // Coming soon
    }
}


static void I2C_EV_SB_Handler(I2C_Handle_t *pI2C_Handle)
{
    (void)pI2C_Handle->pI2Cx->SR1;

    if (pI2C_Handle->TxRxState == I2C_APP_STATUS_EV_TX)
        I2C_ExecuteAddressPhaseWriteIT(pI2C_Handle, pI2C_Handle->DevAddr);
    else if (pI2C_Handle->TxRxState == I2C_APP_STATUS_EV_RX)
        I2C_ExecuteAddressPhaseReadIT(pI2C_Handle, pI2C_Handle->DevAddr);
}


static void I2C_EV_ADDR_Handler(I2C_Handle_t *pI2C_Handle)
{
    if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_MSL)) // Master Mode
    {
        if (pI2C_Handle->TxRxState == I2C_APP_STATUS_EV_RX)
        {
            if (pI2C_Handle->RxLen == 1)
            {
                I2C_ACKConfig(pI2C_Handle->pI2Cx, DISABLE);
            }
            else if (pI2C_Handle->RxLen == 2)
            {
                I2C_ACKConfig(pI2C_Handle->pI2Cx, DISABLE);
                I2C_POSConfig(pI2C_Handle->pI2Cx, ENABLE);
            }
        }

        // Clear ADDR bit
        volatile uint32_t dummy_read = pI2C_Handle->pI2Cx->SR1;
        dummy_read = pI2C_Handle->pI2Cx->SR2;
        (void)dummy_read;
    }
    else // Slave Mode
    {
        // Clear ADDR bit
        volatile uint32_t dummy_read = pI2C_Handle->pI2Cx->SR1;
        dummy_read = pI2C_Handle->pI2Cx->SR2;
        (void)dummy_read;
    }
}


static void I2C_EV_ADD10_Handler(I2C_Handle_t *pI2C_Handle)
{
    (void)(pI2C_Handle);
    // Coming soon
}


static void I2C_EV_STOPF_Handler(I2C_Handle_t *pI2C_Handle)
{
    (void)pI2C_Handle->pI2Cx->SR1;
    pI2C_Handle->pI2Cx->CR1 |= 0U;

    I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATUS_EV_STOP_DETECTION);
}


static void I2C_EV_BTF_Handler(I2C_Handle_t *pI2C_Handle)
{
    if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_MSL)) // Master Mode
    {
        if (pI2C_Handle->TxRxState == I2C_APP_STATUS_EV_TX)
        {
            if (pI2C_Handle->TxLen == 0)
            {
                if (pI2C_Handle->Sr == I2C_SR_DISABLE)
                    I2C_GenerateStopCondition(pI2C_Handle->pI2Cx);
                
                I2C_CloseTx(pI2C_Handle);
                I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATUS_EV_TX_COMPLETE);
            }
            else
            {
                pI2C_Handle->pI2Cx->DR = *(pI2C_Handle->pTxBuffer);
                pI2C_Handle->pTxBuffer++;
                pI2C_Handle->TxLen--;
            }
        }
        else if (pI2C_Handle->TxRxState == I2C_APP_STATUS_EV_RX)
        {
            if (pI2C_Handle->RxLen > 3)
            {
                *(pI2C_Handle->pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
                pI2C_Handle->pRxBuffer++;
                pI2C_Handle->RxLen--;
            }
            else if (pI2C_Handle->RxLen == 3)
            {
                I2C_ACKConfig(pI2C_Handle->pI2Cx, DISABLE);

                *(pI2C_Handle->pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
                pI2C_Handle->pRxBuffer++;
                pI2C_Handle->RxLen--;
            }
            else if (pI2C_Handle->RxLen == 2)
            {
                if (pI2C_Handle->Sr == I2C_SR_DISABLE)
                    I2C_GenerateStopCondition(pI2C_Handle->pI2Cx);

                for (uint8_t i = 1; i <= 2; i += 1)
                {
                    *(pI2C_Handle->pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
                    pI2C_Handle->pRxBuffer++;
                    pI2C_Handle->RxLen--;
                }

                I2C_CloseRx(pI2C_Handle);
                I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATUS_EV_RX_COMPLETE);
            }
        }
    }
    else // Slave Mode
    {
        if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_TRA))
            I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATUS_EV_TX_REQUEST);
        else
            I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATUS_EV_RX_REQUEST);
    }
}


static void I2C_EV_RXNE_Handler(I2C_Handle_t *pI2C_Handle)
{
    if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_MSL)) // Master Mode
    {
        if (pI2C_Handle->TxRxState == I2C_APP_STATUS_EV_RX)
        {
            if (pI2C_Handle->RxLen > 3)
            {
                *(pI2C_Handle->pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
                pI2C_Handle->pRxBuffer++;
                pI2C_Handle->RxLen--;
            }
            else if (pI2C_Handle->RxLen == 1)
            {
                if (pI2C_Handle->Sr == I2C_SR_DISABLE)
                    I2C_GenerateStopCondition(pI2C_Handle->pI2Cx);

                *(pI2C_Handle->pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
                pI2C_Handle->pRxBuffer++;
                pI2C_Handle->RxLen--;

                I2C_CloseRx(pI2C_Handle);
                I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATUS_EV_RX_COMPLETE);
            }
        }
    }
    else // Slave Mode
    {
        if (!I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_TRA))
            I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATUS_EV_RX_REQUEST);
    }
}


static void I2C_EV_TXE_Handler(I2C_Handle_t *pI2C_Handle)
{
    if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_MSL)) // Master Mode
    {
        if (pI2C_Handle->TxRxState == I2C_APP_STATUS_EV_TX)
        {
            if (pI2C_Handle->TxLen > 0)
            {
                pI2C_Handle->pI2Cx->DR = *(pI2C_Handle->pTxBuffer);
                pI2C_Handle->pTxBuffer++;
                pI2C_Handle->TxLen--;
            }
            else
                CLEAR_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITBUFEN_Pos);
        }
    }
    else // Slave Mode
    {
        if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_TRA))
            I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATUS_EV_TX_REQUEST);
    }
}


void I2C_EV_IRQHandling(I2C_Handle_t *pI2C_Handle)
{
    uint32_t events = I2C_GetPendingEvents(pI2C_Handle->pI2Cx);

    if (events & I2C_IRQ_EVENT_SB)
        I2C_EV_SB_Handler(pI2C_Handle);
    if (events & I2C_IRQ_EVENT_ADDR)
        I2C_EV_ADDR_Handler(pI2C_Handle);
    if (events & I2C_IRQ_EVENT_ADD10)
        I2C_EV_ADD10_Handler(pI2C_Handle);
    if (events & I2C_IRQ_EVENT_BTF)
        I2C_EV_BTF_Handler(pI2C_Handle);
    if ((events & I2C_IRQ_EVENT_RXNE) && !(events & I2C_IRQ_EVENT_BTF))
        I2C_EV_RXNE_Handler(pI2C_Handle);
    if ((events & I2C_IRQ_EVENT_TXE) && !(events & I2C_IRQ_EVENT_BTF))
        I2C_EV_TXE_Handler(pI2C_Handle);
    if (events & I2C_IRQ_EVENT_STOPF)
        I2C_EV_STOPF_Handler(pI2C_Handle);
}


static void I2C_ER_BERR_Handler(I2C_Handle_t *pI2C_Handle) {
    CLEAR_BIT(pI2C_Handle->pI2Cx->SR1, I2C_SR1_BERR_Pos);
    I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATUS_ER_BERR);
}

static void I2C_ER_ARLO_Handler(I2C_Handle_t *pI2C_Handle) {
    CLEAR_BIT(pI2C_Handle->pI2Cx->SR1, I2C_SR1_ARLO_Pos);
    I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATUS_ER_ARLO);
}

static void I2C_ER_AF_Handler(I2C_Handle_t *pI2C_Handle) {
    CLEAR_BIT(pI2C_Handle->pI2Cx->SR1, I2C_SR1_AF_Pos);

    if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_MSL)) // Master Mode
        I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATUS_ER_AF);
    else // Slave Mode
        I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATUS_EV_AF_DETECTION);
}

static void I2C_ER_OVR_Handler(I2C_Handle_t *pI2C_Handle) {
    CLEAR_BIT(pI2C_Handle->pI2Cx->SR1, I2C_SR1_OVR_Pos);
    I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATUS_ER_OVR);
}

static void I2C_ER_PECERR_Handler(I2C_Handle_t *pI2C_Handle) {
    CLEAR_BIT(pI2C_Handle->pI2Cx->SR1, I2C_SR1_PECERR_Pos);
    I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATUS_ER_PECERR);
}

static void I2C_ER_TIMEOUT_Handler(I2C_Handle_t *pI2C_Handle) {
    CLEAR_BIT(pI2C_Handle->pI2Cx->SR1, I2C_SR1_TIMEOUT_Pos);
    I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATUS_ER_TIMEOUT);
}

static void I2C_ER_SMBALERT_Handler(I2C_Handle_t *pI2C_Handle) {
    CLEAR_BIT(pI2C_Handle->pI2Cx->SR1, I2C_SR1_SMBALERT_Pos);
    I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATUS_ER_SMBALERT);
}


void I2C_ER_IRQHandling(I2C_Handle_t *pI2C_Handle)
{
    uint32_t errors = I2C_GetPendingErrors(pI2C_Handle->pI2Cx);

    if (errors & I2C_IRQ_ERROR_BERR)
        I2C_ER_BERR_Handler(pI2C_Handle);
    if (errors & I2C_IRQ_ERROR_ARLO)
        I2C_ER_ARLO_Handler(pI2C_Handle);
    if (errors & I2C_IRQ_ERROR_AF)
        I2C_ER_AF_Handler(pI2C_Handle);
    if (errors & I2C_IRQ_ERROR_OVR)
        I2C_ER_OVR_Handler(pI2C_Handle);
    if (errors & I2C_IRQ_ERROR_PECERR)
        I2C_ER_PECERR_Handler(pI2C_Handle);
    if (errors & I2C_IRQ_ERROR_TIMEOUT)
        I2C_ER_TIMEOUT_Handler(pI2C_Handle);
    if (errors & I2C_IRQ_ERROR_SMBALERT)
        I2C_ER_SMBALERT_Handler(pI2C_Handle);
}


void I2C_CloseTx(I2C_Handle_t *pI2C_Handle)
{
    CLEAR_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITBUFEN_Pos);
    CLEAR_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITEVTEN_Pos);
    CLEAR_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITERREN_Pos);
    
    pI2C_Handle->pTxBuffer = NULL;
    pI2C_Handle->TxLen = 0;
    pI2C_Handle->TxRxState = I2C_APP_STATUS_READY;
}


void I2C_CloseRx(I2C_Handle_t *pI2C_Handle)
{
    CLEAR_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITBUFEN_Pos);
    CLEAR_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITEVTEN_Pos);
    CLEAR_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITERREN_Pos);

    pI2C_Handle->pRxBuffer = NULL;
    pI2C_Handle->RxLen = 0;
    pI2C_Handle->TxRxState = I2C_APP_STATUS_READY;

    I2C_POSConfig(pI2C_Handle->pI2Cx, DISABLE);

    if (pI2C_Handle->I2C_Config.I2C_ACKControl == I2C_ACK_CONTROL_ENABLE)
        I2C_ACKConfig(pI2C_Handle->pI2Cx, ENABLE);
}


__weak void I2C_AppEventCallBack(I2C_Handle_t *pI2C_Handle, I2C_AppState_t AppState)
{
    (void)(pI2C_Handle);
    (void)(AppState);
}


__weak void I2C_AppErrorCallBack(I2C_Handle_t *pI2C_Handle, I2C_AppState_t AppState)
{
    (void)(pI2C_Handle);
    (void)(AppState);
}


void I2C_SlaveSendData(I2C_Handle_t *pI2C_Handle, uint8_t *pTxBuffer)
{
    pI2C_Handle->pI2Cx->DR = *pTxBuffer;
}


void I2C_SlaveReceiveData(I2C_Handle_t *pI2C_Handle, uint8_t *pRxBuffer)
{
    *pRxBuffer = (uint8_t)(pI2C_Handle->pI2Cx->DR);
}


void I2C_ActiveSlaveModeInterrupt(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI)
{
    if (EN_or_DI == ENABLE)
    {
        SET_BIT(pI2Cx->CR2, I2C_CR2_ITERREN_Pos);
        SET_BIT(pI2Cx->CR2, I2C_CR2_ITEVTEN_Pos);
        SET_BIT(pI2Cx->CR2, I2C_CR2_ITBUFEN_Pos);
    }
    else if (EN_or_DI == DISABLE)
    {
        CLEAR_BIT(pI2Cx->CR2, I2C_CR2_ITERREN_Pos);
        CLEAR_BIT(pI2Cx->CR2, I2C_CR2_ITEVTEN_Pos);
        CLEAR_BIT(pI2Cx->CR2, I2C_CR2_ITBUFEN_Pos);
    }
}