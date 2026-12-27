#ifndef FMEMORY
#define FMEMORY

#include <stddef.h>

/*
 * Copy n bytes from src to dest.
 *
 * The memory regions must not overlap.
 *
 * @param dest Destination buffer.
 * @param src Source buffer.
 * @param n Number of bytes to copy.
 *
 * @return dest.
 */
void *f_memcpy(void *dest, const void *src, size_t n);

/*
 * Fill a block of memory with the specified byte value.
 *
 * @param dest Destination buffer.
 * @param c Byte value to write.
 * @param n Number of bytes to fill.
 *
 * @return dest.
 */
void *f_memset(void *dest, int c, size_t n);
#endif