#ifndef USB_MODESWITCH_DISPATCHER_ARGUMENT_POLICY_H
#define USB_MODESWITCH_DISPATCHER_ARGUMENT_POLICY_H

#include <stddef.h>
#include <string.h>

/*
 * Jim Tcl uses JIM_OK (0) for success and positive status codes for errors
 * and control-flow returns. Only the exact success code is acceptable here.
 */
static int
usb_modeswitch_dispatcher_eval_succeeded(int return_code, int success_code)
{
    return return_code == success_code;
}


/*
 * Append one argument as a Tcl list element encoded entirely with \\xHH
 * escapes. This preserves arbitrary non-NUL bytes without allowing braces,
 * quotes, substitutions, or command separators to change Tcl syntax.
 * On failure, neither the destination nor *used is modified.
 */
static int
usb_modeswitch_append_tcl_argument(char *buffer, size_t buffer_size,
                                   size_t *used, const char *argument)
{
    static const char hex_digits[] = "0123456789abcdef";
    size_t length;
    size_t available;
    size_t i;

    if (buffer == NULL || used == NULL || argument == NULL ||
        *used >= buffer_size || buffer[*used] != '\0')
        return -1;

    available = buffer_size - *used;
    if (available < 4U)
        return -1;

    length = strlen(argument);
    if (length > (available - 4U) / 4U)
        return -1;

    buffer[(*used)++] = '"';
    for (i = 0; i < length; i++) {
        unsigned char byte = (unsigned char)argument[i];
        buffer[(*used)++] = '\\';
        buffer[(*used)++] = 'x';
        buffer[(*used)++] = hex_digits[byte >> 4];
        buffer[(*used)++] = hex_digits[byte & 0x0f];
    }
    buffer[(*used)++] = '"';
    buffer[(*used)++] = ' ';
    buffer[*used] = '\0';
    return 0;
}

#endif
