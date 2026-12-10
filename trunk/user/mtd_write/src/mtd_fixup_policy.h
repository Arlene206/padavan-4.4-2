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

/*
 * JFFS2 append uses the same target-specific TRX repair callback as the
 * normal image writer. Preserve its result instead of reporting a successful
 * flash after a failed header repair.
 */
typedef int (*mtd_jffs2_trx_fixup_fn)(int fd, const char *name);

static int
mtd_jffs2_trx_fixup_status(mtd_jffs2_trx_fixup_fn callback,
                           int fd, const char *name)
{
    if (callback == 0)
        return 0;
    return mtd_fixup_status(callback(fd, name));
}

#endif
