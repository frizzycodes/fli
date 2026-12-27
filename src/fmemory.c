#include "flib.h"
#include <stdint.h>

void *f_memcpy(void *dest, const void *src, size_t n)
{
    assert(dest != NULL && src != NULL);

    unsigned char *d_bytes = (unsigned char *)dest;
    const unsigned char *s_bytes = (const unsigned char *)src;

    /*
     * Only pointers with the same alignment offset can become WORD-aligned
     * together. If their offsets differ, they remain different because both
     * pointers advance one byte per iteration.
     */
    if (((uintptr_t)d_bytes & (WORD - 1)) == ((uintptr_t)s_bytes & (WORD - 1)))
    {

        /*
         * addr & (WORD - 1) extracts the byte offset within the current WORD.
         *
         *      0             -> WORD aligned
         *      1..WORD - 1   -> unaligned
         *
         * Copy bytes until both pointers reach the next WORD boundary.
         */
        while (((uintptr_t)d_bytes & (WORD - 1)) && n)
        {
            *d_bytes++ = *s_bytes++;
            n--;
        }

        /*
         * Both pointers are now naturally WORD-aligned, allowing machine-word
         * copies instead of byte-wise copies.
         *
         * TODO:
         * Casting to size_t * is subject to C's strict aliasing rules.
         * Investigate compiler extensions (e.g. __attribute__((may_alias)))
         * used by production libc implementations.
         */
        size_t *d_words = (size_t *)d_bytes;
        const size_t *s_words = (const size_t *)s_bytes;

        /* Copy one machine WORD per iteration. */
        while (n >= WORD)
        {
            *d_words++ = *s_words++;
            n -= WORD;
        }

        /* Continue the remaining tail bytes. */
        d_bytes = (unsigned char *)d_words;
        s_bytes = (const unsigned char *)s_words;
    }

    /* Handles remaining bytes, or the entire copy if word-copy was skipped. */
    while (n--)
        *d_bytes++ = *s_bytes++;

    return dest;
}
void *f_memset(void *dest, int c, size_t n)
{
    assert(dest != NULL);

    unsigned char byte = (unsigned char)c;
    size_t pattern = byte * (~(size_t)0 / 0xFF);
    /*
    size_t pattern = c;
    pattern = pattern | pattern << 8;
    pattern = pattern | pattern << 16;

    #if SIZE_MAX > 0xFFFFFFFF
    pattern = pattern | pattern << 32;
    #endif

    */
    size_t *d = (size_t *)dest;
    while (n >= sizeof(size_t))
    {
        *d++ = pattern;
        n -= sizeof(size_t);
    }

    unsigned char *d_bytes = (unsigned char *)d;
    while (n--)
    {
        *d_bytes++ = byte;
    }
    return dest;
}