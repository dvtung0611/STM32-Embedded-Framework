/**
 * File name: itm.c
 *
 * Created on: 17/05/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include "itm.h"


/* =================================================== FUNCTIONS ==================================================== */

/**
 * @brief Transmit a single byte over ITM Stimulus Port 0 when ITM and Port 0 are enabled
 */
void ITM_SendChar(uint8_t ch)
{
    // Require both global ITM enable (ITMENA) and Stimulus Port 0 enable to avoid hanging without a debugger
    if (((ITM_TCR & ITM_TCR_ITMENA_Msk) != 0U) && ((ITM_TER & 1U) != 0U))
    {
        while (ITM_STIM0 == 0U);
        ITM_STIM0_U8 = ch;
    }
}