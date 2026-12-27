#ifndef FFIO_H
#define FFIO_H

#include <sys/types.h>

/*
 * Write exactly n bytes to a file descriptor unless an error occurs. (No Partial writes)
 *
 * Automatically retries interrupted writes (EINTR).
 *
 * @param fd File descriptor.
 * @param buffer Source buffer.
 * @param n Number of bytes to write.
 *
 * @return Number of bytes written, or -1 on error.
 */
ssize_t safe_write(int fd, const void *buffer, size_t n);

/*
 * Read up to n bytes from a file descriptor into a caller-provided buffer. (No Partial reads)
 *
 * Automatically retries interrupted reads (EINTR). Stops early if
 * end-of-file is reached.
 *
 * @param fd File descriptor to read from.
 * @param buf Destination buffer.
 * @param n Maximum number of bytes to read.
 *
 * @return Number of bytes read, 0 on end-of-file, or -1 on error.
 */
ssize_t safe_read(int fd, void *buf, size_t n);
#endif