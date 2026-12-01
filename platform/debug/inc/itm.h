/**
 * File name: itm.h
 *
 * Created on: 17/05/2026
 * Author: Van Tung Dinh
 */

#ifndef INC_ITM_H_
#define INC_ITM_H_

#include <stdint.h>


/* ===================================================== MACROS ===================================================== */

#define ITM_STIM0               (*(volatile uint32_t *)(0xE0000000U))   /*!< ITM Stimulus Port 0 32-bit readiness/write register */
#define ITM_STIM0_U8            (*(volatile uint8_t *)(0xE0000000U))    /*!< ITM Stimulus Port 0 8-bit byte write register */
#define ITM_TER                 (*(volatile uint32_t *)(0xE0000E00U))   /*!< ITM Trace Enable Register */
#define ITM_TCR                 (*(volatile uint32_t *)(0xE0000E80U))   /*!< ITM Trace Control Register */
#define ITM_TCR_ITMENA_Msk      (1U << 0U)                              /*!< Global ITM enable bit in ITM_TCR */


/* =================================================== FUNCTIONS ==================================================== */

/**
 * @brief Send a character through ITM Stimulus Port 0
 *
 * @param ch Character to be transmitted
 *
 * @note Used for SWO/SWV debug output via the Instrumentation Trace Macrocell (ITM).
 *       Verifies both global ITM enable (ITM_TCR.ITMENA) and Stimulus Port 0 enable
 *       (ITM_TER[0]) before polling FIFO readiness so execution never stalls when no
 *       SWO debugger is attached.
 */
void ITM_SendChar(uint8_t ch);


#endif /* INC_ITM_H_ */