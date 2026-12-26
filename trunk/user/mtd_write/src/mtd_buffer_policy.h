#ifndef MTD_BUFFER_POLICY_H
#define MTD_BUFFER_POLICY_H
#include <errno.h>
#include <stddef.h>
typedef void *(*mtd_buffer_realloc_fn)(void *, size_t);
/* Keep one reusable image buffer large enough for every target partition. */
static int
mtd_buffer_reserve(mtd_buffer_realloc_fn resize, char **buffer,
                   size_t *capacity, size_t required)
{
    void *replacement;

    if (!resize || !buffer || !capacity) {
        errno = EINVAL;
        return -1;
    }
    if (required <= *capacity)
        return 0;

    errno = 0;
    replacement = resize(*buffer, required);
    if (!replacement) {
        if (!errno)
            errno = ENOMEM;
        return -1;
    }

    *buffer = (char *)replacement;
    *capacity = required;
    return 0;
}
#endif
