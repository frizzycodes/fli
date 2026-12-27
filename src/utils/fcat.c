#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <sys/uio.h>
#include <string.h>

#ifndef BUF_SIZE
#define BUF_SIZE 4096
#endif

int main(int argc, char *argv[])
{

    if (argc < 2)
    {
        char *msg = "Usage: fcat [FILE]\n";
        write(STDERR_FILENO, msg, strlen(msg));
        return 1;
    }
    char buffer[BUF_SIZE];
    int rc = 0;
    for (int n = 1; n < argc; n++)
    {
        int fd = open(argv[n], O_RDONLY);
        if (fd < 0)
        {
            perror("open");
            rc = 1;
            continue;
        }

        while (1)
        {
            ssize_t total_read = read(fd, buffer, BUF_SIZE);
            if (total_read < 0)
            {
                if (errno == EINTR)
                    continue;
                perror("read");
                rc = 1;
                break;
            }
            if (total_read == 0)
                break;

            ssize_t total_written = 0;
            while (total_written < total_read)
            {
                ssize_t written = write(STDOUT_FILENO, buffer + total_written, total_read - total_written);
                if (written < 0)
                {
                    if (errno == EINTR)
                        continue;
                    perror("write");
                    close(fd);
                    return 1;
                }
                total_written += written;
            }
        }
        close(fd);
    }
    return rc;
}