/**
 * File name: rcc-driver.c
 *
 * Created on: 02/06/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include "stm32f407xx.h"
#include "rcc-driver.h"


/* Keep prescaler lookup tables in Flash (.rodata) with internal linkage */
static const uint16_t AHB_Prescaler[] = {2U, 4U, 8U, 16U, 64U, 128U, 256U, 512U};
static const uint8_t APB_Prescaler[] = {2U, 4U, 8U, 16U};


/* ====================================================== APIs ====================================================== */

RCC_FunctionStatus_t RCC_PeripheralClockControl(RCC_Peripheral_t peripheral, uint8_t EN_or_DI)
{
    uint32_t bus = ((uint32_t)(peripheral) & RCC_BUS_MASK);
    uint32_t bit_position = ((uint32_t)(peripheral) & RCC_BITPOS_MASK);

    // Guard against invalid shift widths (>= 32 causes UB) and invalid enable/disable values
    if (bit_position > 31U || (EN_or_DI != ENABLE && EN_or_DI != DISABLE))
        return RCC_FUNC_STATUS_INVALID_PARAMETER;

    if (EN_or_DI == ENABLE)
    {
        /*
         * Perform a dummy read-back after setting any RCC_xxENR bit to satisfy the
         * STM32F4 peripheral clock-enable delay requirement (ES0182 Errata 2.1.13).
         */
        volatile uint32_t dummy_read = 0U;

        if (bus == RCC_BUS_AHB1)
        {
            SET_BIT(RCC->AHB1ENR, bit_position);
            dummy_read = RCC->AHB1ENR;
            (void)dummy_read;
            return RCC_FUNC_STATUS_OK;
        }
        else if (bus == RCC_BUS_AHB2)
        {
            SET_BIT(RCC->AHB2ENR, bit_position);
            dummy_read = RCC->AHB2ENR;
            (void)dummy_read;
            return RCC_FUNC_STATUS_OK;
        }
        else if (bus == RCC_BUS_AHB3)
        {
            SET_BIT(RCC->AHB3ENR, bit_position);
            dummy_read = RCC->AHB3ENR;
            (void)dummy_read;
            return RCC_FUNC_STATUS_OK;
        }
        else if (bus == RCC_BUS_APB1)
        {
            SET_BIT(RCC->APB1ENR, bit_position);
            dummy_read = RCC->APB1ENR;
            (void)dummy_read;
            return RCC_FUNC_STATUS_OK;
        }
        else if (bus == RCC_BUS_APB2)
        {
            SET_BIT(RCC->APB2ENR, bit_position);
            dummy_read = RCC->APB2ENR;
            (void)dummy_read;
            return RCC_FUNC_STATUS_OK;
        }
    }
    else
    {
        if (bus == RCC_BUS_AHB1)
        {
            CLEAR_BIT(RCC->AHB1ENR, bit_position);
            return RCC_FUNC_STATUS_OK;
        }
        else if (bus == RCC_BUS_AHB2)
        {
            CLEAR_BIT(RCC->AHB2ENR, bit_position);
            return RCC_FUNC_STATUS_OK;
        }
        else if (bus == RCC_BUS_AHB3)
        {
            CLEAR_BIT(RCC->AHB3ENR, bit_position);
            return RCC_FUNC_STATUS_OK;
        }
        else if (bus == RCC_BUS_APB1)
        {
            CLEAR_BIT(RCC->APB1ENR, bit_position);
            return RCC_FUNC_STATUS_OK;
        }
        else if (bus == RCC_BUS_APB2)
        {
            CLEAR_BIT(RCC->APB2ENR, bit_position);
            return RCC_FUNC_STATUS_OK;
        }
    }

    return RCC_FUNC_STATUS_ERROR;
}


RCC_FunctionStatus_t RCC_ResetPeripheral(RCC_Peripheral_t peripheral)
{
    uint32_t bus = ((uint32_t)(peripheral) & RCC_BUS_MASK);
    uint32_t bit_position = ((uint32_t)(peripheral) & RCC_BITPOS_MASK);

    if (bit_position > 31U)
        return RCC_FUNC_STATUS_INVALID_PARAMETER;

    if (bus == RCC_BUS_AHB1)
    {
        SET_BIT(RCC->AHB1RSTR, bit_position);
        CLEAR_BIT(RCC->AHB1RSTR, bit_position);
        return RCC_FUNC_STATUS_OK;
    }
    else if (bus == RCC_BUS_AHB2)
    {
        SET_BIT(RCC->AHB2RSTR, bit_position);
        CLEAR_BIT(RCC->AHB2RSTR, bit_position);
        return RCC_FUNC_STATUS_OK;
    }
    else if (bus == RCC_BUS_AHB3)
    {
        SET_BIT(RCC->AHB3RSTR, bit_position);
        CLEAR_BIT(RCC->AHB3RSTR, bit_position);
        return RCC_FUNC_STATUS_OK;
    }
    else if (bus == RCC_BUS_APB1)
    {
        SET_BIT(RCC->APB1RSTR, bit_position);
        CLEAR_BIT(RCC->APB1RSTR, bit_position);
        return RCC_FUNC_STATUS_OK;
    }
    else if (bus == RCC_BUS_APB2)
    {
        SET_BIT(RCC->APB2RSTR, bit_position);
        CLEAR_BIT(RCC->APB2RSTR, bit_position);
        return RCC_FUNC_STATUS_OK;
    }

    return RCC_FUNC_STATUS_ERROR;
}


RCC_SystemClockSource_t RCC_GetSystemClockSource(void)
{
    uint8_t temp = (RCC->CFGR >> RCC_CFGR_SWS_Pos) & 3U;
    return (RCC_SystemClockSource_t)(temp);
}


RCC_PLLClockSource_t RCC_GetPLLClockSource(void)
{
    uint8_t temp = READ_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_Pos);
    return (RCC_PLLClockSource_t)(temp);
}


uint32_t RCC_GetSystemClockFreq(void)
{
    RCC_SystemClockSource_t source = RCC_GetSystemClockSource();
    if (source == RCC_SYSTEM_CLOCK_SOURCE_HSI)
        return 16000000U; // 16 MHz
    else if (source == RCC_SYSTEM_CLOCK_SOURCE_HSE)
        return HSE_VALUE; // Defined in rcc-driver.h

    uint32_t PLLM = (RCC->PLLCFGR >> RCC_PLLCFGR_PLLM_Pos) & 63U;
    uint32_t PLLN = (RCC->PLLCFGR >> RCC_PLLCFGR_PLLN_Pos) & 511U;
    uint32_t PLLP = 2U * (((RCC->PLLCFGR >> RCC_PLLCFGR_PLLP_Pos) & 3U) + 1U);

    // Guard against division by zero / invalid PLLM (< 2 is illegal per RM0090 Section 7.3.2)
    if (PLLM < 2U)
        return 0U;

    uint32_t pll_source = 16000000U;
    if (RCC_GetPLLClockSource() == RCC_PLL_CLOCK_SOURCE_HSE)
        pll_source = HSE_VALUE;

    // Use 64-bit intermediate product to prevent uint32_t overflow (e.g. 16 MHz * 336 = 5.376e9)
    uint32_t sysclk = (uint32_t)((((uint64_t)pll_source * PLLN) / PLLM) / PLLP);
    return sysclk;
}


uint32_t RCC_GetHCLKFreq(void)
{
    uint32_t system_clock = RCC_GetSystemClockFreq();
    uint32_t temp = ((RCC->CFGR >> RCC_CFGR_HPRE_Pos) & 15U);

    if (temp <= 7)
        return system_clock;
    
    return system_clock / AHB_Prescaler[temp - 8U];
}


uint32_t RCC_GetPCLK1Freq(void)
{
    uint32_t hclk = RCC_GetHCLKFreq();
    uint32_t temp = ((RCC->CFGR >> RCC_CFGR_PPRE1_Pos) & 7U);

    if (temp <= 3)
        return hclk;

    return hclk / APB_Prescaler[temp - 4U];
}


uint32_t RCC_GetPCLK2Freq(void)
{
    uint32_t hclk = RCC_GetHCLKFreq();
    uint32_t temp = ((RCC->CFGR >> RCC_CFGR_PPRE2_Pos) & 7U);

    if (temp <= 3)
        return hclk;

    return hclk / APB_Prescaler[temp - 4U];
}


uint32_t RCC_GetI2CClockFreq(void)
{
    return RCC_GetPCLK1Freq();
}


uint8_t RCC_IsHSIReady(void)
{
    return READ_BIT(RCC->CR, RCC_CR_HSIRDY_Pos);
}


uint8_t RCC_IsHSEReady(void)
{
    return READ_BIT(RCC->CR, RCC_CR_HSERDY_Pos);
}


uint8_t RCC_IsPLLReady(void)
{
    return READ_BIT(RCC->CR, RCC_CR_PLLRDY_Pos);
}


RCC_FunctionStatus_t RCC_SetSystemClock(RCC_SystemClockSource_t source)
{
    // Validate clock source via tempreg_cfgr BEFORE writing RCC->CFGR so an invalid
    // parameter never accidentally resets SW[1:0] back to HSI (00)
    uint32_t tempreg_cfgr = RCC->CFGR & ~(3U << RCC_CFGR_SW_Pos);

    if (source == RCC_SYSTEM_CLOCK_SOURCE_HSI)
        tempreg_cfgr |= (0U << RCC_CFGR_SW_Pos);
    else if (source == RCC_SYSTEM_CLOCK_SOURCE_HSE)
        tempreg_cfgr |= (1U << RCC_CFGR_SW_Pos);
    else if (source == RCC_SYSTEM_CLOCK_SOURCE_PLL)
        tempreg_cfgr |= (2U << RCC_CFGR_SW_Pos);
    else
        return RCC_FUNC_STATUS_INVALID_PARAMETER;

    RCC->CFGR = tempreg_cfgr;
    return RCC_FUNC_STATUS_OK;
}


RCC_FunctionStatus_t RCC_ClockSourceControl(RCC_SystemClockSource_t source, uint8_t EN_or_DI)
{
    if (EN_or_DI != ENABLE && EN_or_DI != DISABLE)
        return RCC_FUNC_STATUS_INVALID_PARAMETER;

    if (EN_or_DI == ENABLE)
    {
        if (source == RCC_SYSTEM_CLOCK_SOURCE_HSI)
        {
            SET_BIT(RCC->CR, RCC_CR_HSION_Pos);
            return RCC_FUNC_STATUS_OK;
        }
        else if (source == RCC_SYSTEM_CLOCK_SOURCE_HSE)
        {
            SET_BIT(RCC->CR, RCC_CR_HSEON_Pos);
            return RCC_FUNC_STATUS_OK;
        }
        else if (source == RCC_SYSTEM_CLOCK_SOURCE_PLL)
        {
            SET_BIT(RCC->CR, RCC_CR_PLLON_Pos);
            return RCC_FUNC_STATUS_OK;
        }
    }
    else
    {
        if (source == RCC_SYSTEM_CLOCK_SOURCE_HSI)
        {
            CLEAR_BIT(RCC->CR, RCC_CR_HSION_Pos);
            return RCC_FUNC_STATUS_OK;
        }
        else if (source == RCC_SYSTEM_CLOCK_SOURCE_HSE)
        {
            CLEAR_BIT(RCC->CR, RCC_CR_HSEON_Pos);
            return RCC_FUNC_STATUS_OK;
        }
        else if (source == RCC_SYSTEM_CLOCK_SOURCE_PLL)
        {
            CLEAR_BIT(RCC->CR, RCC_CR_PLLON_Pos);
            return RCC_FUNC_STATUS_OK;
        }
    }

    return RCC_FUNC_STATUS_INVALID_PARAMETER;
}