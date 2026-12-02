#ifndef MTD_IMAGE_READ_H
#define MTD_IMAGE_READ_H

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>

typedef ssize_t (*mtd_image_read_fn)(int, void *, size_t);

/* Return 1 for a complete/padded block, 0 for EOF, and -1 for read failure. */
static int
mtd_image_read_block(mtd_image_read_fn read_image, int image_fd,
                     char *buffer, size_t block_size, size_t *buffer_length)
{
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
            if (errno == EINTR || errno == EAGAIN)
                continue;
            return -1;
        }
        if (bytes_read == 0)
            break;
        if ((size_t)bytes_read > remaining) {
            errno = EIO;
            return -1;
        }
        *buffer_length += (size_t)bytes_read;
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
