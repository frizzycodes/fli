#include <unistd.h>
#include <fcntl.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/uio.h>

#ifndef BUF_SIZE
#define BUF_SIZE 4096
#endif

int main(int argc, char *argv[])
{
    char *msg;
    int rc = 0;
    if (argc < 2)
    {
        msg = "fcp: missing file operand\n";
        write(STDERR_FILENO, msg, strlen(msg));
        return 1;
    }
    if (argc < 3)
    {
        msg = "fcp: missing destination operand\n";
        write(STDERR_FILENO, msg, strlen(msg));
        return 1;
    }
    if (argc > 3)
    {
        msg = "Usage: fcp <source> <destination>\n";
        write(STDERR_FILENO, msg, strlen(msg));
        return 1;
    }
    struct stat stat1, stat2;
    if (stat(argv[1], &stat1) == -1)
    {
        perror("stat");
        return 1;
    }
    int dest_exists = (stat(argv[2], &stat2) == 0);
    if (dest_exists && stat1.st_ino == stat2.st_ino && stat1.st_dev == stat2.st_dev)
    {
        struct iovec iov[5];
        iov[0].iov_base = "fcp: '";
        iov[0].iov_len = 6;
        iov[1].iov_base = argv[1];
        iov[1].iov_len = strlen(argv[1]);
        iov[2].iov_base = "' and '";
        iov[2].iov_len = 7;
        iov[3].iov_base = argv[2];
        iov[3].iov_len = strlen(argv[2]);
        iov[4].iov_base = "' are the same file\n";
        iov[4].iov_len = 20;

        if (writev(STDERR_FILENO, iov, 5) < 0)
        {
            perror("writev");
        }
        return 1;
    }
    int src = open(argv[1], O_RDONLY);
    if (src < 0)
    {
        perror("open");
        return 1;
    }
    int dest = open(argv[2], O_CREAT | O_WRONLY | O_TRUNC, stat1.st_mode & 07777);
    if (dest < 0)
    {
        perror("open");
        close(src);
        return 1;
    }
    char buffer[BUF_SIZE];
    while (1)
    {
        ssize_t total_read = read(src, buffer, BUF_SIZE);
        if (total_read < 0)
        {
            if (errno == EINTR)
                continue;
            perror("read");
            rc = 1;
            goto cleanup;
        }
        if (total_read == 0)
            break;
        ssize_t total_written = 0;
        while (total_written < total_read)
        {
            ssize_t written = write(dest, buffer + total_written, total_read - total_written);
            if (written < 0)
            {
                if (errno == EINTR)
                    continue;

                perror("write");
                rc = 1;
                goto cleanup;
            }
            total_written += written;
        }
    }
cleanup:
    close(src);
    close(dest);
    return rc;
}