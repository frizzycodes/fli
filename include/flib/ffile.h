#ifndef FFILE_H
#define FFILE_H

#include <sys/types.h>

typedef struct FILE_t FILE_t;

/*
 * Open a file and create a buffered FILE_t stream.
 *
 * @param path Path to the file.
 * @param flags Flags passed to open().
 *        If O_CREAT is specified, an additional mode_t argument is required.
 *
 * @return Pointer to a new FILE_t on success, or NULL on failure.
 */
FILE_t *file_open(const char *path, int flags, ...);

/*
 * Flush any buffered output and close the stream.
 *
 * Releases all resources associated with the stream.
 *
 * @param file Stream to close.
 *
 * @return 0 on success, or -1 on error.
 */
int file_close(FILE_t *file);

/*
 * Flush any buffered output to the underlying file descriptor.
 *
 * @param file Stream to flush.
 *
 * @return 0 on success, or -1 on error.
 */
int file_flush(FILE_t *file);

/*
 * Read up to n bytes from the stream into its internal buffer.
 *
 * @param file Stream to read from.
 * @param n Maximum number of bytes to read.
 *
 * @return Number of bytes read, 0 on end-of-file, or -1 on error.
 */
ssize_t file_read(FILE_t *file, void *buf, size_t n);

/*
 * Refill the stream's internal read buffer from its file descriptor.
 *
 * This function reads data into the FILE_t object's internal buffer,
 * making it available to higher-level operations such as file_getc(),
 * file_peek(), and file_getline().
 *
 * @param file Stream whose internal buffer should be replenished.
 * @param n Maximum number of bytes to read into the internal buffer.
 *
 * @return Number of bytes placed into the internal buffer,
 *         0 on end-of-file, or -1 on error.
 */
ssize_t file_write(FILE_t *file, const void *buf, size_t n);

/*
 * Return the next character without removing it from the stream.
 *
 * @param file Stream to examine.
 *
 * @return Next character, or EOF on end-of-file or error.
 */
int file_peek(FILE_t *file);

/*
 * Read and return the next character from the stream.
 *
 * @param file Stream to read from.
 *
 * @return Next character, or EOF on end-of-file or error.
 */
int file_getc(FILE_t *file);
// ToDo doc file_getdelim
ssize_t file_getdelim(FILE_t *file, int delim, char **line, size_t *n);

#endif