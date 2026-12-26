#ifndef MTD_IMAGE_READ_H
#define MTD_IMAGE_READ_H

#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include "mtd_io_retry_policy.h"

typedef ssize_t (*mtd_image_read_fn)(int, void *, size_t);
typedef int (*mtd_image_fstat_fn)(int, struct stat *);
typedef int (*mtd_image_close_fn)(int);

/*
 * Input image paths must not block on FIFOs or other special files. Open
 * nonblocking, then pin the accepted descriptor to a regular file before
 * handing it to the image reader. Cleanup must not replace the primary error.
 */
static int
mtd_image_open_regular_file(mtd_io_open_fn open_image,
                            mtd_image_fstat_fn fstat_image,
                            mtd_image_close_fn close_image,
                            const char *filename)
{
    struct stat status;
    int fd;
    int saved_errno;

    if (!fstat_image || !close_image || !filename || !*filename) {
        errno = EINVAL;
        return -1;
    }

    fd = mtd_io_open_with_retry(open_image, filename,
                                O_RDONLY | O_NONBLOCK);
    if (fd < 0)
        return -1;

    if (fstat_image(fd, &status) < 0) {
        saved_errno = errno ? errno : EIO;
        (void)close_image(fd);
        errno = saved_errno;
        return -1;
    }
    if (!S_ISREG(status.st_mode)) {
        saved_errno = EINVAL;
        (void)close_image(fd);
        errno = saved_errno;
        return -1;
    }
    return fd;
}

/*
 * Read a fixed-size prefix without padding it. Return 1 when complete, 0
 * on clean EOF before length bytes, and -1 on a hard input error.
 */
static int
mtd_image_read_exact_prefix(mtd_image_read_fn read_image, int image_fd,
                            char *buffer, size_t length,
                            size_t *buffer_length)
{
    unsigned int interruptions = 0;

    if (!read_image || !buffer || !buffer_length ||
        *buffer_length > length) {
        errno = EINVAL;
        return -1;
    }

    while (*buffer_length < length) {
        size_t remaining = length - *buffer_length;
        ssize_t bytes_read = read_image(image_fd,
                                        buffer + *buffer_length,
                                        remaining);

        if (bytes_read < 0) {
            if (mtd_io_should_retry(&interruptions, 1))
                continue;
            if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (bytes_read == 0)
            return 0;
        if ((size_t)bytes_read > remaining) {
            errno = EIO;
            return -1;
        }
        *buffer_length += (size_t)bytes_read;
        mtd_io_retry_progress(&interruptions);
    }
    return 1;
}

/* Return 1 for a complete/padded block, 0 for EOF, and -1 for read failure. */
static int
mtd_image_read_block(mtd_image_read_fn read_image, int image_fd,
                     char *buffer, size_t block_size, size_t *buffer_length)
{
    unsigned int interruptions = 0;

    if (!read_image || !buffer || !buffer_length ||
        *buffer_length > block_size) {
        errno = EINVAL;
        return -1;
    }

    while (*buffer_length < block_size) {
        size_t remaining = block_size - *buffer_length;
        ssize_t bytes_read = read_image(image_fd,
                                        buffer + *buffer_length,
                                        remaining);

        if (bytes_read < 0) {
            if (mtd_io_should_retry(&interruptions, 1))
                continue;
            if (errno == 0)
                errno = EIO;
            return -1;
        }
        if (bytes_read == 0)
            break;
        if ((size_t)bytes_read > remaining) {
            errno = EIO;
            return -1;
        }
        *buffer_length += (size_t)bytes_read;
        mtd_io_retry_progress(&interruptions);
    }

    if (*buffer_length == 0)
        return 0;

    if (*buffer_length < block_size) {
        memset(buffer + *buffer_length, 0xff,
               block_size - *buffer_length);
        *buffer_length = block_size;
    }

    return 1;
}

#endif
