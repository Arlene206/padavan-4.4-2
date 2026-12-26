#ifndef PPTP_PHONE_POLICY_H
#define PPTP_PHONE_POLICY_H

#include <stddef.h>
#include <string.h>

/*
 * phone_num is a 64-octet wire field including its NUL terminator. Clamp the
 * size_t source length before converting it to the 16-bit phone_len field.
 * Clear the entire field so a post-hook call cannot leak stale stack bytes.
 */
static inline size_t
pptp_phone_number_copy(unsigned char *destination, size_t capacity,
                       const char *phone_number)
{
    size_t length;

    if (destination == NULL || phone_number == NULL || capacity == 0)
        return 0;

    memset(destination, 0, capacity);
    length = strlen(phone_number);
    if (length >= capacity)
        length = capacity - 1;

    if (length != 0)
        memcpy(destination, phone_number, length);
    destination[length] = '\0';

    return length;
}

#endif /* PPTP_PHONE_POLICY_H */
