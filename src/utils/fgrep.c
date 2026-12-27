#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <sys/uio.h>

#ifndef BUFFER_LEN
#define BUFFER_LEN 8192
#endif

typedef struct BUFFER
{
    char buffer[BUFFER_LEN];
    size_t len;
} FGREP_LINE_BUFFER;

ssize_t process_line(const char *path, FGREP_LINE_BUFFER *line_buffer, const char *pattern)
{
    if (strstr(line_buffer->buffer, pattern))
    {
        if (path)
        {
            struct iovec iov[3];
            iov[0].iov_base = (void *)path;
            iov[0].iov_len = strlen(path);
            iov[1].iov_base = ": ";
            iov[1].iov_len = sizeof(": ") - 1;
            iov[2].iov_base = line_buffer->buffer;
            iov[2].iov_len = line_buffer->len;
            return safe_writev(STDOUT_FILENO, iov, 3);
        }
        else
        {
            struct iovec iov[1];
            iov[0].iov_base = line_buffer->buffer;
            iov[0].iov_len = line_buffer->len;
            return safe_writev(STDOUT_FILENO, iov, 1);
        }
    }

    return 1;
}
int process_fd(const char *path, int fd, FGREP_LINE_BUFFER *line_buffer, const char *pattern)
{
    char read_buffer[BUFFER_LEN];
    line_buffer->len = 0;
    while (1)
    {
        ssize_t total_read = read(fd, read_buffer, BUFFER_LEN);
        if (total_read == 0)
        {
            if (line_buffer->len > 0)
            {
                if (line_buffer->len < BUFFER_LEN)
                    line_buffer->buffer[line_buffer->len++] = '\n';
                line_buffer->buffer[line_buffer->len] = '\0';
                if (process_line(path, line_buffer, pattern) < 0)
                {
                    return 0;
                }
            }
            break;
        }
        if (total_read < 0)
        {
            perror("read");
            return 0;
        }
        for (ssize_t i = 0; i < total_read; i++)
        {
            if (line_buffer->len >= BUFFER_LEN - 1)
            {
                write(STDERR_FILENO, "line too long\n", 14);
                return 0;
            }
            if (read_buffer[i] == '\n')
            {
                line_buffer->buffer[line_buffer->len++] = '\n';
                line_buffer->buffer[line_buffer->len] = '\0';
                if (process_line(path, line_buffer, pattern) < 0)
                {
                    return 0;
                }
                line_buffer->len = 0;
                continue;
            }
            line_buffer->buffer[line_buffer->len++] = read_buffer[i];
        }
    }
    return 1;
}

int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        write(STDERR_FILENO, "Usage: fgrep PATTERN [FILE]\n", sizeof("Usage: fgrep PATTERN [FILE]\n") - 1);
        return 1;
    }

    FGREP_LINE_BUFFER line_buffer;
    int rc = 0;
    if (argc == 2)
    {
        if (!process_fd(NULL, STDIN_FILENO, &line_buffer, argv[1]))
        {
            perror("fgrep");
            return 1;
        }
        return 0;
    }
    for (int i = 2; i < argc; i++)
    {
        int fd = open(argv[i], O_RDONLY);
        if (fd < 0)
        {
            perror(argv[i]);
            rc = 1;
            continue;
        }

        if (!process_fd(argv[i], fd, &line_buffer, argv[1]))
        {
            perror("fgrep");
            rc = 1;
        }
        close(fd);
    }
    return rc;
}
