#ifndef USB_MODESWITCH_ARGUMENT_POLICY_H
#define USB_MODESWITCH_ARGUMENT_POLICY_H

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
 * -1 for invalid input/I/O failure, -2 for an overlong line, and -3 for an
 * embedded NUL byte. Always consume the full physical line before returning
 * an input error so a suffix cannot be reinterpreted as another setting.
 *
 * Count bytes as they are read rather than using strlen(): fgets() can store
 * embedded NUL bytes, which would otherwise hide the remainder of the line.
 * A carriage return is discarded only when it is part of a CRLF terminator.
 */
static int
usb_modeswitch_read_config_line(FILE *stream, char *destination,
                                size_t destination_size)
{
    size_t length = 0;
    int next;
    int saw_input = 0;
    int pending_cr = 0;
    int overlong = 0;
    int embedded_nul = 0;

    if (stream == NULL || destination == NULL || destination_size < 2)
        return -1;

    destination[0] = '\0';
    for (;;) {
        next = fgetc(stream);
        if (next == EOF) {
            if (ferror(stream)) {
                destination[0] = '\0';
                return -1;
            }
            if (!saw_input)
                return 0;
            if (pending_cr) {
                if (length < destination_size - 1)
                    destination[length++] = '\r';
                else
                    overlong = 1;
            }
            break;
        }

        saw_input = 1;
        if (next == '\n')
            break;

        if (pending_cr) {
            if (length < destination_size - 1)
                destination[length++] = '\r';
            else
                overlong = 1;
            pending_cr = 0;
        }

        if (next == '\r') {
            pending_cr = 1;
            continue;
        }
        if (next == '\0') {
            embedded_nul = 1;
            continue;
        }

        if (length < destination_size - 1)
            destination[length++] = (char)next;
        else
            overlong = 1;
    }

    if (overlong || embedded_nul) {
        destination[0] = '\0';
        return overlong ? -2 : -3;
    }

    destination[length] = '\0';
    return 1;
}

#endif
