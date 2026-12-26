#ifndef RC_INTEGER_PARSE_POLICY_H
#define RC_INTEGER_PARSE_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stdlib.h>

/*
 * Preserve atoi() decimal-prefix semantics without undefined behavior when
 * the result is outside int. Used for NVRAM selectors and rc command args.
 */
static inline int
rc_atoi_checked(const char *text, int *value)
{
    long parsed;

    if (text == NULL || value == NULL) {
        errno = EINVAL;
        return -1;
    }

    errno = 0;
    parsed = strtol(text, NULL, 10);
    if (errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX) {
        errno = ERANGE;
        return -1;
    }

    *value = (int)parsed;
    return 0;
}

#endif /* RC_INTEGER_PARSE_POLICY_H */
