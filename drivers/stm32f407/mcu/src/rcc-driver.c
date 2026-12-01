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


/**
 * @brief Compute the current SYSCLK frequency in Hz from SWS and PLLCFGR
 */
uint32_t RCC_GetSystemClockFreq(void)
{
    RCC_SystemClockSource_t source = RCC_GetSystemClockSource();
    if (source == RCC_SYSTEM_CLOCK_SOURCE_HSI)
        return 16000000U; // 16 MHz
    else if (source == RCC_SYSTEM_CLOCK_SOURCE_HSE)
        return HSE_VALUE; // Defined in rcc-driver.h
    else if (source != RCC_SYSTEM_CLOCK_SOURCE_PLL)
        return 0U;        // Guard against illegal SWS = 0b11 state

    uint32_t PLLM = (RCC->PLLCFGR >> RCC_PLLCFGR_PLLM_Pos) & 63U;
    uint32_t PLLN = (RCC->PLLCFGR >> RCC_PLLCFGR_PLLN_Pos) & 511U;
    uint32_t PLLP = 2U * (((RCC->PLLCFGR >> RCC_PLLCFGR_PLLP_Pos) & 3U) + 1U);

    // Guard against division by zero and out-of-spec PLLM/PLLN ranges (RM0090 Section 7.3.2: PLLM in [2..63], PLLN in [50..432])
    if (PLLM < 2U || PLLN < 50U || PLLN > 432U)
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

    if (temp <= 7U)
        return system_clock;
    
    return system_clock / AHB_Prescaler[temp - 8U];
}


uint32_t RCC_GetPCLK1Freq(void)
{
    uint32_t hclk = RCC_GetHCLKFreq();
    uint32_t temp = ((RCC->CFGR >> RCC_CFGR_PPRE1_Pos) & 7U);

    if (temp <= 3U)
        return hclk;

    return hclk / APB_Prescaler[temp - 4U];
}


uint32_t RCC_GetPCLK2Freq(void)
{
    uint32_t hclk = RCC_GetHCLKFreq();
    uint32_t temp = ((RCC->CFGR >> RCC_CFGR_PPRE2_Pos) & 7U);

    if (temp <= 3U)
        return hclk;

    return hclk / APB_Prescaler[temp - 4U];
}


uint32_t RCC_GetI2CClockFreq(void)
{
    return RCC_GetPCLK1Freq();
}


uint8_t RCC_IsHSIReady(void)
{
    return (uint8_t)READ_BIT(RCC->CR, RCC_CR_HSIRDY_Pos);
}


uint8_t RCC_IsHSEReady(void)
{
    return (uint8_t)READ_BIT(RCC->CR, RCC_CR_HSERDY_Pos);
}


uint8_t RCC_IsPLLReady(void)
{
    return (uint8_t)READ_BIT(RCC->CR, RCC_CR_PLLRDY_Pos);
}


/**
 * @brief Safely switch SYSCLK source after verifying source parameter and oscillator readiness
 */
RCC_FunctionStatus_t RCC_SetSystemClock(RCC_SystemClockSource_t source)
{
    uint32_t sw_bits = 0U;

    // Validate clock source enum AND verify that the target oscillator is ready before switching SW[1:0]
    if (source == RCC_SYSTEM_CLOCK_SOURCE_HSI)
    {
        if (RCC_IsHSIReady() == CLEAR)
            return RCC_FUNC_STATUS_ERROR;
        sw_bits = 0U;
    }
    else if (source == RCC_SYSTEM_CLOCK_SOURCE_HSE)
    {
        if (RCC_IsHSEReady() == CLEAR)
            return RCC_FUNC_STATUS_ERROR;
        sw_bits = 1U;
    }
    else if (source == RCC_SYSTEM_CLOCK_SOURCE_PLL)
    {
        if (RCC_IsPLLReady() == CLEAR)
            return RCC_FUNC_STATUS_ERROR;
        sw_bits = 2U;
    }
    else
    {
        return RCC_FUNC_STATUS_INVALID_PARAMETER;
    }

    uint32_t tempreg_cfgr = RCC->CFGR & ~(3U << RCC_CFGR_SW_Pos);
    tempreg_cfgr |= (sw_bits << RCC_CFGR_SW_Pos);
    RCC->CFGR = tempreg_cfgr;

    return RCC_FUNC_STATUS_OK;
}


/**
 * @brief Enable or disable HSI, HSE, or Main PLL while preventing disabling an active clock
 */
RCC_FunctionStatus_t RCC_ClockSourceControl(RCC_SystemClockSource_t source, uint8_t EN_or_DI)
{
    // Validate enable/disable action and clock source enum upfront
    if (EN_or_DI != ENABLE && EN_or_DI != DISABLE)
        return RCC_FUNC_STATUS_INVALID_PARAMETER;

    if (source != RCC_SYSTEM_CLOCK_SOURCE_HSI &&
        source != RCC_SYSTEM_CLOCK_SOURCE_HSE &&
        source != RCC_SYSTEM_CLOCK_SOURCE_PLL)
    {
        return RCC_FUNC_STATUS_INVALID_PARAMETER;
    }

    if (EN_or_DI == ENABLE)
    {
        if (source == RCC_SYSTEM_CLOCK_SOURCE_HSI)
            SET_BIT(RCC->CR, RCC_CR_HSION_Pos);
        else if (source == RCC_SYSTEM_CLOCK_SOURCE_HSE)
            SET_BIT(RCC->CR, RCC_CR_HSEON_Pos);
        else
            SET_BIT(RCC->CR, RCC_CR_PLLON_Pos);

        return RCC_FUNC_STATUS_OK;
    }

    // Prevent disabling the oscillator currently driving SYSCLK (RM0090 Section 7.3.1)
    if (source == RCC_GetSystemClockSource())
        return RCC_FUNC_STATUS_BUSY;

    // Prevent disabling HSI/HSE while it is actively feeding an enabled Main PLL or PLLI2S
    uint8_t pll_active = (uint8_t)(READ_BIT(RCC->CR, RCC_CR_PLLON_Pos) | READ_BIT(RCC->CR, RCC_CR_PLLI2SON_Pos));
    if (pll_active != CLEAR)
    {
        RCC_PLLClockSource_t pll_src = RCC_GetPLLClockSource();
        if ((source == RCC_SYSTEM_CLOCK_SOURCE_HSI && pll_src == RCC_PLL_CLOCK_SOURCE_HSI) ||
            (source == RCC_SYSTEM_CLOCK_SOURCE_HSE && pll_src == RCC_PLL_CLOCK_SOURCE_HSE))
        {
            return RCC_FUNC_STATUS_BUSY;
        }
    }

    if (source == RCC_SYSTEM_CLOCK_SOURCE_HSI)
        CLEAR_BIT(RCC->CR, RCC_CR_HSION_Pos);
    else if (source == RCC_SYSTEM_CLOCK_SOURCE_HSE)
        CLEAR_BIT(RCC->CR, RCC_CR_HSEON_Pos);
    else
        CLEAR_BIT(RCC->CR, RCC_CR_PLLON_Pos);

    return RCC_FUNC_STATUS_OK;
}