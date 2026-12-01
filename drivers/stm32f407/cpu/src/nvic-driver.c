/**
 * File name: nvic-driver.c
 *
 * Created on: 27/04/2026
 * Author: Van Tung Dinh
 */

#include "stm32f407xx.h"
#include "nvic-driver.h"


/* ====================================================== APIs ====================================================== */

void NVIC_IRQ_InterruptConfig(IRQNumber_t IRQNumber, uint8_t EN_or_DI)
{
    if (IRQNumber > IRQ_MAX_NUMBER)
        return;

    /* Each ISER/ICER register controls 32 IRQs */
    uint8_t reg_idx = (uint8_t)(IRQNumber / 32U);
    uint8_t bit_pos = (uint8_t)(IRQNumber % 32U);

    if (EN_or_DI == ENABLE)
    {
        /*
         * ISER is a write-1-to-set register (writing 0 has no effect).
         * Use direct assignment '=' instead of '|=' to avoid an unnecessary
         * read-modify-write cycle.
         */
        NVIC->ISER[reg_idx] = (1U << bit_pos);
    }
    else if (EN_or_DI == DISABLE)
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
}


void NVIC_IRQ_PriorityConfig(IRQNumber_t IRQNumber, NVIC_PriorityLevel IRQPriority)
{
    if (IRQNumber > IRQ_MAX_NUMBER || IRQPriority > NVIC_IRQ_MAX_PRIORITY)
        return;

    /*
     * STM32F407 implements only the upper 4 priority bits [7:4] per IRQ byte
     * (lower bits [3:0] are unimplemented and read-as-zero / writes-ignored).
     * Direct 8-bit assignment writes the priority atomically without read-modify-write.
     */
    NVIC->IPR[IRQNumber] = (uint8_t)((IRQPriority & 0x0FU) << 4U);
}