/**
 * File name: tiny-string.h
 *
 * Created on: 12/05/2026
 * Author: Van Tung Dinh
 */

#ifndef INC_TINY_STRING_H
#define INC_TINY_STRING_H

#include <stdint.h>
#include <stddef.h>


/**
 * @brief Fill a block of memory with a specified value
 *
 * @param ptr   Pointer to the starting memory address
 * @param value Value to be written into memory (byte value)
 * @param num   Number of bytes to fill
 *
 * @return Pointer to the filled memory block (returns NULL safely if ptr is NULL)
 *
 * @note Writes the specified value byte-by-byte into the memory region starting at ptr.
 *       Returns immediately without dereferencing when ptr is NULL or num is 0.
 */
void *memset(void *ptr, int value, size_t num);


/**
 * @brief Copy a block of memory from source to destination
 *
 * @param dest Pointer to the destination memory address
 * @param src  Pointer to the source memory address
 * @param num  Number of bytes to copy
 *
 * @return Pointer to the destination memory block (returns dest safely if dest/src is NULL or num is 0)
 *
 * @note Copies data byte-by-byte from src to dest.
 *       Returns immediately without dereferencing when dest == NULL, src == NULL, dest == src, or num == 0.
 *
 * @warning Source and destination memory regions must not overlap.
 *          Use memmove() for overlapping memory regions.
 */
void *memcpy(void *dest, const void *src, size_t num);


#endif /* INC_TINY_STRING_H */