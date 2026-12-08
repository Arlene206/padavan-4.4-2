#ifndef BCRELAY_LOG_POLICY_H
#define BCRELAY_LOG_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdio.h>

/*
 * Format one interface log token without allowing a long interface name or
 * large numeric identifiers to overrun the caller's fixed buffer.
 */
static inline int
bcrelay_format_interface_log(char *buffer, size_t buffer_size,
                             const char *interface_name, int list_index,
                             int interface_index, int socket_fd)
{
        int written;

        if (buffer == NULL || buffer_size == 0 || interface_name == NULL) {
                errno = EINVAL;
                return -1;
        }
        written = snprintf(buffer, buffer_size, "%s(%d/%d/%d)",
                           interface_name, list_index, interface_index,
                           socket_fd);
        if (written < 0)
                return -1;
        if ((size_t)written >= buffer_size) {
                errno = ENOSPC;
                return -1;
        }
        return written;
}

#endif
