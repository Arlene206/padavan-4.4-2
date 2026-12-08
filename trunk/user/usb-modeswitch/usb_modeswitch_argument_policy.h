#ifndef USB_MODESWITCH_ARGUMENT_POLICY_H
#define USB_MODESWITCH_ARGUMENT_POLICY_H

#include <stddef.h>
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

#endif
