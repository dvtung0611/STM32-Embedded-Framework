/**
 * File name: nvic-driver.c
 *
 * Created on: 27/04/2026
 * Author: Van Tung Dinh
 */

#include "stm32f407xx.h"
#include "nvic-driver.h"


/* ====================================================== APIs ====================================================== */

/**
 * @brief Enable or disable a specific peripheral IRQ line in NVIC
 */
NVIC_FunctionStatus_t NVIC_IRQ_InterruptConfig(IRQNumber_t IRQNumber, uint8_t EN_or_DI)
{
    // Guard against out-of-range IRQ numbers and invalid enable/disable flags
    if ((uint32_t)IRQNumber > (uint32_t)IRQ_MAX_NUMBER ||
        (EN_or_DI != ENABLE && EN_or_DI != DISABLE))
    {
        return NVIC_FUNC_STATUS_INVALID_PARAMETER;
    }

    /* Each ISER/ICER register controls 32 IRQs */
    uint8_t reg_idx = (uint8_t)((uint32_t)IRQNumber / 32U);
    uint8_t bit_pos = (uint8_t)((uint32_t)IRQNumber % 32U);

    if (EN_or_DI == ENABLE)
    {
        /*
         * ISER is a write-1-to-set register (writing 0 has no effect).
         * Use direct assignment '=' instead of '|=' to avoid an unnecessary
         * read-modify-write cycle.
         */
        NVIC->ISER[reg_idx] = (1U << bit_pos);
    }
    else
    {
        /*
         * ICER is a write-1-to-clear register (writing 0 has no effect).
         * Reading ICER returns the current enable state of all 32 IRQs in this bank.
         * NEVER use '|=' here: doing so would read back all currently enabled IRQs
         * as '1' and write them back to ICER, unintentionally disabling every other
         * active IRQ in the same 32-IRQ bank!
         */
        NVIC->ICER[reg_idx] = (1U << bit_pos);

        /*
         * Memory barriers (per ARM Application Note 321):
         * - DSB ensures the ICER register write completes before subsequent instructions.
         * - ISB flushes the CPU pipeline so the disabled IRQ cannot fire after this point.
         */
        __asm volatile ("dsb 0xF" ::: "memory");
        __asm volatile ("isb 0xF" ::: "memory");
    }

    return NVIC_FUNC_STATUS_OK;
}


/**
 * @brief Set priority level (0..15) for a specific peripheral IRQ line in NVIC
 */
NVIC_FunctionStatus_t NVIC_IRQ_PriorityConfig(IRQNumber_t IRQNumber, NVIC_PriorityLevel IRQPriority)
{
    // Guard against out-of-range IRQ numbers and unimplemented priority levels (> 15)
    if ((uint32_t)IRQNumber > (uint32_t)IRQ_MAX_NUMBER ||
        (uint32_t)IRQPriority > (uint32_t)NVIC_IRQ_MAX_PRIORITY)
    {
        return NVIC_FUNC_STATUS_INVALID_PARAMETER;
    }

    /*
     * STM32F407 implements only the upper 4 priority bits [7:4] per IRQ byte
     * (lower bits [3:0] are unimplemented and read-as-zero / writes-ignored).
     * Direct 8-bit assignment writes the priority atomically without read-modify-write.
     */
    NVIC->IPR[(uint32_t)IRQNumber] = (uint8_t)(((uint32_t)IRQPriority & 0x0FU) << 4U);

    return NVIC_FUNC_STATUS_OK;
}