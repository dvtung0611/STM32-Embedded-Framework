/**
 * File name: exti-driver.c
 *
 * Created on: 24/04/2026
 * Author: Van Tung Dinh
 */

#include "stm32f407xx.h"
#include "exti-driver.h"
#include "rcc-driver.h"


/* ====================================================== APIs ====================================================== */

/**
 * @brief Initialize an EXTI line (0..22) in Interrupt or Event mode with edge selection
 */
EXTI_FunctionStatus_t EXTI_Init(EXTI_Handle_t *pEXTI_Handle)
{
    if (pEXTI_Handle == NULL)
        return EXTI_FUNC_STATUS_INVALID_PARAMETER;
    
    EXTI_LineNumber_t LineNumber = pEXTI_Handle->EXTI_Config.EXTI_LineNumber;
    EXTI_Mode_t Mode = pEXTI_Handle->EXTI_Config.EXTI_Mode;
    EXTI_Trigger_t Trigger = pEXTI_Handle->EXTI_Config.EXTI_Trigger;
    GPIO_PortCode_t PortCode = pEXTI_Handle->EXTI_Config.EXTI_GPIO_PortCode;

    // Validate all configuration fields upfront before modifying any EXTI/SYSCFG registers
    if ((uint32_t)LineNumber > (uint32_t)EXTI_MAX_LINE ||
        (uint32_t)Trigger > (uint32_t)EXTI_TRIGGER_BOTH ||
        (Mode != EXTI_MODE_INTERRUPT && Mode != EXTI_MODE_EVENT))
    {
        return EXTI_FUNC_STATUS_INVALID_PARAMETER;
    }

    if ((uint32_t)LineNumber <= (uint32_t)EXTI_LINE_15 &&
        (uint32_t)PortCode > (uint32_t)GPIO_MAX_PORTCODE)
    {
        return EXTI_FUNC_STATUS_INVALID_PARAMETER;
    }

    // Configure trigger edge via temporary register copies
    uint32_t tempreg_rtsr = EXTI->RTSR & ~(1U << (uint32_t)LineNumber);
    uint32_t tempreg_ftsr = EXTI->FTSR & ~(1U << (uint32_t)LineNumber);

    if (Trigger == EXTI_TRIGGER_RISING)
    {
        tempreg_rtsr |= (1U << (uint32_t)LineNumber); // Rising edge trigger
    }
    else if (Trigger == EXTI_TRIGGER_FALLING)
    {
        tempreg_ftsr |= (1U << (uint32_t)LineNumber); // Falling edge trigger
    }
    else
    {
        tempreg_rtsr |= (1U << (uint32_t)LineNumber); // Both edges
        tempreg_ftsr |= (1U << (uint32_t)LineNumber);
    }

    EXTI->RTSR = tempreg_rtsr;
    EXTI->FTSR = tempreg_ftsr;

    // Map GPIO port to EXTI line (only applicable to lines 0–15; lines 16–22 are internal sources)
    if ((uint32_t)LineNumber <= (uint32_t)EXTI_LINE_15)
    {
        uint8_t exticr_idx = (uint8_t)((uint32_t)LineNumber / 4U);
        uint8_t shift = (uint8_t)(((uint32_t)LineNumber % 4U) * 4U);

        RCC_PeripheralClockControl(RCC_PERIPHERAL_SYSCFG, ENABLE); // Enable SYSCFG clock

        uint32_t tempreg_exticr = SYSCFG->EXTICR[exticr_idx];
        tempreg_exticr &= ~(15U << shift);
        tempreg_exticr |= ((uint32_t)PortCode << shift);
        SYSCFG->EXTICR[exticr_idx] = tempreg_exticr;
    }

    // Clear stale pending flag (write-1-to-clear) and unmask either IMR (Interrupt) or EMR (Event)
    EXTI->PR = (1U << (uint32_t)LineNumber);
    if (Mode == EXTI_MODE_INTERRUPT)
    {
        CLEAR_BIT(EXTI->EMR, (uint32_t)LineNumber);
        SET_BIT(EXTI->IMR, (uint32_t)LineNumber);
    }
    else
    {
        CLEAR_BIT(EXTI->IMR, (uint32_t)LineNumber);
        SET_BIT(EXTI->EMR, (uint32_t)LineNumber);
    }

    return EXTI_FUNC_STATUS_OK;
}


/**
 * @brief Mask and reset configuration of a specific EXTI line
 */
EXTI_FunctionStatus_t EXTI_DeInit(EXTI_LineNumber_t LineNumber)
{
    if ((uint32_t)LineNumber > (uint32_t)EXTI_MAX_LINE)
        return EXTI_FUNC_STATUS_INVALID_PARAMETER;
    
    CLEAR_BIT(EXTI->IMR, (uint32_t)LineNumber);
    CLEAR_BIT(EXTI->EMR, (uint32_t)LineNumber);
    CLEAR_BIT(EXTI->RTSR, (uint32_t)LineNumber);
    CLEAR_BIT(EXTI->FTSR, (uint32_t)LineNumber);
    EXTI->PR = (1U << (uint32_t)LineNumber); // Write-1-to-clear

    if ((uint32_t)LineNumber <= (uint32_t)EXTI_LINE_15)
    {
        uint8_t exticr_idx = (uint8_t)((uint32_t)LineNumber / 4U);
        uint8_t shift = (uint8_t)(((uint32_t)LineNumber % 4U) * 4U);

        RCC_PeripheralClockControl(RCC_PERIPHERAL_SYSCFG, ENABLE);
        SYSCFG->EXTICR[exticr_idx] &= ~(15U << shift);
    }
    
    return EXTI_FUNC_STATUS_OK;
}


/**
 * @brief Clear pending trigger flag in EXTI_PR by writing 1 directly (rc_w1)
 */
EXTI_FunctionStatus_t EXTI_ClearPending(EXTI_LineNumber_t LineNumber)
{
    if ((uint32_t)LineNumber > (uint32_t)EXTI_MAX_LINE)
        return EXTI_FUNC_STATUS_INVALID_PARAMETER;

    EXTI->PR = (1U << (uint32_t)LineNumber); // Write-1-to-clear
    return EXTI_FUNC_STATUS_OK;
}


/**
 * @brief Read pending trigger status (SET or CLEAR) of an EXTI line
 */
uint8_t EXTI_GetPending(EXTI_LineNumber_t LineNumber)
{
    // Guard against out-of-range EXTI line numbers before bit-shifting
    if ((uint32_t)LineNumber > (uint32_t)EXTI_MAX_LINE)
        return CLEAR;

    return (uint8_t)READ_BIT(EXTI->PR, (uint32_t)LineNumber);
}