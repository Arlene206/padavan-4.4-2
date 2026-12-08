#ifndef COMGT_TOKEN_POLICY_H
#define COMGT_TOKEN_POLICY_H

#include <errno.h>
#include <stddef.h>

/* Append one token byte while preserving a terminating NUL. */
static int
comgt_token_append(char *token, size_t capacity, size_t *used,
                   unsigned char value)
{
    if (token == NULL || used == NULL || capacity == 0) {
        errno = EINVAL;
        return -1;
    }
    if (*used >= capacity - 1) {
        errno = EOVERFLOW;
        return -1;
    }

    token[*used] = (char)value;
    ++*used;
    token[*used] = '\0';
    return 0;
}

#endif /* COMGT_TOKEN_POLICY_H */
