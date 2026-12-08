#ifndef MTD_STRDUP_POLICY_H
#define MTD_STRDUP_POLICY_H

#include <errno.h>

typedef char *(*mtd_strdup_fn)(const char *);

/* Normalize allocation failure before callers use a duplicated device list. */
static int
mtd_strdup_checked(mtd_strdup_fn duplicate, const char *source, char **copy)
{
    if (!duplicate || !source || !copy) {
        errno = EINVAL;
        return -1;
    }

    *copy = NULL;
    errno = 0;
    *copy = duplicate(source);
    if (!*copy) {
        if (errno == 0)
            errno = ENOMEM;
        return -1;
    }

    return 0;
}

#endif
