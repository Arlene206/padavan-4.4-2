#ifndef MTD_GEOMETRY_POLICY_H
#define MTD_GEOMETRY_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stdint.h>

/* The mtd writer stores geometry in signed int globals; reject truncation. */
static int
mtd_geometry_to_int(uint32_t size, uint32_t erase_size, uint32_t write_size,
                    int *size_out, int *erase_out, int *write_out)
{
    if (!size_out || !erase_out || !write_out || size == 0 ||
        erase_size == 0) {
        errno = EINVAL;
        return -1;
    }
    if (size > (uint32_t)INT_MAX || erase_size > (uint32_t)INT_MAX ||
        write_size > (uint32_t)INT_MAX) {
        errno = EOVERFLOW;
        return -1;
    }
    if (size % erase_size != 0) {
        errno = EINVAL;
        return -1;
    }
    *size_out = (int)size;
    *erase_out = (int)erase_size;
    *write_out = (int)write_size;
    return 0;
}

/* A single image stream can only roll across equal erase block sizes. */
static int
mtd_geometry_compatible(int expected_erase_size, int actual_erase_size)
{
    if (expected_erase_size <= 0 || actual_erase_size <= 0 ||
        expected_erase_size != actual_erase_size) {
        errno = EINVAL;
        return -1;
    }
    return 0;
}

#endif
