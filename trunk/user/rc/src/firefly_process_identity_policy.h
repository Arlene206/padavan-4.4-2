#ifndef FIREFLY_PROCESS_IDENTITY_POLICY_H
#define FIREFLY_PROCESS_IDENTITY_POLICY_H

#include <errno.h>
#include <sys/stat.h>

/* Match the underlying regular executable inode, not caller-controlled comm/argv. */
static inline int
firefly_process_executable_identity_matches(const struct stat *expected,
                                            const struct stat *actual)
{
    if (!expected || !actual) {
        errno = EINVAL;
        return -1;
    }
    if (!S_ISREG(expected->st_mode) || !S_ISREG(actual->st_mode)) {
        errno = EPROTO;
        return -1;
    }
    if (expected->st_dev != actual->st_dev ||
        expected->st_ino != actual->st_ino) {
        errno = ESTALE;
        return 0;
    }
    return 1;
}

#endif
