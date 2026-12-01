/**
 * File name: syscalls.c
 *
 * Created on: 13/05/2026
 * Author: Van Tung Dinh
 */

#include <stddef.h>
#include <stdint.h>
#include "itm.h"


/**
 * @brief Low-level write syscall hook routing standard output/error to ITM Stimulus Port 0
 *
 * @param file File descriptor (unused; stdout/stderr routed to SWO)
 * @param ptr  Pointer to character buffer
 * @param len  Number of bytes to write
 *
 * @return Number of bytes written (>= 0), or -1 on NULL buffer or negative length
 */
int _write(int file, char *ptr, int len)
{
    (void)(file);

    if (ptr == NULL || len < 0)
        return -1;

    if (len == 0)
        return 0;

    const char *pData = ptr;

    for (int i = 0; i < len; i += 1)
    {
        ITM_SendChar((uint8_t)(*pData++));
    }

    return len;
}