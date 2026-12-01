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

EXTI_FunctionStatus_t EXTI_Init(EXTI_Handle_t *pEXTI_Handle)
{
    if (pEXTI_Handle == NULL)
        return EXTI_FUNC_STATUS_INVALID_PARAMETER;
    
    EXTI_LineNumber_t LineNumber = pEXTI_Handle->EXTI_Config.EXTI_LineNumber;
    EXTI_Mode_t Mode = pEXTI_Handle->EXTI_Config.EXTI_Mode;
    EXTI_Trigger_t Trigger = pEXTI_Handle->EXTI_Config.EXTI_Trigger;
    GPIO_PortCode_t PortCode = pEXTI_Handle->EXTI_Config.EXTI_GPIO_PortCode;

    // Validate all configuration fields upfront before modifying any EXTI/SYSCFG registers
    if (LineNumber > EXTI_MAX_LINE || Trigger > EXTI_TRIGGER_BOTH || Mode != EXTI_MODE_INTERRUPT)
        return EXTI_FUNC_STATUS_INVALID_PARAMETER;

    if (LineNumber <= EXTI_LINE_15 && PortCode > GPIO_MAX_PORTCODE)
        return EXTI_FUNC_STATUS_INVALID_PARAMETER;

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
    else if (Trigger == EXTI_TRIGGER_BOTH)
    {
        tempreg_rtsr |= (1U << (uint32_t)LineNumber); // Both edges
        tempreg_ftsr |= (1U << (uint32_t)LineNumber);
    }

    EXTI->RTSR = tempreg_rtsr;
    EXTI->FTSR = tempreg_ftsr;

    // Map GPIO port to EXTI line (only applicable to lines 0–15; lines 16–22 are internal sources)
    if (LineNumber <= EXTI_LINE_15)
    {
        uint8_t exticr_idx = (uint8_t)((uint32_t)LineNumber / 4U);
        uint8_t shift = (uint8_t)(((uint32_t)LineNumber % 4U) * 4U);

        RCC_PeripheralClockControl(RCC_PERIPHERAL_SYSCFG, ENABLE); // Enable SYSCFG clock

        uint32_t tempreg_exticr = SYSCFG->EXTICR[exticr_idx];
        tempreg_exticr &= ~(15U << shift);
        tempreg_exticr |= ((uint32_t)PortCode << shift);
        SYSCFG->EXTICR[exticr_idx] = tempreg_exticr;
    }

    // Clear stale pending flag (write-1-to-clear), mask event mode, and unmask interrupt delivery
    EXTI->PR = (1U << (uint32_t)LineNumber);
    CLEAR_BIT(EXTI->EMR, (uint32_t)LineNumber);
    SET_BIT(EXTI->IMR, (uint32_t)LineNumber);

    return EXTI_FUNC_STATUS_OK;
}


EXTI_FunctionStatus_t EXTI_DeInit(EXTI_LineNumber_t LineNumber)
{
    if (LineNumber > EXTI_MAX_LINE)
        return EXTI_FUNC_STATUS_INVALID_PARAMETER;
    
    CLEAR_BIT(EXTI->IMR, (uint32_t)LineNumber);
    CLEAR_BIT(EXTI->EMR, (uint32_t)LineNumber);
    CLEAR_BIT(EXTI->RTSR, (uint32_t)LineNumber);
    CLEAR_BIT(EXTI->FTSR, (uint32_t)LineNumber);
    EXTI->PR = (1U << (uint32_t)LineNumber); // Write-1-to-clear

    if (LineNumber <= EXTI_LINE_15)
    {
        uint8_t exticr_idx = (uint8_t)((uint32_t)LineNumber / 4U);
        uint8_t shift = (uint8_t)(((uint32_t)LineNumber % 4U) * 4U);

        RCC_PeripheralClockControl(RCC_PERIPHERAL_SYSCFG, ENABLE);
        SYSCFG->EXTICR[exticr_idx] &= ~(15U << shift);
    }
    
    return EXTI_FUNC_STATUS_OK;
}


EXTI_FunctionStatus_t EXTI_ClearPending(EXTI_LineNumber_t LineNumber)
{
    if (LineNumber > EXTI_MAX_LINE)
        return EXTI_FUNC_STATUS_INVALID_PARAMETER;

    EXTI->PR = (1U << (uint32_t)LineNumber); // Write-1-to-clear
    return EXTI_FUNC_STATUS_OK;
}


uint8_t EXTI_GetPending(EXTI_LineNumber_t LineNumber)
{
    // Guard against out-of-range EXTI line numbers before bit-shifting
    if (LineNumber > EXTI_MAX_LINE)
        return CLEAR;

    return (uint8_t)READ_BIT(EXTI->PR, (uint32_t)LineNumber);
}