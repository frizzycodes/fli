#ifndef FFILE_INTERNAL_H
#define FFILE_INTERNAL_H

#include <stddef.h>

struct FILE_t
{
    int fd;
    int eof;
    int errnum;
    int mode;
    size_t bufsize;

    unsigned char *rbuf;
    unsigned char *rbase; // beginning of read buffer
    unsigned char *rpos;  // next byte to consume
    unsigned char *rend;  // one past the last "  valid " byte

    unsigned char *wbuf;
    unsigned char *wbase; // Start of the buffered output region.
    unsigned char *wpos;  // Current position in the buffer; next byte will be written here.
    unsigned char *wend;  // End of the buffer (one-past-the-last writable byte).
};
#endif