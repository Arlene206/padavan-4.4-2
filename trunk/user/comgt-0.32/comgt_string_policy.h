#ifndef COMGT_STRING_POLICY_H
#define COMGT_STRING_POLICY_H

#include <errno.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

static size_t
comgt_string_used(const char *buffer, size_t capacity)
{
    size_t used = 0;

    while (used < capacity && buffer[used] != '\0')
        ++used;
    return used;
}

/* Append an exact byte span; memmove also permits a suffix inside buffer. */
static int
comgt_string_append_n(char *buffer, size_t capacity,
                      const char *suffix, size_t suffix_length)
{
    size_t used;

    if (buffer == NULL || suffix == NULL || capacity == 0) {
        errno = EINVAL;
        return -1;
    }

    used = comgt_string_used(buffer, capacity);
    if (used == capacity) {
        errno = EINVAL;
        return -1;
    }
    if (suffix_length > capacity - used - 1) {
        errno = EOVERFLOW;
        return -1;
    }

    if (suffix_length != 0)
        memmove(buffer + used, suffix, suffix_length);
    buffer[used + suffix_length] = '\0';
    return 0;
}

static int
comgt_string_append(char *buffer, size_t capacity, const char *suffix)
{
    if (suffix == NULL) {
        errno = EINVAL;
        return -1;
    }
    return comgt_string_append_n(buffer, capacity, suffix, strlen(suffix));
}

static int
comgt_string_append_char(char *buffer, size_t capacity, unsigned char value)
{
    char byte = (char)value;

    return comgt_string_append_n(buffer, capacity, &byte, 1);
}

static int
comgt_string_copy(char *buffer, size_t capacity, const char *source)
{
    size_t length;

    if (buffer == NULL || source == NULL || capacity == 0) {
        errno = EINVAL;
        return -1;
    }

    length = strlen(source);
    if (length >= capacity) {
        buffer[0] = '\0';
        errno = EOVERFLOW;
        return -1;
    }

    memmove(buffer, source, length + 1);
    return 0;
}

static int
comgt_string_appendf(char *buffer, size_t capacity, const char *format, ...)
{
    size_t used;
    size_t available;
    va_list arguments;
    int written;

    if (buffer == NULL || format == NULL || capacity == 0) {
        errno = EINVAL;
        return -1;
    }

    used = comgt_string_used(buffer, capacity);
    if (used == capacity) {
        errno = EINVAL;
        return -1;
    }
    available = capacity - used;

    va_start(arguments, format);
    written = vsnprintf(buffer + used, available, format, arguments);
    va_end(arguments);

    if (written < 0) {
        buffer[used] = '\0';
        errno = EIO;
        return -1;
    }
    if ((size_t)written >= available) {
        buffer[used] = '\0';
        errno = EOVERFLOW;
        return -1;
    }
    return 0;
}

#endif /* COMGT_STRING_POLICY_H */
