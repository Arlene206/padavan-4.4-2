#ifndef LPRNG_MD5_FILE_READ_POLICY_H
#define LPRNG_MD5_FILE_READ_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <sys/types.h>

#define LPRNG_MD5_FILE_MAX_EINTR_RETRIES 8U
#define LPRNG_MD5_FILE_READ_BUFFER_SIZE 4096U

typedef ssize_t (*lprng_md5_file_read_callback)(int fd, void *buffer,
                                                size_t length, void *context);
typedef void (*lprng_md5_file_update_callback)(void *digest_context,
                                                const void *buffer,
                                                size_t length);

/*
 * Feed a complete file into a digest. An interrupted read is retried only a
 * bounded number of times; positive progress resets the consecutive-EINTR
 * budget. EOF is the only successful termination. In particular, an I/O
 * error must never be mistaken for a complete (shorter) file.
 */
static inline int
lprng_md5_file_read_update(int fd, void *digest_context,
                           lprng_md5_file_read_callback read_file,
                           lprng_md5_file_update_callback update_digest,
                           void *context)
{
    char buffer[LPRNG_MD5_FILE_READ_BUFFER_SIZE];
    unsigned int interruptions = 0;
    ssize_t count;

    if (fd < 0 || !digest_context || !read_file || !update_digest) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        count = read_file(fd, buffer, sizeof(buffer), context);
        if (count > 0) {
            if ((size_t)count > sizeof(buffer)) {
                errno = EIO;
                return -1;
            }
            update_digest(digest_context, buffer, (size_t)count);
            interruptions = 0;
            continue;
        }
        if (count == 0)
            return 0;

        if (errno == EINTR &&
            interruptions < LPRNG_MD5_FILE_MAX_EINTR_RETRIES) {
            ++interruptions;
            continue;
        }
        return -1;
    }
}

#endif /* LPRNG_MD5_FILE_READ_POLICY_H */
