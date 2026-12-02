#ifndef MTD_FIXUP_POLICY_H
#define MTD_FIXUP_POLICY_H

#include <errno.h>

/* Target-specific MTD fixups use 0/nonnegative for success and -1 for error. */
static int
mtd_fixup_status(int status)
{
    if (status < 0) {
        if (errno == 0)
            errno = EIO;
        return -1;
    }
    return 0;
}

#endif
