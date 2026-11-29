#ifndef LPD_PRINTER_STATUS_POLICY_H
#define LPD_PRINTER_STATUS_POLICY_H

#include <stddef.h>
#include <string.h>

/* Parse one complete, bounded line from the local printer-status file. */
static inline int
lpd_printer_status_extract(const char *line, char *destination,
                           size_t destination_size)
{
    static const char prefix[] = "PRINTER_STATUS=\"";
    const char *value;
    const char *closing_quote;
    const char *tail;
    size_t value_length;

    if (line == NULL || destination == NULL || destination_size == 0)
        return -1;

    if (strncmp(line, prefix, sizeof(prefix) - 1) != 0)
        return 0;

    value = line + sizeof(prefix) - 1;
    closing_quote = strchr(value, '"');
    if (closing_quote == NULL)
        return -1;

    tail = closing_quote + 1;
    if (*tail == '\r') {
        ++tail;
        if (*tail != '\n')
            return -1;
        ++tail;
    } else if (*tail == '\n') {
        ++tail;
    }
    if (*tail != '\0')
        return -1;

    value_length = (size_t)(closing_quote - value);
    if (value_length >= destination_size)
        return -1;

    memcpy(destination, value, value_length);
    destination[value_length] = '\0';
    return 1;
}

#endif /* LPD_PRINTER_STATUS_POLICY_H */
