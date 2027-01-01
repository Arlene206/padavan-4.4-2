#ifndef MTD_PARSE_SIZE_POLICY_H
#define MTD_PARSE_SIZE_POLICY_H

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>

/* Parse strtoul's base-0 syntax, but reject negatives and trailing junk. */
static int
mtd_parse_unsigned_long(const char *text, unsigned long *value)
{
    const char *first;
    char *end;
    unsigned long parsed;

    if (!text || !value) {
        errno = EINVAL;
        return -1;
    }
    first = text;
    while (*first == ' ' || *first == '\t' || *first == '\n' ||
           *first == '\r' || *first == '\f' || *first == '\v')
        ++first;
    if (*first == '-') {
        errno = EINVAL;
        return -1;
    }

    errno = 0;
    parsed = strtoul(text, &end, 0);
    if (end == text || *end != '\0') {
        errno = EINVAL;
        return -1;
    }
    if (errno != 0)
        return -1;

    *value = parsed;
    return 0;
}

/* Reject values that cannot be represented by the target's size_t. */
static int
mtd_parse_size(const char *text, size_t *value)
{
    unsigned long parsed;

    if (!value || mtd_parse_unsigned_long(text, &parsed) < 0)
        return -1;
    if ((unsigned long)(size_t)parsed != parsed) {
        errno = ERANGE;
        return -1;
    }
    *value = (size_t)parsed;
    return 0;
}

/* -s stores into an int and must not silently truncate large inputs. */
static int
mtd_parse_nonnegative_int(const char *text, int *value)
{
    size_t parsed;

    if (!value || mtd_parse_size(text, &parsed) < 0)
        return -1;
    if (parsed > (size_t)INT_MAX) {
        errno = ERANGE;
        return -1;
    }
    *value = (int)parsed;
    return 0;
}

#endif
