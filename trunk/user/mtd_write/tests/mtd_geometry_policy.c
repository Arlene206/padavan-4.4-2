#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include "../src/mtd_geometry_policy.h"

static int fail(const char *message)
{
    fprintf(stderr, "MTD geometry validation regression: FAIL: %s\n", message);
    return 1;
}

int main(void)
{
    int size = 0, erase = 0, write = 0;
    int status;

    errno = 0;
    status = mtd_geometry_to_int(0x100000, 0x10000, 0x800,
                                 &size, &erase, &write);
    if (status != 0 || size != 0x100000 || erase != 0x10000 || write != 0x800)
        return fail("valid MTD geometry was not preserved");

    errno = 0;
    if (mtd_geometry_to_int(0, 0x1000, 1, &size, &erase, &write) != -1 ||
        errno != EINVAL)
        return fail("zero device size was accepted");

    errno = 0;
    if (mtd_geometry_to_int(0x1000, 0, 1, &size, &erase, &write) != -1 ||
        errno != EINVAL)
        return fail("zero erase size was accepted");

    errno = 0;
    if (mtd_geometry_to_int((uint32_t)INT_MAX + 1U, 0x1000, 1,
                            &size, &erase, &write) != -1 || errno != EOVERFLOW)
        return fail("device size overflowed the signed globals");

    errno = 0;
    if (mtd_geometry_to_int(0x10000, (uint32_t)INT_MAX + 1U, 1,
                            &size, &erase, &write) != -1 || errno != EOVERFLOW)
        return fail("erase size overflowed the signed globals");

    errno = 0;
    if (mtd_geometry_to_int(0x10000, 0x1000,
                            (uint32_t)INT_MAX + 1U,
                            &size, &erase, &write) != -1 || errno != EOVERFLOW)
        return fail("write size overflowed the signed globals");

    errno = 0;
    if (mtd_geometry_to_int(1, 1, 1, NULL, &erase, &write) != -1 ||
        errno != EINVAL)
        return fail("missing geometry output pointer was accepted");

    errno = 0;
    if (mtd_geometry_to_int(0x10001, 0x1000, 1,
                            &size, &erase, &write) != -1 || errno != EINVAL)
        return fail("partition size not aligned to erase size was accepted");

    errno = 0;
    if (mtd_geometry_compatible(0x1000, 0x1000) != 0)
        return fail("matching partition erase geometry was rejected");

    errno = 0;
    if (mtd_geometry_compatible(0x1000, 0x2000) != -1 || errno != EINVAL)
        return fail("mixed erase geometries were accepted for one image stream");

    errno = 0;
    if (mtd_geometry_compatible(0, 0x1000) != -1 || errno != EINVAL)
        return fail("missing reference erase geometry was accepted");

    puts("MTD geometry validation regression: PASS");
    return 0;
}
