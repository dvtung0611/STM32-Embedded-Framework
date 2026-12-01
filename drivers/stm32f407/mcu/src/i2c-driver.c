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

static uint8_t I2C_IsValidInstance(const I2C_RegDef_t *pI2Cx);

static I2C_FunctionStatus_t I2C_ExecuteAddressPhaseWrite(I2C_Handle_t *pI2C_Handle, uint16_t SlaveAddress);
static I2C_FunctionStatus_t I2C_ExecuteAddressPhaseRead(I2C_Handle_t *pI2C_Handle, uint16_t SlaveAddress);
static void I2C_ExecuteAddressPhaseWriteIT(I2C_Handle_t *pI2C_Handle, uint16_t SlaveAddress);
static void I2C_ExecuteAddressPhaseReadIT(I2C_Handle_t *pI2C_Handle, uint16_t SlaveAddress);

static inline void I2C_ClearADDRFlag(I2C_RegDef_t *pI2Cx);
static inline void I2C_ClearSR1ErrorFlag(I2C_RegDef_t *pI2Cx, uint8_t FlagPos);

static uint32_t I2C_GetPendingEvents(const I2C_RegDef_t *pI2Cx);
static uint32_t I2C_GetPendingErrors(const I2C_RegDef_t *pI2Cx);

static I2C_FunctionStatus_t I2C_EV_SB_Handler(I2C_Handle_t *pI2C_Handle);
static I2C_FunctionStatus_t I2C_EV_ADDR_Handler(I2C_Handle_t *pI2C_Handle);
static I2C_FunctionStatus_t I2C_EV_ADD10_Handler(I2C_Handle_t *pI2C_Handle);
static I2C_FunctionStatus_t I2C_EV_STOPF_Handler(I2C_Handle_t *pI2C_Handle);
static I2C_FunctionStatus_t I2C_EV_BTF_Handler(I2C_Handle_t *pI2C_Handle);
static I2C_FunctionStatus_t I2C_EV_RXNE_Handler(I2C_Handle_t *pI2C_Handle);
static I2C_FunctionStatus_t I2C_EV_TXE_Handler(I2C_Handle_t *pI2C_Handle);

static void I2C_ER_BERR_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_ER_ARLO_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_ER_AF_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_ER_OVR_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_ER_PECERR_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_ER_TIMEOUT_Handler(I2C_Handle_t *pI2C_Handle);
static void I2C_ER_SMBALERT_Handler(I2C_Handle_t *pI2C_Handle);


/* ================================================ STATIC HELPERS ================================================== */

/**
 * @brief Verify whether pI2Cx points to a valid STM32F407 I2C instance (I2C1, I2C2, I2C3)
 */
static uint8_t I2C_IsValidInstance(const I2C_RegDef_t *pI2Cx)
{
    if (pI2Cx == I2C1 || pI2Cx == I2C2 || pI2Cx == I2C3)
        return SET;

    return CLEAR;
}


/* ====================================================== APIs ====================================================== */

I2C_FunctionStatus_t I2C_PeripheralClockControl(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI)
{
    // Validate enable/disable state before touching RCC registers
    if (EN_or_DI != ENABLE && EN_or_DI != DISABLE)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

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
    if (I2C_IsValidInstance(pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    I2C_ACKControl_t ACKControl = pI2C_Handle->I2C_Config.I2C_ACKControl;
    I2C_AddressMode_t AddressMode = pI2C_Handle->I2C_Config.I2C_AddressMode;
    I2C_DualAddress_t DualAddressMode = pI2C_Handle->I2C_Config.I2C_DualAddressMode;
    uint16_t DeviceAddress = pI2C_Handle->I2C_Config.I2C_DeviceAddress;
    uint16_t SecondaryAddress = pI2C_Handle->I2C_Config.I2C_SecondaryAddress;
    I2C_SCLSpeed_t SCLSpeed = pI2C_Handle->I2C_Config.I2C_SCLSpeed;
    I2C_FMDutyCycle_t FMDutyCycle = pI2C_Handle->I2C_Config.I2C_FMDutyCycle;
    I2C_ClockStretch_t ClockStretch = pI2C_Handle->I2C_Config.I2C_ClockStretch;
    I2C_GeneralCall_t GeneralCall = pI2C_Handle->I2C_Config.I2C_GeneralCall;

    uint32_t tempreg_cr1 = I2C_CR1_RESET_VALUE;
    uint32_t tempreg_cr2 = I2C_CR2_RESET_VALUE;
    uint32_t tempreg_oar1 = I2C_OAR1_RESET_VALUE;
    uint32_t tempreg_oar2 = I2C_OAR2_RESET_VALUE;
    uint32_t tempreg_ccr = I2C_CCR_RESET_VALUE;
    uint32_t tempreg_trise = I2C_TRISE_RESET_VALUE;

    // Configure ACK
    if (ACKControl == I2C_ACK_CONTROL_ENABLE)
        SET_BIT(tempreg_cr1, I2C_CR1_ACK_Pos);
    else if (ACKControl == I2C_ACK_CONTROL_DISABLE)
        CLEAR_BIT(tempreg_cr1, I2C_CR1_ACK_Pos);
    else
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    // Configure address mode (7 or 10 bits) and dual address mode with address range validation
    tempreg_oar1 &= ~(1023U << I2C_OAR1_ADD10_Pos);
    tempreg_oar1 |= (1U << 14U); // Bit 14 should always be kept at 1 by software (RM0090 Section 27.6.3)
    if (AddressMode == I2C_ADDRESS_MODE_7BIT)
    {
        if (DeviceAddress > 0x7FU)
            return I2C_FUNC_STATUS_INVALID_PARAMETER;

        tempreg_oar1 |= ((DeviceAddress & 0x7FU) << I2C_OAR1_ADD7_Pos);
        CLEAR_BIT(tempreg_oar1, I2C_OAR1_ADDMODE_Pos);

        if (DualAddressMode == I2C_DUAL_ADDRESS_MODE_ENABLE)
        {
            if (SecondaryAddress > 0x7FU)
                return I2C_FUNC_STATUS_INVALID_PARAMETER;

            tempreg_oar2 &= ~(127U << I2C_OAR2_ADD2_Pos);
            tempreg_oar2 |= ((SecondaryAddress & 0x7FU) << I2C_OAR2_ADD2_Pos);
            SET_BIT(tempreg_oar2, I2C_OAR2_ENDUAL_Pos);
        }
        else if (DualAddressMode == I2C_DUAL_ADDRESS_MODE_DISABLE)
        {
            tempreg_oar2 &= ~(127U << I2C_OAR2_ADD2_Pos);
            CLEAR_BIT(tempreg_oar2, I2C_OAR2_ENDUAL_Pos);
        }
        else
            return I2C_FUNC_STATUS_INVALID_PARAMETER;
    }
    else if (AddressMode == I2C_ADDRESS_MODE_10BIT)
    {
        // Dual addressing is only supported in 7-bit addressing mode (RM0090 Section 27.3.2)
        if (DeviceAddress > 0x03FFU || DualAddressMode != I2C_DUAL_ADDRESS_MODE_DISABLE)
            return I2C_FUNC_STATUS_INVALID_PARAMETER;

        tempreg_oar1 |= ((DeviceAddress & 0x03FFU) << I2C_OAR1_ADD10_Pos);
        SET_BIT(tempreg_oar1, I2C_OAR1_ADDMODE_Pos);
        tempreg_oar2 = I2C_OAR2_RESET_VALUE;
    }
    else
        return I2C_FUNC_STATUS_INVALID_PARAMETER;
    
    // Configure the FREQ field (RM0090 Section 27.6.2: valid peripheral clock range is 2..50 MHz)
    uint32_t freq = (RCC_GetI2CClockFreq() / 1000000U);
    if (freq < 2U || freq > 50U)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    tempreg_cr2 &= ~(63U << I2C_CR2_FREQ_Pos);
    tempreg_cr2 |= ((freq & 63U) << I2C_CR2_FREQ_Pos);

    // CCR calculations and hardware range checks (RM0090 Section 27.6.8)
    tempreg_ccr &= ~(4095U << I2C_CCR_CCR_Pos);
    uint32_t f_pclk1 = RCC_GetPCLK1Freq();
    uint32_t ccr_value = 0U;

    if (SCLSpeed == I2C_SCL_SPEED_STANDARD_MODE)
    {
        CLEAR_BIT(tempreg_ccr, I2C_CCR_FS_Pos);

        ccr_value = f_pclk1 / SCLSpeed / 2U;
        if (ccr_value < 4U || ccr_value > 0x0FFFU) // Sm mode minimum CCR is 0x04
            return I2C_FUNC_STATUS_INVALID_PARAMETER;
    }
    else if (SCLSpeed == I2C_SCL_SPEED_FAST_MODE_200K || SCLSpeed == I2C_SCL_SPEED_FAST_MODE_400K)
    {
        if (freq < 4U) // Fast mode requires PCLK1 >= 4 MHz (RM0090 Section 27.6.2)
            return I2C_FUNC_STATUS_INVALID_PARAMETER;

        SET_BIT(tempreg_ccr, I2C_CCR_FS_Pos);

        if (FMDutyCycle == I2C_FM_DUTY_CYCLE_2)
        {
            CLEAR_BIT(tempreg_ccr, I2C_CCR_DUTY_Pos);
            ccr_value = f_pclk1 / SCLSpeed / 3U;
        }
        else if (FMDutyCycle == I2C_FM_DUTY_CYCLE_16_9)
        {
            SET_BIT(tempreg_ccr, I2C_CCR_DUTY_Pos);
            ccr_value = f_pclk1 / SCLSpeed / 25U;
        }
        else
            return I2C_FUNC_STATUS_INVALID_PARAMETER;

        if (ccr_value == 0U || ccr_value > 0x0FFFU)
            return I2C_FUNC_STATUS_INVALID_PARAMETER;
    }
    else
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    tempreg_ccr |= ((ccr_value & 0x0FFFU) << I2C_CCR_CCR_Pos);

    // Configure general call
    if (GeneralCall == I2C_GENERAL_CALL_DISABLE)
        CLEAR_BIT(tempreg_cr1, I2C_CR1_ENGC_Pos);
    else if (GeneralCall == I2C_GENERAL_CALL_ENABLE)
        SET_BIT(tempreg_cr1, I2C_CR1_ENGC_Pos);
    else
        return I2C_FUNC_STATUS_INVALID_PARAMETER;
    
    // Configure clock stretching
    if (ClockStretch == I2C_CLOCK_STRETCH_DISABLE)
        SET_BIT(tempreg_cr1, I2C_CR1_NOSTRETCH_Pos);
    else if (ClockStretch == I2C_CLOCK_STRETCH_ENABLE)
        CLEAR_BIT(tempreg_cr1, I2C_CR1_NOSTRETCH_Pos);
    else
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    // TRISE Configuration
    uint32_t pclk1_mhz = f_pclk1 / 1000000U;
    uint32_t trise_value;
    if (SCLSpeed == I2C_SCL_SPEED_STANDARD_MODE)
        trise_value = (pclk1_mhz * I2C_MAX_RISE_TIME_STANDARD_NS / 1000U) + 1U; // 1000ns
    else if (SCLSpeed == I2C_SCL_SPEED_FAST_MODE_200K || SCLSpeed == I2C_SCL_SPEED_FAST_MODE_400K)
        trise_value = (pclk1_mhz * I2C_MAX_RISE_TIME_FAST_NS / 1000U) + 1U; // 300ns
    else
        return I2C_FUNC_STATUS_INVALID_PARAMETER;
    
    tempreg_trise = (trise_value & I2C_TRISE_MASK);

    // Enable clock for the I2C peripheral and apply configuration
    I2C_PeripheralClockControl(pI2Cx, ENABLE);

    pI2Cx->CR1 = tempreg_cr1;
    pI2Cx->CR2 = tempreg_cr2;
    pI2Cx->OAR1 = tempreg_oar1;
    pI2Cx->OAR2 = tempreg_oar2;
    pI2Cx->CCR = tempreg_ccr;
    pI2Cx->TRISE = tempreg_trise;

    // Initialize runtime state and transfer buffers for interrupt mode
    pI2C_Handle->pTxBuffer = NULL;
    pI2C_Handle->pRxBuffer = NULL;
    pI2C_Handle->TxLen = 0U;
    pI2C_Handle->RxLen = 0U;
    pI2C_Handle->TxRxState = I2C_APP_STATE_READY;
    pI2C_Handle->DevAddr = 0U;
    pI2C_Handle->Sr = I2C_SR_DISABLE;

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
    if (I2C_IsValidInstance(pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_ERROR;

    if (EN_or_DI == ENABLE)
    {
        SET_BIT(pI2Cx->CR1, I2C_CR1_PE_Pos);
        return I2C_FUNC_STATUS_OK;
    }
    else if (EN_or_DI == DISABLE)
    {
        CLEAR_BIT(pI2Cx->CR1, I2C_CR1_PE_Pos);
        return I2C_FUNC_STATUS_OK;
    }

    return I2C_FUNC_STATUS_INVALID_PARAMETER;
}


uint8_t I2C_GetFlagStatus(I2C_RegDef_t *pI2Cx, uint32_t FlagName)
{
    if (I2C_IsValidInstance(pI2Cx) == CLEAR)
        return CLEAR;

    uint32_t SR1_or_SR2 = FlagName & I2C_SR_MASK;
    uint32_t flag_position = FlagName & I2C_FLAGPOS_MASK;

    // Valid SR1/SR2 status flags reside within bits [15:0]
    if (flag_position > 15U)
        return CLEAR;

    if (SR1_or_SR2 == I2C_FLAG_SR1)
        return (uint8_t)READ_BIT(pI2Cx->SR1, flag_position);
    else if (SR1_or_SR2 == I2C_FLAG_SR2)
        return (uint8_t)READ_BIT(pI2Cx->SR2, flag_position);
    
    return CLEAR;
}


I2C_FunctionStatus_t I2C_ACKConfig(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI)
{
    if (I2C_IsValidInstance(pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_ERROR;

    if (EN_or_DI == ENABLE)
    {
        SET_BIT(pI2Cx->CR1, I2C_CR1_ACK_Pos);
        return I2C_FUNC_STATUS_OK;
    }
    else if (EN_or_DI == DISABLE)
    {
        CLEAR_BIT(pI2Cx->CR1, I2C_CR1_ACK_Pos);
        return I2C_FUNC_STATUS_OK;
    }

    return I2C_FUNC_STATUS_INVALID_PARAMETER;
}


I2C_FunctionStatus_t I2C_POSConfig(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI)
{
    if (I2C_IsValidInstance(pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_ERROR;

    if (EN_or_DI == ENABLE)
    {
        SET_BIT(pI2Cx->CR1, I2C_CR1_POS_Pos);
        return I2C_FUNC_STATUS_OK;
    }
    else if (EN_or_DI == DISABLE)
    {
        CLEAR_BIT(pI2Cx->CR1, I2C_CR1_POS_Pos);
        return I2C_FUNC_STATUS_OK;
    }

    return I2C_FUNC_STATUS_INVALID_PARAMETER;
}


uint8_t I2C_IsBusy(I2C_RegDef_t *pI2Cx)
{
    if (I2C_IsValidInstance(pI2Cx) == CLEAR)
        return CLEAR;

    return (uint8_t)READ_BIT(pI2Cx->SR2, I2C_SR2_BUSY_Pos);
}


/**
 * @brief Generate START or repeated START condition on the I2C bus (CR1.START)
 */
I2C_FunctionStatus_t I2C_GeneratStartCondition(I2C_RegDef_t *pI2Cx)
{
    if (I2C_IsValidInstance(pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_ERROR;

    SET_BIT(pI2Cx->CR1, I2C_CR1_START_Pos);
    return I2C_FUNC_STATUS_OK;
}


/**
 * @brief Generate STOP condition on the I2C bus (CR1.STOP)
 */
I2C_FunctionStatus_t I2C_GenerateStopCondition(I2C_RegDef_t *pI2Cx)
{
    if (I2C_IsValidInstance(pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_ERROR;

    SET_BIT(pI2Cx->CR1, I2C_CR1_STOP_Pos);
    return I2C_FUNC_STATUS_OK;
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
            I2C_ClearSR1ErrorFlag(pI2C_Handle->pI2Cx, I2C_SR1_AF_Pos);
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
            I2C_ClearSR1ErrorFlag(pI2C_Handle->pI2Cx, I2C_SR1_AF_Pos);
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


/**
 * @brief Atomically clear a single rc_w0 error flag in I2C_SR1 without RMW races
 *
 * @details Bits [15, 14, 12..8] in I2C_SR1 are rc_w0 (mask 0xDF00U). Writing 0 to FlagPos
 *          and 1s to the remaining rc_w0 bits clears only FlagPos while keeping reserved
 *          bits [13, 5] at 0 and preserving concurrent error flags.
 */
static inline void I2C_ClearSR1ErrorFlag(I2C_RegDef_t *pI2Cx, uint8_t FlagPos)
{
    pI2Cx->SR1 = (0xDF00U & ~(1U << FlagPos));
}


I2C_FunctionStatus_t I2C_MasterSendData(I2C_Handle_t *pI2C_Handle, uint8_t *pTxBuffer, uint32_t DataLength, uint16_t SlaveAddress, I2C_SR_t Sr)
{
    // Validate handle, peripheral instance, buffer, length, 7-bit slave address, and repeated-start option
    if (pI2C_Handle == NULL || pTxBuffer == NULL || DataLength == 0U)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    if (I2C_IsValidInstance(pI2C_Handle->pI2Cx) == CLEAR ||
        pI2C_Handle->I2C_Config.I2C_AddressMode != I2C_ADDRESS_MODE_7BIT ||
        SlaveAddress > 0x7FU ||
        (Sr != I2C_SR_DISABLE && Sr != I2C_SR_ENABLE))
    {
        return I2C_FUNC_STATUS_INVALID_PARAMETER;
    }

    if (pI2C_Handle->TxRxState != I2C_APP_STATE_READY)
        return I2C_FUNC_STATUS_BUSY;

    // Start phase
    I2C_GeneratStartCondition(pI2C_Handle->pI2Cx);
    while (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_SB) == CLEAR);

    // Address phase
    if (I2C_ExecuteAddressPhaseWrite(pI2C_Handle, SlaveAddress) != I2C_FUNC_STATUS_OK)
        return I2C_FUNC_STATUS_ERROR;

    // Send data until DataLength = 0
    while (DataLength > 0U)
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
    // Validate handle, peripheral instance, buffer, length, 7-bit slave address, and repeated-start option
    if (pI2C_Handle == NULL || pRxBuffer == NULL || DataLength == 0U)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    if (I2C_IsValidInstance(pI2C_Handle->pI2Cx) == CLEAR ||
        pI2C_Handle->I2C_Config.I2C_AddressMode != I2C_ADDRESS_MODE_7BIT ||
        SlaveAddress > 0x7FU ||
        (Sr != I2C_SR_DISABLE && Sr != I2C_SR_ENABLE))
    {
        return I2C_FUNC_STATUS_INVALID_PARAMETER;
    }

    if (pI2C_Handle->TxRxState != I2C_APP_STATE_READY)
        return I2C_FUNC_STATUS_BUSY;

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
    // Validate handle, peripheral instance, buffer, length, 7-bit slave address, and repeated-start option
    if (pI2C_Handle == NULL || pTxBuffer == NULL || DataLength == 0U)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    if (I2C_IsValidInstance(pI2C_Handle->pI2Cx) == CLEAR ||
        pI2C_Handle->I2C_Config.I2C_AddressMode != I2C_ADDRESS_MODE_7BIT ||
        SlaveAddress > 0x7FU ||
        (Sr != I2C_SR_DISABLE && Sr != I2C_SR_ENABLE))
    {
        return I2C_FUNC_STATUS_INVALID_PARAMETER;
    }

    if (pI2C_Handle->TxRxState != I2C_APP_STATE_READY)
        return I2C_FUNC_STATUS_BUSY;
    
    pI2C_Handle->pTxBuffer = pTxBuffer;
    pI2C_Handle->TxLen = DataLength;
    pI2C_Handle->TxRxState = I2C_APP_STATE_EV_TX;
    pI2C_Handle->DevAddr = (uint8_t)SlaveAddress;
    pI2C_Handle->Sr = Sr;

    // Start phase
    I2C_GeneratStartCondition(pI2C_Handle->pI2Cx);

    // Enable Error, Event, and Buffer interrupt enable bits
    uint32_t tempreg_cr2 = pI2C_Handle->pI2Cx->CR2;
    SET_BIT(tempreg_cr2, I2C_CR2_ITERREN_Pos);
    SET_BIT(tempreg_cr2, I2C_CR2_ITEVTEN_Pos);
    SET_BIT(tempreg_cr2, I2C_CR2_ITBUFEN_Pos);
    pI2C_Handle->pI2Cx->CR2 = tempreg_cr2;

    return I2C_FUNC_STATUS_OK;
}


I2C_FunctionStatus_t I2C_MasterReceiveDataIT(I2C_Handle_t *pI2C_Handle, uint8_t *pRxBuffer, uint32_t DataLength, uint16_t SlaveAddress, I2C_SR_t Sr)
{
    // Validate handle, peripheral instance, buffer, length, 7-bit slave address, and repeated-start option
    if (pI2C_Handle == NULL || pRxBuffer == NULL || DataLength == 0U)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    if (I2C_IsValidInstance(pI2C_Handle->pI2Cx) == CLEAR ||
        pI2C_Handle->I2C_Config.I2C_AddressMode != I2C_ADDRESS_MODE_7BIT ||
        SlaveAddress > 0x7FU ||
        (Sr != I2C_SR_DISABLE && Sr != I2C_SR_ENABLE))
    {
        return I2C_FUNC_STATUS_INVALID_PARAMETER;
    }

    if (pI2C_Handle->TxRxState != I2C_APP_STATE_READY)
        return I2C_FUNC_STATUS_BUSY;

    pI2C_Handle->pRxBuffer = pRxBuffer;
    pI2C_Handle->RxLen = DataLength;
    pI2C_Handle->TxRxState = I2C_APP_STATE_EV_RX;
    pI2C_Handle->DevAddr = (uint8_t)SlaveAddress;
    pI2C_Handle->Sr = Sr;

    // Start phase
    I2C_GeneratStartCondition(pI2C_Handle->pI2Cx);

    // Enable Error, Event, and Buffer interrupt enable bits
    uint32_t tempreg_cr2 = pI2C_Handle->pI2Cx->CR2;
    SET_BIT(tempreg_cr2, I2C_CR2_ITERREN_Pos);
    SET_BIT(tempreg_cr2, I2C_CR2_ITEVTEN_Pos);
    SET_BIT(tempreg_cr2, I2C_CR2_ITBUFEN_Pos);
    pI2C_Handle->pI2Cx->CR2 = tempreg_cr2;

    return I2C_FUNC_STATUS_OK;
}


/**
 * @brief Snapshot SR1 and CR2 once and collect active enabled I2C event interrupts
 */
static uint32_t I2C_GetPendingEvents(const I2C_RegDef_t *pI2Cx)
{
    if (I2C_IsValidInstance(pI2Cx) == CLEAR)
        return I2C_IRQ_EVENT_NONE;

    uint32_t events = I2C_IRQ_EVENT_NONE;
    uint32_t sr1 = pI2Cx->SR1;
    uint32_t cr2 = pI2Cx->CR2;
    uint8_t active_ITEVTEN = (uint8_t)READ_BIT(cr2, I2C_CR2_ITEVTEN_Pos);
    uint8_t active_ITBUFEN = (uint8_t)READ_BIT(cr2, I2C_CR2_ITBUFEN_Pos);

    // Events gated only by ITEVTEN
    if (active_ITEVTEN)
    {
        if (READ_BIT(sr1, I2C_SR1_SB_Pos))
            events |= I2C_IRQ_EVENT_SB;
        if (READ_BIT(sr1, I2C_SR1_ADDR_Pos))
            events |= I2C_IRQ_EVENT_ADDR;
        if (READ_BIT(sr1, I2C_SR1_ADD10_Pos))
            events |= I2C_IRQ_EVENT_ADD10;
        if (READ_BIT(sr1, I2C_SR1_STOPF_Pos))
            events |= I2C_IRQ_EVENT_STOPF;
        if (READ_BIT(sr1, I2C_SR1_BTF_Pos))
            events |= I2C_IRQ_EVENT_BTF;
    }

    // Buffer events gated by both ITEVTEN and ITBUFEN
    if (active_ITEVTEN && active_ITBUFEN)
    {
        if (READ_BIT(sr1, I2C_SR1_RXNE_Pos))
            events |= I2C_IRQ_EVENT_RXNE;
        if (READ_BIT(sr1, I2C_SR1_TXE_Pos))
            events |= I2C_IRQ_EVENT_TXE;
    }

    return events;
}


/**
 * @brief Snapshot SR1 and CR2 once and collect active enabled I2C error interrupts
 */
static uint32_t I2C_GetPendingErrors(const I2C_RegDef_t *pI2Cx)
{
    if (I2C_IsValidInstance(pI2Cx) == CLEAR)
        return I2C_IRQ_ERROR_NONE;

    uint32_t errors = I2C_IRQ_ERROR_NONE;
    uint32_t sr1 = pI2Cx->SR1;
    uint8_t active_ITERREN = (uint8_t)READ_BIT(pI2Cx->CR2, I2C_CR2_ITERREN_Pos);

    if (active_ITERREN)
    {
        if (READ_BIT(sr1, I2C_SR1_BERR_Pos))
            errors |= I2C_IRQ_ERROR_BERR;
        if (READ_BIT(sr1, I2C_SR1_ARLO_Pos))
            errors |= I2C_IRQ_ERROR_ARLO;
        if (READ_BIT(sr1, I2C_SR1_AF_Pos))
            errors |= I2C_IRQ_ERROR_AF;
        if (READ_BIT(sr1, I2C_SR1_OVR_Pos))
            errors |= I2C_IRQ_ERROR_OVR;
        if (READ_BIT(sr1, I2C_SR1_PECERR_Pos))
            errors |= I2C_IRQ_ERROR_PECERR;
        if (READ_BIT(sr1, I2C_SR1_TIMEOUT_Pos))
            errors |= I2C_IRQ_ERROR_TIMEOUT;
        if (READ_BIT(sr1, I2C_SR1_SMBALERT_Pos))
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


static I2C_FunctionStatus_t I2C_EV_SB_Handler(I2C_Handle_t *pI2C_Handle)
{
    (void)pI2C_Handle->pI2Cx->SR1;

    if (pI2C_Handle->TxRxState == I2C_APP_STATE_EV_TX)
    {
        I2C_ExecuteAddressPhaseWriteIT(pI2C_Handle, pI2C_Handle->DevAddr);
        return I2C_FUNC_STATUS_HANDLE;
    }
    else if (pI2C_Handle->TxRxState == I2C_APP_STATE_EV_RX)
    {
        I2C_ExecuteAddressPhaseReadIT(pI2C_Handle, pI2C_Handle->DevAddr);
        return I2C_FUNC_STATUS_HANDLE;
    }

    return I2C_FUNC_STATUS_NOT_HANDLE;
}


static I2C_FunctionStatus_t I2C_EV_ADDR_Handler(I2C_Handle_t *pI2C_Handle)
{
    if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_MSL)) // Master Mode
    {
        if (pI2C_Handle->TxRxState == I2C_APP_STATE_EV_RX)
        {
            if (pI2C_Handle->RxLen == 1U)
            {
                I2C_ACKConfig(pI2C_Handle->pI2Cx, DISABLE);
            }
            else if (pI2C_Handle->RxLen == 2U)
            {
                I2C_ACKConfig(pI2C_Handle->pI2Cx, DISABLE);
                I2C_POSConfig(pI2C_Handle->pI2Cx, ENABLE);
            }
        }

        // Clear ADDR bit (read SR1 followed by SR2)
        I2C_ClearADDRFlag(pI2C_Handle->pI2Cx);
    }
    else // Slave Mode
    {
        // Clear ADDR bit (read SR1 followed by SR2)
        I2C_ClearADDRFlag(pI2C_Handle->pI2Cx);
    }

    return I2C_FUNC_STATUS_HANDLE;
}


static I2C_FunctionStatus_t I2C_EV_ADD10_Handler(I2C_Handle_t *pI2C_Handle)
{
    (void)(pI2C_Handle);
    // Coming soon
    return I2C_FUNC_STATUS_NOT_HANDLE;
}


static I2C_FunctionStatus_t I2C_EV_STOPF_Handler(I2C_Handle_t *pI2C_Handle)
{
    (void)pI2C_Handle->pI2Cx->SR1;
    pI2C_Handle->pI2Cx->CR1 |= 0U;

    I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATE_EV_STOP_DETECTION);
    return I2C_FUNC_STATUS_HANDLE;
}


static I2C_FunctionStatus_t I2C_EV_BTF_Handler(I2C_Handle_t *pI2C_Handle)
{
    if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_MSL)) // Master Mode
    {
        if (pI2C_Handle->TxRxState == I2C_APP_STATE_EV_TX)
        {
            if (pI2C_Handle->TxLen == 0U)
            {
                if (pI2C_Handle->Sr == I2C_SR_DISABLE)
                    I2C_GenerateStopCondition(pI2C_Handle->pI2Cx);
                
                I2C_CloseTx(pI2C_Handle);
                I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATE_EV_TX_COMPLETE);
                return I2C_FUNC_STATUS_HANDLE;
            }
            else
            {
                if (pI2C_Handle->pTxBuffer == NULL)
                {
                    I2C_CloseTx(pI2C_Handle);
                    return I2C_FUNC_STATUS_INVALID_PARAMETER;
                }

                pI2C_Handle->pI2Cx->DR = *(pI2C_Handle->pTxBuffer);
                pI2C_Handle->pTxBuffer++;
                pI2C_Handle->TxLen--;
                return I2C_FUNC_STATUS_HANDLE;
            }
        }
        else if (pI2C_Handle->TxRxState == I2C_APP_STATE_EV_RX)
        {
            if (pI2C_Handle->pRxBuffer == NULL)
            {
                I2C_CloseRx(pI2C_Handle);
                return I2C_FUNC_STATUS_INVALID_PARAMETER;
            }

            if (pI2C_Handle->RxLen > 3U)
            {
                *(pI2C_Handle->pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
                pI2C_Handle->pRxBuffer++;
                pI2C_Handle->RxLen--;
                return I2C_FUNC_STATUS_HANDLE;
            }
            else if (pI2C_Handle->RxLen == 3U)
            {
                I2C_ACKConfig(pI2C_Handle->pI2Cx, DISABLE);

                *(pI2C_Handle->pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
                pI2C_Handle->pRxBuffer++;
                pI2C_Handle->RxLen--;
                return I2C_FUNC_STATUS_HANDLE;
            }
            else if (pI2C_Handle->RxLen == 2U)
            {
                if (pI2C_Handle->Sr == I2C_SR_DISABLE)
                    I2C_GenerateStopCondition(pI2C_Handle->pI2Cx);

                for (uint8_t i = 1U; i <= 2U; i += 1U)
                {
                    *(pI2C_Handle->pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
                    pI2C_Handle->pRxBuffer++;
                    pI2C_Handle->RxLen--;
                }

                I2C_CloseRx(pI2C_Handle);
                I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATE_EV_RX_COMPLETE);
                return I2C_FUNC_STATUS_HANDLE;
            }
        }
    }
    else // Slave Mode
    {
        if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_TRA))
            I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATE_EV_TX_REQUEST);
        else
            I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATE_EV_RX_REQUEST);

        return I2C_FUNC_STATUS_HANDLE;
    }

    return I2C_FUNC_STATUS_NOT_HANDLE;
}


static I2C_FunctionStatus_t I2C_EV_RXNE_Handler(I2C_Handle_t *pI2C_Handle)
{
    if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_MSL)) // Master Mode
    {
        if (pI2C_Handle->TxRxState == I2C_APP_STATE_EV_RX)
        {
            if (pI2C_Handle->pRxBuffer == NULL)
            {
                I2C_CloseRx(pI2C_Handle);
                return I2C_FUNC_STATUS_INVALID_PARAMETER;
            }

            if (pI2C_Handle->RxLen > 3U)
            {
                *(pI2C_Handle->pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
                pI2C_Handle->pRxBuffer++;
                pI2C_Handle->RxLen--;
                return I2C_FUNC_STATUS_HANDLE;
            }
            else if (pI2C_Handle->RxLen == 1U)
            {
                if (pI2C_Handle->Sr == I2C_SR_DISABLE)
                    I2C_GenerateStopCondition(pI2C_Handle->pI2Cx);

                *(pI2C_Handle->pRxBuffer) = (uint8_t)(pI2C_Handle->pI2Cx->DR);
                pI2C_Handle->pRxBuffer++;
                pI2C_Handle->RxLen--;

                I2C_CloseRx(pI2C_Handle);
                I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATE_EV_RX_COMPLETE);
                return I2C_FUNC_STATUS_HANDLE;
            }
        }
    }
    else // Slave Mode
    {
        if (!I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_TRA))
        {
            I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATE_EV_RX_REQUEST);
            return I2C_FUNC_STATUS_HANDLE;
        }
    }

    return I2C_FUNC_STATUS_NOT_HANDLE;
}


static I2C_FunctionStatus_t I2C_EV_TXE_Handler(I2C_Handle_t *pI2C_Handle)
{
    if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_MSL)) // Master Mode
    {
        if (pI2C_Handle->TxRxState == I2C_APP_STATE_EV_TX)
        {
            if (pI2C_Handle->TxLen > 0U)
            {
                if (pI2C_Handle->pTxBuffer == NULL)
                {
                    I2C_CloseTx(pI2C_Handle);
                    return I2C_FUNC_STATUS_INVALID_PARAMETER;
                }

                pI2C_Handle->pI2Cx->DR = *(pI2C_Handle->pTxBuffer);
                pI2C_Handle->pTxBuffer++;
                pI2C_Handle->TxLen--;
            }
            else
            {
                CLEAR_BIT(pI2C_Handle->pI2Cx->CR2, I2C_CR2_ITBUFEN_Pos);
            }

            return I2C_FUNC_STATUS_HANDLE;
        }
    }
    else // Slave Mode
    {
        if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_TRA))
        {
            I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATE_EV_TX_REQUEST);
            return I2C_FUNC_STATUS_HANDLE;
        }
    }

    return I2C_FUNC_STATUS_NOT_HANDLE;
}


/**
 * @brief Top-level I2C event interrupt dispatcher (Master and Slave modes)
 */
I2C_FunctionStatus_t I2C_EV_IRQHandling(I2C_Handle_t *pI2C_Handle)
{
    if (pI2C_Handle == NULL || I2C_IsValidInstance(pI2C_Handle->pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    uint32_t events = I2C_GetPendingEvents(pI2C_Handle->pI2Cx);
    I2C_FunctionStatus_t status = I2C_FUNC_STATUS_NOT_HANDLE;
    I2C_FunctionStatus_t sub_status;

    if (events & I2C_IRQ_EVENT_SB)
    {
        sub_status = I2C_EV_SB_Handler(pI2C_Handle);
        if (sub_status == I2C_FUNC_STATUS_HANDLE)
            status = I2C_FUNC_STATUS_HANDLE;
    }
    if (events & I2C_IRQ_EVENT_ADDR)
    {
        sub_status = I2C_EV_ADDR_Handler(pI2C_Handle);
        if (sub_status == I2C_FUNC_STATUS_HANDLE)
            status = I2C_FUNC_STATUS_HANDLE;
    }
    if (events & I2C_IRQ_EVENT_ADD10)
    {
        sub_status = I2C_EV_ADD10_Handler(pI2C_Handle);
        if (sub_status == I2C_FUNC_STATUS_HANDLE)
            status = I2C_FUNC_STATUS_HANDLE;
    }
    if (events & I2C_IRQ_EVENT_BTF)
    {
        sub_status = I2C_EV_BTF_Handler(pI2C_Handle);
        if (sub_status == I2C_FUNC_STATUS_INVALID_PARAMETER)
            return I2C_FUNC_STATUS_INVALID_PARAMETER;
        if (sub_status == I2C_FUNC_STATUS_HANDLE)
            status = I2C_FUNC_STATUS_HANDLE;
    }
    if ((events & I2C_IRQ_EVENT_RXNE) && !(events & I2C_IRQ_EVENT_BTF))
    {
        sub_status = I2C_EV_RXNE_Handler(pI2C_Handle);
        if (sub_status == I2C_FUNC_STATUS_INVALID_PARAMETER)
            return I2C_FUNC_STATUS_INVALID_PARAMETER;
        if (sub_status == I2C_FUNC_STATUS_HANDLE)
            status = I2C_FUNC_STATUS_HANDLE;
    }
    if ((events & I2C_IRQ_EVENT_TXE) && !(events & I2C_IRQ_EVENT_BTF))
    {
        sub_status = I2C_EV_TXE_Handler(pI2C_Handle);
        if (sub_status == I2C_FUNC_STATUS_INVALID_PARAMETER)
            return I2C_FUNC_STATUS_INVALID_PARAMETER;
        if (sub_status == I2C_FUNC_STATUS_HANDLE)
            status = I2C_FUNC_STATUS_HANDLE;
    }
    if (events & I2C_IRQ_EVENT_STOPF)
    {
        sub_status = I2C_EV_STOPF_Handler(pI2C_Handle);
        if (sub_status == I2C_FUNC_STATUS_HANDLE)
            status = I2C_FUNC_STATUS_HANDLE;
    }

    return status;
}


static void I2C_ER_BERR_Handler(I2C_Handle_t *pI2C_Handle) {
    I2C_ClearSR1ErrorFlag(pI2C_Handle->pI2Cx, I2C_SR1_BERR_Pos);
    I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATE_ER_BERR);
}

static void I2C_ER_ARLO_Handler(I2C_Handle_t *pI2C_Handle) {
    I2C_ClearSR1ErrorFlag(pI2C_Handle->pI2Cx, I2C_SR1_ARLO_Pos);
    I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATE_ER_ARLO);
}

static void I2C_ER_AF_Handler(I2C_Handle_t *pI2C_Handle) {
    I2C_ClearSR1ErrorFlag(pI2C_Handle->pI2Cx, I2C_SR1_AF_Pos);

    if (I2C_GetFlagStatus(pI2C_Handle->pI2Cx, I2C_FLAG_MSL)) // Master Mode
        I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATE_ER_AF);
    else // Slave Mode
        I2C_AppEventCallBack(pI2C_Handle, I2C_APP_STATE_EV_AF_DETECTION);
}

static void I2C_ER_OVR_Handler(I2C_Handle_t *pI2C_Handle) {
    I2C_ClearSR1ErrorFlag(pI2C_Handle->pI2Cx, I2C_SR1_OVR_Pos);
    I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATE_ER_OVR);
}

static void I2C_ER_PECERR_Handler(I2C_Handle_t *pI2C_Handle) {
    I2C_ClearSR1ErrorFlag(pI2C_Handle->pI2Cx, I2C_SR1_PECERR_Pos);
    I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATE_ER_PECERR);
}

static void I2C_ER_TIMEOUT_Handler(I2C_Handle_t *pI2C_Handle) {
    I2C_ClearSR1ErrorFlag(pI2C_Handle->pI2Cx, I2C_SR1_TIMEOUT_Pos);
    I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATE_ER_TIMEOUT);
}

static void I2C_ER_SMBALERT_Handler(I2C_Handle_t *pI2C_Handle) {
    I2C_ClearSR1ErrorFlag(pI2C_Handle->pI2Cx, I2C_SR1_SMBALERT_Pos);
    I2C_AppErrorCallBack(pI2C_Handle, I2C_APP_STATE_ER_SMBALERT);
}


/**
 * @brief Top-level I2C error interrupt dispatcher
 */
I2C_FunctionStatus_t I2C_ER_IRQHandling(I2C_Handle_t *pI2C_Handle)
{
    if (pI2C_Handle == NULL || I2C_IsValidInstance(pI2C_Handle->pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    uint32_t errors = I2C_GetPendingErrors(pI2C_Handle->pI2Cx);
    if (errors == I2C_IRQ_ERROR_NONE)
        return I2C_FUNC_STATUS_NOT_HANDLE;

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

    return I2C_FUNC_STATUS_HANDLE;
}


/**
 * @brief Disable I2C interrupts and reset handle TX state to READY
 */
I2C_FunctionStatus_t I2C_CloseTx(I2C_Handle_t *pI2C_Handle)
{
    if (pI2C_Handle == NULL || I2C_IsValidInstance(pI2C_Handle->pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    uint32_t tempreg_cr2 = pI2C_Handle->pI2Cx->CR2;
    CLEAR_BIT(tempreg_cr2, I2C_CR2_ITBUFEN_Pos);
    CLEAR_BIT(tempreg_cr2, I2C_CR2_ITEVTEN_Pos);
    CLEAR_BIT(tempreg_cr2, I2C_CR2_ITERREN_Pos);
    pI2C_Handle->pI2Cx->CR2 = tempreg_cr2;
    
    pI2C_Handle->pTxBuffer = NULL;
    pI2C_Handle->TxLen = 0U;
    pI2C_Handle->TxRxState = I2C_APP_STATE_READY;

    return I2C_FUNC_STATUS_OK;
}


/**
 * @brief Disable I2C interrupts, restore POS/ACK settings, and reset handle RX state to READY
 */
I2C_FunctionStatus_t I2C_CloseRx(I2C_Handle_t *pI2C_Handle)
{
    if (pI2C_Handle == NULL || I2C_IsValidInstance(pI2C_Handle->pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    uint32_t tempreg_cr2 = pI2C_Handle->pI2Cx->CR2;
    CLEAR_BIT(tempreg_cr2, I2C_CR2_ITBUFEN_Pos);
    CLEAR_BIT(tempreg_cr2, I2C_CR2_ITEVTEN_Pos);
    CLEAR_BIT(tempreg_cr2, I2C_CR2_ITERREN_Pos);
    pI2C_Handle->pI2Cx->CR2 = tempreg_cr2;

    pI2C_Handle->pRxBuffer = NULL;
    pI2C_Handle->RxLen = 0U;
    pI2C_Handle->TxRxState = I2C_APP_STATE_READY;

    I2C_POSConfig(pI2C_Handle->pI2Cx, DISABLE);

    if (pI2C_Handle->I2C_Config.I2C_ACKControl == I2C_ACK_CONTROL_ENABLE)
        I2C_ACKConfig(pI2C_Handle->pI2Cx, ENABLE);

    return I2C_FUNC_STATUS_OK;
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


/**
 * @brief Transmit a single byte from Slave to Master via I2C_DR
 */
I2C_FunctionStatus_t I2C_SlaveSendData(I2C_Handle_t *pI2C_Handle, uint8_t *pTxBuffer)
{
    if (pI2C_Handle == NULL || pTxBuffer == NULL || I2C_IsValidInstance(pI2C_Handle->pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    pI2C_Handle->pI2Cx->DR = *pTxBuffer;
    return I2C_FUNC_STATUS_OK;
}


/**
 * @brief Read a single byte received in Slave mode from I2C_DR
 */
I2C_FunctionStatus_t I2C_SlaveReceiveData(I2C_Handle_t *pI2C_Handle, uint8_t *pRxBuffer)
{
    if (pI2C_Handle == NULL || pRxBuffer == NULL || I2C_IsValidInstance(pI2C_Handle->pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    *pRxBuffer = (uint8_t)(pI2C_Handle->pI2Cx->DR);
    return I2C_FUNC_STATUS_OK;
}


/**
 * @brief Enable or disable I2C event, buffer, and error interrupts for Slave mode
 */
I2C_FunctionStatus_t I2C_ActiveSlaveModeInterrupt(I2C_RegDef_t *pI2Cx, uint8_t EN_or_DI)
{
    if (I2C_IsValidInstance(pI2Cx) == CLEAR)
        return I2C_FUNC_STATUS_ERROR;

    if (EN_or_DI != ENABLE && EN_or_DI != DISABLE)
        return I2C_FUNC_STATUS_INVALID_PARAMETER;

    uint32_t tempreg_cr2 = pI2Cx->CR2;

    if (EN_or_DI == ENABLE)
    {
        SET_BIT(tempreg_cr2, I2C_CR2_ITERREN_Pos);
        SET_BIT(tempreg_cr2, I2C_CR2_ITEVTEN_Pos);
        SET_BIT(tempreg_cr2, I2C_CR2_ITBUFEN_Pos);
    }
    else
    {
        CLEAR_BIT(tempreg_cr2, I2C_CR2_ITERREN_Pos);
        CLEAR_BIT(tempreg_cr2, I2C_CR2_ITEVTEN_Pos);
        CLEAR_BIT(tempreg_cr2, I2C_CR2_ITBUFEN_Pos);
    }

    pI2Cx->CR2 = tempreg_cr2;
    return I2C_FUNC_STATUS_OK;
}