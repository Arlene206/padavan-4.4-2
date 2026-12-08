#ifndef USB_MODESWITCH_ARGUMENT_POLICY_H
#define USB_MODESWITCH_ARGUMENT_POLICY_H

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

/*
 * Copy command-line protocol messages without allowing a full-capacity
 * argument to leave the fixed-size destination unterminated.
 *
 * A rejected value leaves the destination untouched.
 */
static int
usb_modeswitch_copy_message_argument(char *destination,
                                     size_t destination_size,
                                     const char *source)
{
    size_t length;

    if (destination == NULL || destination_size == 0 || source == NULL)
        return -1;

    length = strlen(source);
    if (length >= destination_size)
        return -1;

    memcpy(destination, source, length + 1);
    return 0;
}

/*
 * Copy one -f embedded configuration line into the fixed parser buffer.
 * Reject rather than truncate a line that cannot retain its NUL terminator.
 */
static int
usb_modeswitch_copy_config_line(char *destination, size_t destination_size,
                                const char *source)
{
    size_t length;

    if (destination == NULL || destination_size == 0 || source == NULL)
        return -1;
    length = strlen(source);
    if (length >= destination_size)
        return -1;
    memcpy(destination, source, length + 1);
    return 0;
}

/*
 * Read one complete configuration line. Return 1 for a line, 0 for EOF,
 * -1 for invalid input/I/O failure, and -2 for an overlong line. When a line
 * is too long, consume its remainder so it cannot be parsed as a separate key.
 */
static int
usb_modeswitch_read_config_line(FILE *stream, char *destination,
                                size_t destination_size)
{
    size_t length;
    int next;

    if (stream == NULL || destination == NULL || destination_size < 2 ||
        destination_size > (size_t)INT_MAX)
        return -1;

    if (fgets(destination, (int)destination_size, stream) == NULL)
        return ferror(stream) ? -1 : 0;

    length = strlen(destination);
    if (length == destination_size - 1 && destination[length - 1] != '\n') {
        next = fgetc(stream);
        if (next == '\r')
            next = fgetc(stream);

        if (next != EOF && next != '\n') {
            do {
                next = fgetc(stream);
            } while (next != EOF && next != '\n');
            return ferror(stream) ? -1 : -2;
        }
        if (next == EOF && ferror(stream))
            return -1;
    }

    return 1;
}

#endif
