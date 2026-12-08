#ifndef COMGT_INTEGER_POLICY_H
#define COMGT_INTEGER_POLICY_H

#include <errno.h>
#include <stdlib.h>

/*
 * Parse the decimal prefix with atol-compatible syntax, but detect range
 * errors before converting into COMGT's unsigned-long expression value.
 * In particular, strtol() reports ERANGE instead of leaving atol()'s
 * out-of-range behavior undefined. A valid negative long is converted to
 * unsigned long exactly as the old assignment to p did.
 */
static int
comgt_atol_parse(const char *text, unsigned long *value)
{
    long parsed;

    if (text == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }

    errno = 0;
    parsed = strtol(text, NULL, 10);
    if (errno == ERANGE)
        return -1;

    *value = (unsigned long)parsed;
    return 0;
}

#endif /* COMGT_INTEGER_POLICY_H */
