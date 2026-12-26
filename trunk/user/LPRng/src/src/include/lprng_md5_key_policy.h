#ifndef LPRNG_MD5_KEY_POLICY_H
#define LPRNG_MD5_KEY_POLICY_H

#include <errno.h>
#include <stddef.h>

/* Copy a complete key string, always reserving room for the terminating NUL. */
static inline int
lprng_md5_key_copy(char *destination, size_t destination_size,
                   const char *source, size_t *copied)
{
    size_t length = 0;

    if (copied)
        *copied = 0;
    if (!destination || !source || destination_size == 0) {
        errno = EINVAL;
        return -1;
    }

    while (length < destination_size - 1 && source[length]) {
        destination[length] = source[length];
        ++length;
    }
    if (source[length]) {
        destination[0] = '\0';
        errno = EOVERFLOW;
        return -1;
    }

    destination[length] = '\0';
    if (copied)
        *copied = length;
    return 0;
}

#endif /* LPRNG_MD5_KEY_POLICY_H */
