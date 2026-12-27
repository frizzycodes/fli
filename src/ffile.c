#include "flib.h"
#include "ffile_internal.h"
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <fcntl.h>
ssize_t file_read(FILE_t *file, void *buf, size_t n) // ToDO
{
    assert(file != NULL);
    if (file->eof)
        return 0;
    ssize_t available = file->rend - file->rpos;
    if (n <= available)
    {
        f_memcpy(buf, file->rpos, n);
        file->rpos += n;
        return n;
    }
    else if (n < file->bufsize)
    {
        f_memcpy(buf, file->rpos, available);
        file->rpos += available;
        ssize_t current_read = safe_read(file->fd, file->rbuf, file->bufsize);
        if (current_read == 0)
        {
            file->eof = 1;
            return available;
        }
        if (current_read < 0)
        {
            file->errnum = errno;
            return -1;
        }
        file->rpos = file->rbuf;
        file->rend = file->rbuf + current_read;
        size_t remaining = n - available;
        size_t to_copy = (current_read > remaining ? remaining : current_read);
        f_memcpy((unsigned char *)buf + available, file->rpos, to_copy);
        file->rpos += to_copy;
        return available + to_copy;
    }
    else
    {
        ssize_t current_read = safe_read(file->fd, buf, n);
        if (current_read == 0)
        {
            file->eof = 1;
            return 0;
        }
        if (current_read < 0)
        {
            file->errnum = errno;
            return -1;
        }
        file->rpos = file->rend = file->rbuf;
        return current_read;
    }
}
ssize_t file_write(FILE_t *file, const void *buf, size_t n)
{
    assert(file != NULL);
    size_t space_left = file->wend - file->wpos;
    if (n <= space_left)
    {
        f_memcpy(file->wpos, buf, n);
        file->wpos += n;
        return n;
    }
    else if (n < file->bufsize)
    {
        f_memcpy(file->wpos, buf, space_left);
        if (fflush(file) < 0)
        {
            file->errnum = errno;
            return -1;
        }
        f_memcpy(file->wpos, (unsigned char *)buf + space_left, n - space_left);
        file->wpos += n - space_left;
        return n;
    }
    else
    {
        if (fflush(file) < 0)
        {
            file->errnum = errno;
            return -1;
        }
        ssize_t written = safe_write(file->fd, buf, n);
        if (written < 0)
        {
            file->errnum = errno;
            return -1;
        }
        return written;
    }
}
int file_flush(FILE_t *file)
{
    assert(file != NULL);
    if (file != NULL)
    {
        if (file->wpos != file->wbase)
        {
            ssize_t cnt = 0;
            size_t wlen = file->wpos - file->wbase;
            while (cnt < wlen)
            {
                ssize_t written = write(file->fd, file->wbase + cnt, wlen - cnt);
                if (written == 0)
                {
                    errno = EIO;
                    return EOF;
                }
                if (written < 0)
                {
                    if (errno == EINTR)
                        continue;
                    file->errnum = errno;
                    return EOF;
                }
                cnt += written;
            }
            file->wpos = file->wbase;
            return 0;
        }
        return 0; // Nothing to flush from the given File stream
    }
}

int file_init(FILE_t *file, int mode)
{
    assert(file != NULL);
    f_memset(file, 0, sizeof(*file));
    file->mode = mode;
    file->bufsize = F_BUFSIZE;

    if (mode != F_WRONLY) // Read Only Allocations
    {
        file->rbuf = malloc(file->bufsize);
        if (file->rbuf == NULL)
        {
            file->errnum = errno;
            return -1;
        }
        file->rbase = file->rbuf;
        file->rend = file->rbase;
        file->rpos = file->rbase;
    }
    if (mode != F_RDONLY) // Write Only Allocations
    {
        file->wbuf = malloc(file->bufsize);
        if (file->wbuf == NULL)
        {
            free(file->rbuf); // free(NULL) is defined by the C standard to do nothing.
            file->errnum = errno;
            return -1;
        }
        file->wbase = file->wbuf;
        file->wend = file->wbuf + file->bufsize;
        file->wpos = file->wbase;
    }
    return 0;
}

FILE_t *file_open(const char *path, int flags, ...)
{
    assert(path != NULL);
    FILE_t *file = malloc(sizeof(FILE_t));
    if (file == NULL)
        return NULL;
    if (flags & O_CREAT)
    {
        va_list ap;
        va_start(ap, flags);
        mode_t mode = va_arg(ap, mode_t);
        va_end(ap);
        file->fd = open(path, flags, mode);
    }
    else
    {
        file->fd = open(path, flags);
    }
    if (file->fd < 0)
    {
        free(file);
        return NULL;
    }
    if (file_init(file, flags & O_ACCMODE) == -1)
    {
        close(file->fd);
        free(file);
        return NULL;
    }
    return file;
}

int file_close(FILE_t *file)
{
    assert(file != NULL);
    int rc = 0;
    if (file_flush(file) < 0)
        rc = -1;
    if (close(file->fd) < 0)
        rc = -1;
    free(file->rbuf);
    free(file->wbuf);
    free(file);
    return rc;
}

int file_getc(FILE_t *file)
{
    assert(file != NULL);
    if (file->eof == 1)
        return EOF;
    else if (file->rpos < file->rend)
        return *((file->rpos)++);
    else
    {
        ssize_t current_read = safe_read(file->fd, file->rbuf, file->bufsize);
        if (current_read == 0)
        {
            file->eof = 1;
            return EOF;
        }
        else if (current_read < 0)
        {
            file->errnum = errno;
            return EOF;
        }
        else
        {
            file->rpos = file->rbuf;
            file->rend = file->rbuf + current_read;
            return *((file->rpos)++);
        }
    }
}
int file_peek(FILE_t *file)
{
    assert(file != NULL);
    if (file->eof == 1)
        return EOF;
    else if (file->rpos < file->rend)
        return *((file->rpos));
    else
    {
        ssize_t current_read = safe_read(file->fd, file->rbuf, file->bufsize);
        if (current_read == 0)
        {
            file->eof = 1;
            return EOF;
        }
        else if (current_read < 0)
        {
            file->errnum = errno;
            return EOF;
        }
        else
        {
            file->rpos = file->rbuf;
            file->rend = file->rbuf + current_read;
            return *((file->rpos));
        }
    }
}
ssize_t file_getdelim(FILE_t *file, int delim, char **line, size_t *n)
{
    assert(file != NULL);
    assert(line != NULL);
    assert(n != NULL);
    if (file->eof == 1)
        return EOF;
    size_t total_read = 0;
    while (file->eof != 1)
    {
        size_t available = file->rend - file->rpos;
        if (available > 0) // Internal buffer has readble bytes
        {
            for (size_t i = 0; i < available; i++)
            {
                if (*(file->rpos + i) == delim) //  Delimiter  found from current available internal buffer
                {
                    if (*line == NULL || *n == 0)
                    {
                        ssize_t bytes_to_copy = i + 1;
                        char *temp = malloc(bytes_to_copy + 1);
                        if (temp == NULL)
                        {
                            file->errnum = ENOMEM;
                            return EOF;
                        }
                        *n = bytes_to_copy + 1; // i + 1 gives total bytes including delim, +1 adds '\0'
                        *line = temp;
                        f_memcpy(*line, file->rpos, i + 1);
                    }
                    else
                    {
                        ssize_t bytes_to_copy = total_read + i + 1;
                        if (bytes_to_copy + 1 > *n) // total_read + i + 1 gives total bytes including delim, +1 adds '\0'
                        {
                            char *temp = realloc(*line, bytes_to_copy + 1);
                            if (temp == NULL)
                            {
                                file->errnum = ENOMEM;
                                return EOF;
                            }
                            *n = bytes_to_copy + 1;
                            *line = temp;
                        }
                        f_memcpy(*line + total_read, file->rpos, i + 1);
                    }
                    total_read += i + 1; // include the delim, because i starts for 0
                    file->rpos += i + 1;
                    (*line)[total_read] = '\0';
                    return total_read;
                }
            }
            // Delimiter not found from current available internal buffer
            if (*line == NULL || *n == 0)
            {

                char *temp = malloc(available);
                if (temp == NULL)
                {
                    file->errnum = ENOMEM;
                    return EOF;
                }
                *n = available;
                *line = temp;
                f_memcpy(*line, file->rpos, available);
            }
            else
            {
                if (total_read + available > *n)
                {
                    char *temp = realloc(*line, total_read + available);
                    if (temp == NULL)
                    {
                        file->errnum = ENOMEM;
                        return EOF;
                    }
                    *n = total_read + available;
                    *line = temp;
                }
                f_memcpy(*line + total_read, file->rpos, available);
            }
            total_read += available;
            file->rpos += available;
        }
        else // Internal buffer does not have readble bytes
        {
            ssize_t current_read = safe_read(file->fd, file->rbuf, file->bufsize);
            if (current_read <= 0) // EOF or Failure During Refill
            {
                if (current_read < 0)
                {
                    file->errnum = errno;
                }
                else
                {
                    file->eof = 1;
                }

                if (total_read > 0)
                {
                    if (total_read + 1 > *n)
                    {
                        char *temp = realloc(*line, total_read + 1);
                        if (temp == NULL)
                        {
                            file->errnum = ENOMEM;
                            return EOF;
                        }
                        *n = total_read + 1;
                        *line = temp;
                    }
                    (*line)[total_read] = '\0';
                    if (file->eof == 1)
                    {
                        return total_read;
                    }
                }
                return EOF;
            }
            else // Refill Success
            {
                file->rpos = file->rbuf;
                file->rend = file->rbuf + current_read;
            }
        }
    }
}