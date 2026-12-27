#include "flib.h"
#include <errno.h>
ssize_t safe_write(int fd, const void *buffer, size_t n)
{
    size_t total_written = 0;
    while (total_written < n)
    {
        ssize_t written =
            write(fd, (unsigned char *)buffer + total_written, n - total_written);
        if (written == 0)
        {
            errno = EIO;
            return -1;
        }
        if (written < 0)
        {
            if (errno == EINTR)
                continue;
            if (total_written > 0)
                return total_written;
            return -1;
        }
        total_written += written;
    }
    return total_written;
}

ssize_t safe_read(int fd, void *buf, size_t n)
{
    assert(buf != NULL);
    ssize_t total_read = 0;
    unsigned char *bytes = buf; // Pointer to the Read dump buffer
    while ((size_t)total_read < n)
    {
        ssize_t bytes_read = read(fd, bytes + total_read, n - (size_t)total_read);
        if (bytes_read == 0)
        {
            break;
        }
        if (bytes_read < 0)
        {
            if (errno == EINTR)
                continue;
            if (total_read > 0)
                return total_read;
            return -1;
        }
        total_read += bytes_read;
    }
    return total_read;
}