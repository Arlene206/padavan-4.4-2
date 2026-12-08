#ifndef LPD_READ_LENGTH_POLICY_H
#define LPD_READ_LENGTH_POLICY_H
#include <errno.h>
#include <stddef.h>

/* Decode the two-byte little-endian length of an ASUS LPT READ command. */
static int lpd_decode_read_length(const unsigned char *parameters,
                                  size_t parameter_length,
                                  unsigned int *length)
{
    if (parameters == NULL || length == NULL || parameter_length != 2U) {
        errno = EINVAL;
        return -1;
    }
    *length = ((unsigned int)parameters[1] << 8) |
              (unsigned int)parameters[0];
    return 0;
}
#endif
