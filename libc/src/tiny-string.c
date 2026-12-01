/**
 * File name: tiny-string.c
 *
 * Created on: 12/05/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include <stddef.h>
#include "tiny-string.h"


/**
 * @brief Fill num bytes starting at ptr with (uint8_t)value
 */
void *memset(void *ptr, int value, size_t num)
{
    // Guard against NULL destination pointer or zero byte count
    if (ptr == NULL || num == 0U)
        return ptr;

    uint8_t *p = (uint8_t *)(ptr);
    
    while (num--)
    {
        *p++ = (uint8_t)(value);
    }

    return ptr;
}


/**
 * @brief Copy num bytes from non-overlapping src to dest
 */
void *memcpy(void *dest, const void *src, size_t num)
{
    // Guard against NULL pointers, self-copy, or zero byte count
    if (dest == NULL || src == NULL || dest == src || num == 0U)
        return dest;

    uint8_t *pdest = (uint8_t *)(dest);
    const uint8_t *psrc = (const uint8_t *)(src);

    while (num--)
    {
        *pdest++ = *psrc++;
    }

    return dest;
}