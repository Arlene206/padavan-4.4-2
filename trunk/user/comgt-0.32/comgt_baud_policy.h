#ifndef COMGT_BAUD_POLICY_H
#define COMGT_BAUD_POLICY_H

#include <errno.h>
#include <stddef.h>

/*
 * Parse the decimal baud-rate prefix without signed overflow.
 * The suffix (parity/data/stop bits) remains the caller's responsibility.
 * comgt supports no rate above 4,000,000 baud.
 */
static int
comgt_baud_parse(const char *token, int *baud, size_t *suffix_offset)
{
    size_t offset = 0;
    unsigned int value = 0;

    if (token == NULL || baud == NULL || suffix_offset == NULL) {
        errno = EINVAL;
        return -1;
    }

    while (token[offset] >= '0' && token[offset] <= '9') {
        unsigned int digit = (unsigned int)(token[offset] - '0');

        if (value > (4000000U - digit) / 10U) {
            errno = ERANGE;
            return -1;
        }
        value = value * 10U + digit;
        ++offset;
    }

    *baud = (int)value;
    *suffix_offset = offset;
    return 0;
}

#endif /* COMGT_BAUD_POLICY_H */
