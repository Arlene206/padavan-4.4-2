#include <errno.h>
#include <stdio.h>
#include "mtd_write_offset_policy.h"

static int fail(const char *message)
{
    fprintf(stderr, "MTD partition-offset mapping regression: FAIL: %s\n", message);
    return 1;
}

int main(void)
{
    size_t remaining = 0, physical = 0;

    if (mtd_write_offset_window(0x40000, 0x10000, 0x10000, 1,
                                &remaining) != 0 || remaining != 0x30000)
        return fail("aligned offset did not produce remaining partition capacity");
    if (mtd_write_physical_offset(0x40000, 0x10000, 0x20000,
                                  &physical) != 0 || physical != 0x30000)
        return fail("relative erase offset was not translated to the physical MTD offset");
    if (mtd_write_physical_offset(0x40000, 0x10000, 0,
                                  &physical) != 0 || physical != 0x10000)
        return fail("first erase block ignored the requested partition offset");

    errno = 0;
    if (mtd_write_offset_window(0x40000, 0x10001, 0x10000, 1,
                                &remaining) != -1 || errno != EINVAL)
        return fail("unaligned erase offset was accepted");
    if (mtd_write_offset_window(0x40000, 0x10001, 0x10000, 0,
                                &remaining) != 0 || remaining != 0x2ffff)
        return fail("no-erase mode rejected a valid byte offset");

    errno = 0;
    if (mtd_write_offset_window(0x40000, 0x40000, 0x10000, 0,
                                &remaining) != -1 || errno != EINVAL)
        return fail("offset exactly at partition end was accepted");
    errno = 0;
    if (mtd_write_offset_window(0x40000, 0x40001, 0x10000, 0,
                                &remaining) != -1 || errno != EINVAL)
        return fail("offset beyond partition end was accepted");
    errno = 0;
    if (mtd_write_offset_window(0x40000, 0, 0, 1, &remaining) != -1 ||
        errno != EINVAL)
        return fail("zero erase size was accepted");
    errno = 0;
    if (mtd_write_offset_window(0x40000, 0, 0x10000, 1, NULL) != -1 ||
        errno != EINVAL)
        return fail("missing capacity output was accepted");

    errno = 0;
    if (mtd_write_physical_offset(0x40000, 0x10000, 0x30000,
                                  &physical) != -1 || errno != EINVAL)
        return fail("physical offset at partition end was accepted");
    errno = 0;
    if (mtd_write_physical_offset(0x40000, 0x10000, 0x30001,
                                  &physical) != -1 || errno != EINVAL)
        return fail("physical offset beyond partition end was accepted");
    errno = 0;
    if (mtd_write_physical_offset(0x40000, 0, 0, NULL) != -1 || errno != EINVAL)
        return fail("missing physical-offset output was accepted");


    if (mtd_write_offset_has_capacity(0x30000, 0x10000, 0x10000,
                                      0x10000) != 0)
        return fail("exact-fit MTD write window was rejected");
    errno = 0;
    if (mtd_write_offset_has_capacity(0x30000, 0x10000, 0x10000,
                                      0x10001) != -1 || errno != ENOSPC)
        return fail("write crossing the remaining partition boundary was accepted");
    errno = 0;
    if (mtd_write_offset_has_capacity(0x30000, 0x30001, 0, 1) != -1 ||
        errno != ENOSPC)
        return fail("written bytes beyond partition capacity were accepted");
    errno = 0;
    if (mtd_write_offset_has_capacity(0x30000, 0x10000, 0x20001, 0) != -1 ||
        errno != ENOSPC)
        return fail("bad-block skips beyond remaining capacity were accepted");
    errno = 0;
    if (mtd_write_offset_has_capacity(0x30000, 0x20000, 0x10000, 1) != -1 ||
        errno != ENOSPC)
        return fail("next block after skipped bad block exceeded capacity");
    {
        size_t maximum = (size_t)-1;
        if (mtd_write_offset_has_capacity(maximum, maximum - 1, 0, 1) != 0)
            return fail("non-overflowing exact-fit size_t boundary was rejected");
        errno = 0;
        if (mtd_write_offset_has_capacity(maximum, maximum - 1, 0, 2) != -1 ||
            errno != ENOSPC)
            return fail("size_t write-capacity overflow was accepted");
    }

    puts("MTD partition-offset mapping regression: PASS");
    return 0;
}
