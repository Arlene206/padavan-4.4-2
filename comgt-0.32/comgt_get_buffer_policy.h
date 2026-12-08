#ifndef COMGT_GET_BUFFER_POLICY_H
#define COMGT_GET_BUFFER_POLICY_H

#include <errno.h>
#include <stddef.h>

/* Append one modem byte without ever writing beyond the caller's buffer. */
static int comgt_get_buffer_append(char *buffer, size_t capacity,
                                   size_t *used, int *truncated,
                                   unsigned char value)
{
    if (buffer == NULL || used == NULL || truncated == NULL ||
        capacity == 0 || *used >= capacity) {
        errno = EINVAL;
        return -1;
    }

    if (*truncated)
        return 0;

    if (*used == capacity - 1) {
        buffer[*used] = '\0';
        *truncated = 1;
        return 0;
    }

    buffer[*used] = (char)value;
    ++(*used);
    buffer[*used] = '\0';
    return 1;
}

#endif /* COMGT_GET_BUFFER_POLICY_H */
