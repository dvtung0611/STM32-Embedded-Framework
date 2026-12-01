/**
 * File name: spi-driver.c
 *
 * Created on: 01/05/2026
 * Author: Van Tung Dinh
 */

#include "stm32f407xx.h"
#include "spi-driver.h"
#include "rcc-driver.h"


static uint8_t SPI_IsValidInstance(const SPI_RegDef_t *pSPIx);
static uint32_t SPI_GetPendingInterrupts(const SPI_RegDef_t *pSPIx);

static SPI_FunctionStatus_t SPI_TXE_InterruptHandle(SPI_Handle_t *pSPI_Handle);
static SPI_FunctionStatus_t SPI_RXNE_InterruptHandle(SPI_Handle_t *pSPI_Handle);
static SPI_FunctionStatus_t SPI_OVR_InterruptHandle(SPI_Handle_t *pSPI_Handle);

static void SPI_CloseTxRx(SPI_Handle_t *pSPI_Handle);

static void SPI_ClearOVRFlag(SPI_RegDef_t *pSPIx);


/* ================================================ STATIC HELPERS ================================================== */

/**
 * @brief Verify whether pSPIx points to a valid STM32F407 SPI instance (SPI1, SPI2, SPI3)
 */
static uint8_t SPI_IsValidInstance(const SPI_RegDef_t *pSPIx)
{
    if (pSPIx == SPI1 || pSPIx == SPI2 || pSPIx == SPI3)
        return SET;

    return CLEAR;
}


/* ====================================================== APIs ====================================================== */

/**
 * @brief Enable or disable peripheral clock for SPI1, SPI2, or SPI3
 */
SPI_FunctionStatus_t SPI_PeripheralClockControl(SPI_RegDef_t *pSPIx, uint8_t EN_or_DI)
{
    // Validate enable/disable state before touching RCC registers
    if (EN_or_DI != ENABLE && EN_or_DI != DISABLE)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    if (pSPIx == SPI1)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_SPI1, EN_or_DI);
    else if (pSPIx == SPI2)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_SPI2, EN_or_DI);
    else if (pSPIx == SPI3)
        RCC_PeripheralClockControl(RCC_PERIPHERAL_SPI3, EN_or_DI);
    else
        return SPI_FUNC_STATUS_ERROR;

    return SPI_FUNC_STATUS_OK;
}


SPI_FunctionStatus_t SPI_Init(SPI_Handle_t *pSPI_Handle)
{
    if (pSPI_Handle == NULL)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    SPI_RegDef_t *pSPIx = pSPI_Handle->pSPIx;
    if (SPI_IsValidInstance(pSPIx) == CLEAR)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    SPI_DeviceMode_t DeviceMode = pSPI_Handle->SPI_Config.SPI_DeviceMode;
    SPI_BusConfig_t BusConfig = pSPI_Handle->SPI_Config.SPI_BusConfig;
    SPI_SCLKSpeed_t SCLKSpeed = pSPI_Handle->SPI_Config.SPI_SCLKSpeed;
    SPI_DFF_t DFF = pSPI_Handle->SPI_Config.SPI_DFF;
    SPI_CPOL_t CPOL = pSPI_Handle->SPI_Config.SPI_CPOL;
    SPI_CPHA_t CPHA = pSPI_Handle->SPI_Config.SPI_CPHA;
    SPI_SSM_t SSM = pSPI_Handle->SPI_Config.SPI_SSM;

    uint32_t tempreg_cr1 = SPI_CR1_RESET_VALUE;

    // Configure the device mode
    if (DeviceMode == SPI_DEVICE_MODE_SLAVE)
        CLEAR_BIT(tempreg_cr1, SPI_CR1_MSTR_Pos);
    else if (DeviceMode == SPI_DEVICE_MODE_MASTER)
        SET_BIT(tempreg_cr1, SPI_CR1_MSTR_Pos);
    else
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    // Configure the communication mode
    if (BusConfig == SPI_BUSCONFIG_FULL_DUPLEX) // 2-line full duplex
    {
        CLEAR_BIT(tempreg_cr1, SPI_CR1_BIDIMODE_Pos);
        CLEAR_BIT(tempreg_cr1, SPI_CR1_RXONLY_Pos);
    }
    else if (BusConfig == SPI_BUSCONFIG_HALF_DUPLEX) // 1-line half duplex
    {
        SET_BIT(tempreg_cr1, SPI_CR1_BIDIMODE_Pos);
        CLEAR_BIT(tempreg_cr1, SPI_CR1_RXONLY_Pos);
        // TX mode: BIDIOE = 1
        // RX mode: BIDIOE = 0
        // Direction controlled at runtime
    }
    else if (BusConfig == SPI_BUSCONFIG_SIMPLEX_RX) // 2-line receive-only
    {
        CLEAR_BIT(tempreg_cr1, SPI_CR1_BIDIMODE_Pos);
        SET_BIT(tempreg_cr1, SPI_CR1_RXONLY_Pos);
    }
    else
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    // Configure SCLK speed
    tempreg_cr1 &= ~(7U << SPI_CR1_BR_Pos);
    if (SCLKSpeed == SPI_SCLK_SPEED_DIV_2)
        tempreg_cr1 |= (0U << SPI_CR1_BR_Pos);
    else if (SCLKSpeed == SPI_SCLK_SPEED_DIV_4)
        tempreg_cr1 |= (1U << SPI_CR1_BR_Pos);
    else if (SCLKSpeed == SPI_SCLK_SPEED_DIV_8)
        tempreg_cr1 |= (2U << SPI_CR1_BR_Pos);
    else if (SCLKSpeed == SPI_SCLK_SPEED_DIV_16)
        tempreg_cr1 |= (3U << SPI_CR1_BR_Pos);
    else if (SCLKSpeed == SPI_SCLK_SPEED_DIV_32)
        tempreg_cr1 |= (4U << SPI_CR1_BR_Pos);
    else if (SCLKSpeed == SPI_SCLK_SPEED_DIV_64)
        tempreg_cr1 |= (5U << SPI_CR1_BR_Pos);
    else if (SCLKSpeed == SPI_SCLK_SPEED_DIV_128)
        tempreg_cr1 |= (6U << SPI_CR1_BR_Pos);
    else if (SCLKSpeed == SPI_SCLK_SPEED_DIV_256)
        tempreg_cr1 |= (7U << SPI_CR1_BR_Pos);
    else
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    // Configure data frame format
    if (DFF == SPI_DFF_8BITS)
        CLEAR_BIT(tempreg_cr1, SPI_CR1_DFF_Pos);
    else if (DFF == SPI_DFF_16BITS)
        SET_BIT(tempreg_cr1, SPI_CR1_DFF_Pos);
    else
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    // Configure CPOL
    if (CPOL == SPI_CPOL_LOW)
        CLEAR_BIT(tempreg_cr1, SPI_CR1_CPOL_Pos);
    else if (CPOL == SPI_CPOL_HIGH)
        SET_BIT(tempreg_cr1, SPI_CR1_CPOL_Pos);
    else
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    // Configure CPHA
    if (CPHA == SPI_CPHA_FIRST_CLK)
        CLEAR_BIT(tempreg_cr1, SPI_CR1_CPHA_Pos);
    else if (CPHA == SPI_CPHA_SECOND_CLK)
        SET_BIT(tempreg_cr1, SPI_CR1_CPHA_Pos);
    else
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    // Configure SSM
    if (SSM == SPI_SSM_DISABLE)
        CLEAR_BIT(tempreg_cr1, SPI_CR1_SSM_Pos);
    else if (SSM == SPI_SSM_ENABLE)
        SET_BIT(tempreg_cr1, SPI_CR1_SSM_Pos);
    else
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    // Enable clock for the SPI peripheral and apply configuration
    SPI_PeripheralClockControl(pSPIx, ENABLE);
    pSPIx->CR1 = tempreg_cr1;

    // Initialize runtime state and transfer buffers for interrupt mode
    pSPI_Handle->CurrentTransfer.pTxBuffer = NULL;
    pSPI_Handle->CurrentTransfer.pRxBuffer = NULL;
    pSPI_Handle->CurrentTransfer.TxLength = 0U;
    pSPI_Handle->CurrentTransfer.RxLength = 0U;
    pSPI_Handle->CurrentTransfer.TxDone = CLEAR;
    pSPI_Handle->CurrentTransfer.RxDone = CLEAR;
    pSPI_Handle->Mode = SPI_TRANSFER_MODE_NONE;
    pSPI_Handle->State = SPI_PERI_STATE_READY;
    pSPI_Handle->Error = SPI_PERI_ERROR_NONE;

    return SPI_FUNC_STATUS_OK;
}


/**
 * @brief Reset all registers of SPI1, SPI2, or SPI3 via RCC reset register
 */
SPI_FunctionStatus_t SPI_DeInit(SPI_RegDef_t *pSPIx)
{
    if (pSPIx == SPI1)
        RCC_ResetPeripheral(RCC_PERIPHERAL_SPI1);
    else if (pSPIx == SPI2)
        RCC_ResetPeripheral(RCC_PERIPHERAL_SPI2);
    else if (pSPIx == SPI3)
        RCC_ResetPeripheral(RCC_PERIPHERAL_SPI3);
    else
        return SPI_FUNC_STATUS_ERROR;

    return SPI_FUNC_STATUS_OK;
}


uint8_t SPI_GetFlagStatus(SPI_RegDef_t *pSPIx, uint8_t FlagName)
{
    // Guard against NULL/invalid peripheral pointer and out-of-range SR flag bit (valid bits: 0..8)
    if (SPI_IsValidInstance(pSPIx) == CLEAR || FlagName > SPI_FLAG_FRE)
        return CLEAR;

    return (uint8_t)READ_BIT(pSPIx->SR, FlagName);
}


/**
 * @brief Enable or disable the SPI peripheral (CR1.SPE bit)
 */
SPI_FunctionStatus_t SPI_PeripheralControl(SPI_RegDef_t *pSPIx, uint8_t EN_or_DI)
{
    if (SPI_IsValidInstance(pSPIx) == CLEAR)
        return SPI_FUNC_STATUS_ERROR;

    if (EN_or_DI == ENABLE)
    {
        SET_BIT(pSPIx->CR1, SPI_CR1_SPE_Pos);
        return SPI_FUNC_STATUS_OK;
    }
    else if (EN_or_DI == DISABLE)
    {
        CLEAR_BIT(pSPIx->CR1, SPI_CR1_SPE_Pos);
        return SPI_FUNC_STATUS_OK;
    }

    return SPI_FUNC_STATUS_INVALID_PARAMETER;
}


/**
 * @brief Set or clear the Internal Slave Select (CR1.SSI) bit
 */
SPI_FunctionStatus_t SPI_SSIConfig(SPI_RegDef_t *pSPIx, uint8_t SE_or_CL)
{
    if (SPI_IsValidInstance(pSPIx) == CLEAR)
        return SPI_FUNC_STATUS_ERROR;

    if (SE_or_CL == SET)
    {
        SET_BIT(pSPIx->CR1, SPI_CR1_SSI_Pos);
        return SPI_FUNC_STATUS_OK;
    }
    else if (SE_or_CL == CLEAR)
    {
        CLEAR_BIT(pSPIx->CR1, SPI_CR1_SSI_Pos);
        return SPI_FUNC_STATUS_OK;
    }

    return SPI_FUNC_STATUS_INVALID_PARAMETER;
}


/**
 * @brief Set or clear the SS Output Enable (CR2.SSOE) bit
 */
SPI_FunctionStatus_t SPI_SSOEConfig(SPI_RegDef_t *pSPIx, uint8_t SE_or_CL)
{
    if (SPI_IsValidInstance(pSPIx) == CLEAR)
        return SPI_FUNC_STATUS_ERROR;

    if (SE_or_CL == SET)
    {
        SET_BIT(pSPIx->CR2, SPI_CR2_SSOE_Pos);
        return SPI_FUNC_STATUS_OK;
    }
    else if (SE_or_CL == CLEAR)
    {
        CLEAR_BIT(pSPIx->CR2, SPI_CR2_SSOE_Pos);
        return SPI_FUNC_STATUS_OK;
    }

    return SPI_FUNC_STATUS_INVALID_PARAMETER;
}


/**
 * @brief Snapshot SR and CR2 once and build a bitmask of active enabled SPI interrupts
 */
static uint32_t SPI_GetPendingInterrupts(const SPI_RegDef_t *pSPIx)
{
    if (SPI_IsValidInstance(pSPIx) == CLEAR)
        return SPI_IRQ_EVENT_NONE;

    uint32_t events = SPI_IRQ_EVENT_NONE;
    uint32_t sr  = pSPIx->SR;
    uint32_t cr2 = pSPIx->CR2;

    if (READ_BIT(sr, SPI_SR_TXE_Pos) && READ_BIT(cr2, SPI_CR2_TXEIE_Pos))
        events |= SPI_IRQ_EVENT_TXE;
    
    if (READ_BIT(sr, SPI_SR_RXNE_Pos) && READ_BIT(cr2, SPI_CR2_RXNEIE_Pos))
        events |= SPI_IRQ_EVENT_RXNE;
    
    if (READ_BIT(sr, SPI_SR_OVR_Pos) && READ_BIT(cr2, SPI_CR2_ERRIE_Pos))
        events |= SPI_IRQ_EVENT_ERROR_OVR;
    
    return events;
}


/**
 * @brief Top-level SPI interrupt dispatcher for OVR, RXNE, and TXE events
 */
SPI_FunctionStatus_t SPI_IRQHandling(SPI_Handle_t *pSPI_Handle)
{
    if (pSPI_Handle == NULL || SPI_IsValidInstance(pSPI_Handle->pSPIx) == CLEAR)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    uint32_t events = SPI_GetPendingInterrupts(pSPI_Handle->pSPIx);
    SPI_FunctionStatus_t status = SPI_FUNC_STATUS_NOT_HANDLE;

    if (events & SPI_IRQ_EVENT_ERROR_OVR)
    {
        SPI_FunctionStatus_t ovr_status = SPI_OVR_InterruptHandle(pSPI_Handle);
        if (ovr_status == SPI_FUNC_STATUS_INVALID_PARAMETER)
            return SPI_FUNC_STATUS_INVALID_PARAMETER;
        if (ovr_status == SPI_FUNC_STATUS_HANDLE)
            status = SPI_FUNC_STATUS_HANDLE;
    }
    
    if (events & SPI_IRQ_EVENT_RXNE)
    {
        SPI_FunctionStatus_t rxne_status = SPI_RXNE_InterruptHandle(pSPI_Handle);
        if (rxne_status == SPI_FUNC_STATUS_INVALID_PARAMETER)
            return SPI_FUNC_STATUS_INVALID_PARAMETER;
        if (rxne_status == SPI_FUNC_STATUS_HANDLE)
            status = SPI_FUNC_STATUS_HANDLE;
    }
    
    if (events & SPI_IRQ_EVENT_TXE)
    {
        SPI_FunctionStatus_t txe_status = SPI_TXE_InterruptHandle(pSPI_Handle);
        if (txe_status == SPI_FUNC_STATUS_INVALID_PARAMETER)
            return SPI_FUNC_STATUS_INVALID_PARAMETER;
        if (txe_status == SPI_FUNC_STATUS_HANDLE)
            status = SPI_FUNC_STATUS_HANDLE;
    }

    return status;
}


/**
 * @brief Internal handler for SPI TXE (Transmit Buffer Empty) interrupt
 */
static SPI_FunctionStatus_t SPI_TXE_InterruptHandle(SPI_Handle_t *pSPI_Handle)
{
    if (pSPI_Handle == NULL || SPI_IsValidInstance(pSPI_Handle->pSPIx) == CLEAR)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    // Transmit dummy data when generating clock in Receive-Only mode
    if (pSPI_Handle->Mode == SPI_TRANSFER_MODE_RECEIVE_ONLY)
    {
        if (pSPI_Handle->CurrentTransfer.RxLength > 0U)
        {
            if (READ_BIT(pSPI_Handle->pSPIx->CR1, SPI_CR1_DFF_Pos) == SET)
                pSPI_Handle->pSPIx->DR = 0xFFFFU;
            else
                pSPI_Handle->pSPIx->DR = 0xFFU;

            return SPI_FUNC_STATUS_HANDLE;
        }
        return SPI_FUNC_STATUS_NOT_HANDLE;
    }

    // Transmit application data
    if (pSPI_Handle->CurrentTransfer.TxLength > 0U)
    {
        uint8_t is_16bit = (uint8_t)READ_BIT(pSPI_Handle->pSPIx->CR1, SPI_CR1_DFF_Pos);

        // Defensively guard against corrupted TX buffer or odd remaining length in 16-bit DFF mode
        if (pSPI_Handle->CurrentTransfer.pTxBuffer == NULL ||
            (is_16bit == SET && pSPI_Handle->CurrentTransfer.TxLength < 2U))
        {
            SPI_CloseTxRx(pSPI_Handle);
            pSPI_Handle->State = SPI_PERI_STATE_ERROR;
            return SPI_FUNC_STATUS_INVALID_PARAMETER;
        }

        if (is_16bit == SET)
        {
            // 16-bit data frame (byte-by-byte assembly avoids unaligned pointer faults)
            uint16_t tx_frame = (uint16_t)pSPI_Handle->CurrentTransfer.pTxBuffer[0] |
                                ((uint16_t)pSPI_Handle->CurrentTransfer.pTxBuffer[1] << 8U);
            pSPI_Handle->pSPIx->DR = tx_frame;
            pSPI_Handle->CurrentTransfer.TxLength -= 2U;
            pSPI_Handle->CurrentTransfer.pTxBuffer += 2U;
        }
        else
        {
            // 8-bit data frame
            pSPI_Handle->pSPIx->DR = pSPI_Handle->CurrentTransfer.pTxBuffer[0];
            pSPI_Handle->CurrentTransfer.TxLength -= 1U;
            pSPI_Handle->CurrentTransfer.pTxBuffer += 1U;
        }

        if (pSPI_Handle->CurrentTransfer.TxLength == 0U)
        {
            CLEAR_BIT(pSPI_Handle->pSPIx->CR2, SPI_CR2_TXEIE_Pos);
            pSPI_Handle->CurrentTransfer.TxDone = SET;

            if (pSPI_Handle->Mode == SPI_TRANSFER_MODE_TRANSMIT_ONLY)
                pSPI_Handle->State = SPI_PERI_STATE_WAIT_CLOSE;
        }

        return SPI_FUNC_STATUS_HANDLE;
    }

    return SPI_FUNC_STATUS_NOT_HANDLE;
}


/**
 * @brief Internal handler for SPI RXNE (Receive Buffer Not Empty) interrupt
 */
static SPI_FunctionStatus_t SPI_RXNE_InterruptHandle(SPI_Handle_t *pSPI_Handle)
{
    if (pSPI_Handle == NULL || SPI_IsValidInstance(pSPI_Handle->pSPIx) == CLEAR)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    // Discard dummy received data in Transmit-Only mode to prevent OVR
    if (pSPI_Handle->Mode == SPI_TRANSFER_MODE_TRANSMIT_ONLY)
    {
        (void)(pSPI_Handle->pSPIx->DR);
        return SPI_FUNC_STATUS_HANDLE;
    }

    // Receive application data
    if (pSPI_Handle->CurrentTransfer.RxLength > 0U)
    {
        uint8_t is_16bit = (uint8_t)READ_BIT(pSPI_Handle->pSPIx->CR1, SPI_CR1_DFF_Pos);

        // Defensively guard against corrupted RX buffer or odd remaining length in 16-bit DFF mode
        if (pSPI_Handle->CurrentTransfer.pRxBuffer == NULL ||
            (is_16bit == SET && pSPI_Handle->CurrentTransfer.RxLength < 2U))
        {
            SPI_CloseTxRx(pSPI_Handle);
            pSPI_Handle->State = SPI_PERI_STATE_ERROR;
            return SPI_FUNC_STATUS_INVALID_PARAMETER;
        }

        if (is_16bit == SET)
        {
            // 16-bit data frame (byte-by-byte store avoids unaligned pointer faults)
            uint16_t rx_frame = (uint16_t)(pSPI_Handle->pSPIx->DR & 0xFFFFU);
            pSPI_Handle->CurrentTransfer.pRxBuffer[0] = (uint8_t)(rx_frame & 0xFFU);
            pSPI_Handle->CurrentTransfer.pRxBuffer[1] = (uint8_t)((rx_frame >> 8U) & 0xFFU);
            pSPI_Handle->CurrentTransfer.RxLength -= 2U;
            pSPI_Handle->CurrentTransfer.pRxBuffer += 2U;
        }
        else
        {
            // 8-bit data frame
            pSPI_Handle->CurrentTransfer.pRxBuffer[0] = (uint8_t)(pSPI_Handle->pSPIx->DR & 0xFFU);
            pSPI_Handle->CurrentTransfer.RxLength -= 1U;
            pSPI_Handle->CurrentTransfer.pRxBuffer += 1U;
        }

        if (pSPI_Handle->CurrentTransfer.RxLength == 0U)
        {
            uint32_t tempreg_cr2 = pSPI_Handle->pSPIx->CR2;
            CLEAR_BIT(tempreg_cr2, SPI_CR2_RXNEIE_Pos);
            CLEAR_BIT(tempreg_cr2, SPI_CR2_TXEIE_Pos);
            pSPI_Handle->pSPIx->CR2 = tempreg_cr2;

            pSPI_Handle->CurrentTransfer.RxDone = SET;
            pSPI_Handle->State = SPI_PERI_STATE_WAIT_CLOSE;
        }

        return SPI_FUNC_STATUS_HANDLE;
    }

    return SPI_FUNC_STATUS_NOT_HANDLE;
}


SPI_FunctionStatus_t SPI_FinalProcess(SPI_Handle_t *pSPI_Handle)
{
    // Validate handle and peripheral instance before reading status registers
    if (pSPI_Handle == NULL || SPI_IsValidInstance(pSPI_Handle->pSPIx) == CLEAR)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    if (pSPI_Handle->State == SPI_PERI_STATE_WAIT_CLOSE)
    {
        if (SPI_GetFlagStatus(pSPI_Handle->pSPIx, SPI_FLAG_BSY) == CLEAR)
        {
            if (pSPI_Handle->CurrentTransfer.TxDone == SET && pSPI_Handle->CurrentTransfer.RxDone == SET)
            {
                SPI_CloseTxRx(pSPI_Handle);
                SPI_ApplicationEventCallBack(pSPI_Handle, SPI_APP_EVENT_TX_RX_COMPLETE);
                return SPI_FUNC_STATUS_OK;
            }
            else if (pSPI_Handle->CurrentTransfer.TxDone == SET)
            {
                SPI_CloseTxRx(pSPI_Handle);
                SPI_ApplicationEventCallBack(pSPI_Handle, SPI_APP_EVENT_TX_COMPLETE);
                return SPI_FUNC_STATUS_OK;
            }
            else if (pSPI_Handle->CurrentTransfer.RxDone == SET)
            {
                SPI_CloseTxRx(pSPI_Handle);
                SPI_ApplicationEventCallBack(pSPI_Handle, SPI_APP_EVENT_RX_COMPLETE);
                return SPI_FUNC_STATUS_OK;
            }
            
            return SPI_FUNC_STATUS_ERROR;
        }
    }

    return SPI_FUNC_STATUS_BUSY;
}


static void SPI_CloseTxRx(SPI_Handle_t *pSPI_Handle)
{
    uint32_t tempreg_cr2 = pSPI_Handle->pSPIx->CR2;
    CLEAR_BIT(tempreg_cr2, SPI_CR2_RXNEIE_Pos);
    CLEAR_BIT(tempreg_cr2, SPI_CR2_TXEIE_Pos);
    CLEAR_BIT(tempreg_cr2, SPI_CR2_ERRIE_Pos);
    pSPI_Handle->pSPIx->CR2 = tempreg_cr2;

    pSPI_Handle->CurrentTransfer.pTxBuffer = NULL;
    pSPI_Handle->CurrentTransfer.TxLength = 0U;
    pSPI_Handle->CurrentTransfer.pRxBuffer = NULL;
    pSPI_Handle->CurrentTransfer.RxLength = 0U;
    pSPI_Handle->CurrentTransfer.TxDone = CLEAR;
    pSPI_Handle->CurrentTransfer.RxDone = CLEAR;
    pSPI_Handle->Mode = SPI_TRANSFER_MODE_NONE;
    pSPI_Handle->State = SPI_PERI_STATE_READY;
}


/**
 * @brief Internal handler for SPI Overrun (OVR) error interrupt
 */
static SPI_FunctionStatus_t SPI_OVR_InterruptHandle(SPI_Handle_t *pSPI_Handle)
{
    if (pSPI_Handle == NULL || SPI_IsValidInstance(pSPI_Handle->pSPIx) == CLEAR)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    SPI_ClearOVRFlag(pSPI_Handle->pSPIx);

    uint32_t tempreg_cr2 = pSPI_Handle->pSPIx->CR2;
    CLEAR_BIT(tempreg_cr2, SPI_CR2_RXNEIE_Pos);
    CLEAR_BIT(tempreg_cr2, SPI_CR2_TXEIE_Pos);
    CLEAR_BIT(tempreg_cr2, SPI_CR2_ERRIE_Pos);
    pSPI_Handle->pSPIx->CR2 = tempreg_cr2;

    pSPI_Handle->State = SPI_PERI_STATE_ERROR;
    pSPI_Handle->Error = SPI_PERI_ERROR_OVR;

    SPI_ApplicationEventCallBack(pSPI_Handle, SPI_APP_EVENT_ERROR_OVR);

    return SPI_FUNC_STATUS_HANDLE;
}


static void SPI_ClearOVRFlag(SPI_RegDef_t *pSPIx)
{
    (void)pSPIx->DR;
    (void)pSPIx->SR;
}


__weak void SPI_ApplicationEventCallBack(SPI_Handle_t *pSPI_Handle, SPI_AppEvent_t SPI_AppEventFlag)
{
    (void)(pSPI_Handle);
    (void)(SPI_AppEventFlag);
}


SPI_FunctionStatus_t SPI_TransmitIT(SPI_Handle_t *pSPI_Handle, uint8_t *pTxBuffer, uint32_t TxLength)
{
    if (pSPI_Handle == NULL || pTxBuffer == NULL || TxLength == 0U)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    if (SPI_IsValidInstance(pSPI_Handle->pSPIx) == CLEAR ||
        pSPI_Handle->SPI_Config.SPI_BusConfig == SPI_BUSCONFIG_SIMPLEX_RX)
    {
        return SPI_FUNC_STATUS_INVALID_PARAMETER;
    }
    
    if (pSPI_Handle->SPI_Config.SPI_DFF == SPI_DFF_16BITS && (TxLength % 2U != 0U))
        return SPI_FUNC_STATUS_INVALID_PARAMETER;
    
    if (pSPI_Handle->State != SPI_PERI_STATE_READY)
        return SPI_FUNC_STATUS_BUSY;

    pSPI_Handle->CurrentTransfer.pTxBuffer = pTxBuffer;
    pSPI_Handle->CurrentTransfer.TxLength = TxLength;
    pSPI_Handle->CurrentTransfer.pRxBuffer = NULL;
    pSPI_Handle->CurrentTransfer.RxLength = 0U;
    pSPI_Handle->CurrentTransfer.TxDone = CLEAR;
    pSPI_Handle->CurrentTransfer.RxDone = CLEAR;

    pSPI_Handle->Mode = SPI_TRANSFER_MODE_TRANSMIT_ONLY;
    pSPI_Handle->State = SPI_PERI_STATE_BUSY_TX;

    // Enable ERROR, RXNE, and TXE interrupts in a single CR2 write
    uint32_t tempreg_cr2 = pSPI_Handle->pSPIx->CR2;
    SET_BIT(tempreg_cr2, SPI_CR2_ERRIE_Pos);
    SET_BIT(tempreg_cr2, SPI_CR2_RXNEIE_Pos);
    SET_BIT(tempreg_cr2, SPI_CR2_TXEIE_Pos);
    pSPI_Handle->pSPIx->CR2 = tempreg_cr2;

    return SPI_FUNC_STATUS_OK;
}


SPI_FunctionStatus_t SPI_ReceiveIT(SPI_Handle_t *pSPI_Handle, uint8_t *pRxBuffer, uint32_t RxLength)
{
    if (pSPI_Handle == NULL || pRxBuffer == NULL || RxLength == 0U)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    if (SPI_IsValidInstance(pSPI_Handle->pSPIx) == CLEAR)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;
    
    if (pSPI_Handle->SPI_Config.SPI_DFF == SPI_DFF_16BITS && (RxLength % 2U != 0U))
        return SPI_FUNC_STATUS_INVALID_PARAMETER;
    
    if (pSPI_Handle->State != SPI_PERI_STATE_READY)
        return SPI_FUNC_STATUS_BUSY;

    pSPI_Handle->CurrentTransfer.pTxBuffer = NULL;
    pSPI_Handle->CurrentTransfer.TxLength = 0U;
    pSPI_Handle->CurrentTransfer.pRxBuffer = pRxBuffer;
    pSPI_Handle->CurrentTransfer.RxLength = RxLength;
    pSPI_Handle->CurrentTransfer.TxDone = CLEAR;
    pSPI_Handle->CurrentTransfer.RxDone = CLEAR;

    pSPI_Handle->Mode = SPI_TRANSFER_MODE_RECEIVE_ONLY;
    pSPI_Handle->State = SPI_PERI_STATE_BUSY_RX;

    // Enable ERROR, RXNE, and TXE interrupts in a single CR2 write
    uint32_t tempreg_cr2 = pSPI_Handle->pSPIx->CR2;
    SET_BIT(tempreg_cr2, SPI_CR2_ERRIE_Pos);
    SET_BIT(tempreg_cr2, SPI_CR2_RXNEIE_Pos);
    SET_BIT(tempreg_cr2, SPI_CR2_TXEIE_Pos);
    pSPI_Handle->pSPIx->CR2 = tempreg_cr2;

    return SPI_FUNC_STATUS_OK;
}


SPI_FunctionStatus_t SPI_TransmitReceiveIT(SPI_Handle_t *pSPI_Handle, uint8_t *pTxBuffer, uint32_t TxLength, uint8_t *pRxBuffer, uint32_t RxLength)
{
    if (pSPI_Handle == NULL || pTxBuffer == NULL || TxLength == 0U ||
        pRxBuffer == NULL || RxLength == 0U || TxLength != RxLength)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    if (SPI_IsValidInstance(pSPI_Handle->pSPIx) == CLEAR ||
        pSPI_Handle->SPI_Config.SPI_BusConfig != SPI_BUSCONFIG_FULL_DUPLEX)
    {
        return SPI_FUNC_STATUS_INVALID_PARAMETER;
    }
    
    if (pSPI_Handle->SPI_Config.SPI_DFF == SPI_DFF_16BITS && ((TxLength % 2U != 0U) || (RxLength % 2U != 0U)))
        return SPI_FUNC_STATUS_INVALID_PARAMETER;
    
    if (pSPI_Handle->State != SPI_PERI_STATE_READY)
        return SPI_FUNC_STATUS_BUSY;

    pSPI_Handle->CurrentTransfer.pTxBuffer = pTxBuffer;
    pSPI_Handle->CurrentTransfer.TxLength = TxLength;
    pSPI_Handle->CurrentTransfer.pRxBuffer = pRxBuffer;
    pSPI_Handle->CurrentTransfer.RxLength = RxLength;
    pSPI_Handle->CurrentTransfer.TxDone = CLEAR;
    pSPI_Handle->CurrentTransfer.RxDone = CLEAR;

    pSPI_Handle->Mode = SPI_TRANSFER_MODE_TRANSMIT_RECEIVE;
    pSPI_Handle->State = SPI_PERI_STATE_BUSY_TX_RX;

    // Enable ERROR, RXNE, and TXE interrupts in a single CR2 write
    uint32_t tempreg_cr2 = pSPI_Handle->pSPIx->CR2;
    SET_BIT(tempreg_cr2, SPI_CR2_ERRIE_Pos);
    SET_BIT(tempreg_cr2, SPI_CR2_RXNEIE_Pos);
    SET_BIT(tempreg_cr2, SPI_CR2_TXEIE_Pos);
    pSPI_Handle->pSPIx->CR2 = tempreg_cr2;

    return SPI_FUNC_STATUS_OK;
}


SPI_FunctionStatus_t SPI_Transmit(SPI_RegDef_t *pSPIx, uint8_t *pTxBuffer, uint32_t TxLength)
{
    // Validate peripheral instance, transmit buffer pointer, non-zero byte length, and non-RX-only bus mode
    if (SPI_IsValidInstance(pSPIx) == CLEAR || pTxBuffer == NULL || TxLength == 0U)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    if (READ_BIT(pSPIx->CR1, SPI_CR1_BIDIMODE_Pos) == CLEAR &&
        READ_BIT(pSPIx->CR1, SPI_CR1_RXONLY_Pos) == SET)
    {
        return SPI_FUNC_STATUS_INVALID_PARAMETER;
    }

    if ((READ_BIT(pSPIx->CR1, SPI_CR1_DFF_Pos) == SET) && (TxLength % 2U != 0U))
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    while (TxLength > 0U)
    {
        // Wait until TX buffer is empty (TXE = SET)
        while (SPI_GetFlagStatus(pSPIx, SPI_FLAG_TXE) == CLEAR);
        
        // Send data
        if (READ_BIT(pSPIx->CR1, SPI_CR1_DFF_Pos) == SET)
        {
            // 16-bit data frame (assemble byte-by-byte to avoid unaligned uint16_t pointer faults)
            uint16_t tx_frame = (uint16_t)pTxBuffer[0] | ((uint16_t)pTxBuffer[1] << 8U);
            pSPIx->DR = tx_frame;
            TxLength -= 2U;
            pTxBuffer += 2U;
        }
        else
        {
            // 8-bit data frame
            pSPIx->DR = pTxBuffer[0];
            TxLength -= 1U;
            pTxBuffer += 1U;
        }
        
        // Wait until RX buffer is full (not empty) (RXNE = SET)
        while (SPI_GetFlagStatus(pSPIx, SPI_FLAG_RXNE) == CLEAR);
        
        // Read and discard dummy received frame to prevent OVR flag
        (void)pSPIx->DR;
    }

    // Wait until SPI peripheral finishes shifting out the last frame
    while (SPI_GetFlagStatus(pSPIx, SPI_FLAG_BSY) == SET);

    return SPI_FUNC_STATUS_OK;
}


SPI_FunctionStatus_t SPI_Receive(SPI_RegDef_t *pSPIx, uint8_t *pRxBuffer, uint32_t RxLength)
{
    // Validate peripheral instance, receive buffer pointer, and non-zero byte length
    if (SPI_IsValidInstance(pSPIx) == CLEAR || pRxBuffer == NULL || RxLength == 0U)
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    if ((READ_BIT(pSPIx->CR1, SPI_CR1_DFF_Pos) == SET) && (RxLength % 2U != 0U))
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    while (RxLength > 0U)
    {
        // Wait until TX buffer is empty (TXE = SET)
        while (SPI_GetFlagStatus(pSPIx, SPI_FLAG_TXE) == CLEAR);
        
        // Send dummy frame to generate SCLK pulses
        if (READ_BIT(pSPIx->CR1, SPI_CR1_DFF_Pos) == SET)
            pSPIx->DR = 0xFFFFU;
        else
            pSPIx->DR = 0xFFU;

        // Wait until RX buffer is full (not empty) (RXNE = SET)
        while (SPI_GetFlagStatus(pSPIx, SPI_FLAG_RXNE) == CLEAR);

        // Read data
        if (READ_BIT(pSPIx->CR1, SPI_CR1_DFF_Pos) == SET)
        {
            // 16-bit data frame (store byte-by-byte to avoid unaligned uint16_t pointer faults)
            uint16_t rx_frame = (uint16_t)(pSPIx->DR & 0xFFFFU);
            pRxBuffer[0] = (uint8_t)(rx_frame & 0xFFU);
            pRxBuffer[1] = (uint8_t)((rx_frame >> 8U) & 0xFFU);
            RxLength -= 2U;
            pRxBuffer += 2U;
        }
        else
        {
            // 8-bit data frame
            pRxBuffer[0] = (uint8_t)(pSPIx->DR & 0xFFU);
            RxLength -= 1U;
            pRxBuffer += 1U;
        }
    }

    // Wait until SPI peripheral finishes shifting
    while (SPI_GetFlagStatus(pSPIx, SPI_FLAG_BSY) == SET);

    return SPI_FUNC_STATUS_OK;
}


SPI_FunctionStatus_t SPI_TransmitReceive(SPI_RegDef_t *pSPIx, uint8_t *pTxBuffer, uint32_t TxLength, uint8_t *pRxBuffer, uint32_t RxLength)
{
    // Validate peripheral instance, buffer pointers, non-zero lengths, equal TX/RX byte counts, and 2-line full-duplex mode
    if (SPI_IsValidInstance(pSPIx) == CLEAR || pTxBuffer == NULL || pRxBuffer == NULL ||
        TxLength == 0U || RxLength == 0U || TxLength != RxLength)
    {
        return SPI_FUNC_STATUS_INVALID_PARAMETER;
    }

    if (READ_BIT(pSPIx->CR1, SPI_CR1_BIDIMODE_Pos) == SET ||
        READ_BIT(pSPIx->CR1, SPI_CR1_RXONLY_Pos) == SET)
    {
        return SPI_FUNC_STATUS_INVALID_PARAMETER;
    }

    if ((READ_BIT(pSPIx->CR1, SPI_CR1_DFF_Pos) == SET) && ((TxLength % 2U != 0U) || (RxLength % 2U != 0U)))
        return SPI_FUNC_STATUS_INVALID_PARAMETER;

    while (RxLength > 0U)
    {
        // Wait until TX buffer is empty (TXE = SET)
        while (SPI_GetFlagStatus(pSPIx, SPI_FLAG_TXE) == CLEAR);
        
        // Send data
        if (READ_BIT(pSPIx->CR1, SPI_CR1_DFF_Pos) == SET)
        {
            // 16-bit data frame
            uint16_t tx_frame = (uint16_t)pTxBuffer[0] | ((uint16_t)pTxBuffer[1] << 8U);
            pSPIx->DR = tx_frame;
            TxLength -= 2U;
            pTxBuffer += 2U;
        }
        else
        {
            // 8-bit data frame
            pSPIx->DR = pTxBuffer[0];
            TxLength -= 1U;
            pTxBuffer += 1U;
        }

        // Wait until RX buffer is full (not empty) (RXNE = SET)
        while (SPI_GetFlagStatus(pSPIx, SPI_FLAG_RXNE) == CLEAR);

        // Read data
        if (READ_BIT(pSPIx->CR1, SPI_CR1_DFF_Pos) == SET)
        {
            // 16-bit data frame
            uint16_t rx_frame = (uint16_t)(pSPIx->DR & 0xFFFFU);
            pRxBuffer[0] = (uint8_t)(rx_frame & 0xFFU);
            pRxBuffer[1] = (uint8_t)((rx_frame >> 8U) & 0xFFU);
            RxLength -= 2U;
            pRxBuffer += 2U;
        }
        else
        {
            // 8-bit data frame
            pRxBuffer[0] = (uint8_t)(pSPIx->DR & 0xFFU);
            RxLength -= 1U;
            pRxBuffer += 1U;
        }
    }

    // Wait until SPI peripheral finishes shifting
    while (SPI_GetFlagStatus(pSPIx, SPI_FLAG_BSY) == SET);

    return SPI_FUNC_STATUS_OK;
}