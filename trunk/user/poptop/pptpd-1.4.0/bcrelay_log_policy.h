#ifndef BCRELAY_LOG_POLICY_H
#define BCRELAY_LOG_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

/*
 * Build the regex filter from the user-provided interface patterns without a
 * fixed-size global buffer. The caller owns the returned allocation.
 */
static inline int
bcrelay_create_interface_filter(const char *incoming, const char *outgoing,
                                char **filter)
{
        size_t incoming_len;
        size_t outgoing_len;
        size_t separator_len;
        size_t capacity;
        char *value;
        int written;
        int saved_errno;

        if (filter == NULL) {
                errno = EINVAL;
                return -1;
        }
        *filter = NULL;
        if (incoming == NULL || outgoing == NULL) {
                errno = EINVAL;
                return -1;
        }

        incoming_len = strlen(incoming);
        outgoing_len = strlen(outgoing);
        if (incoming_len == 0 && outgoing_len == 0) {
                errno = EINVAL;
                return -1;
        }

        /* An empty regex alternative matches every interface name. */
        separator_len = incoming_len != 0 && outgoing_len != 0 ? 1U : 0U;
        if (outgoing_len > (size_t)-1 - separator_len - 1U ||
            incoming_len > (size_t)-1 - outgoing_len - separator_len - 1U) {
                errno = EOVERFLOW;
                return -1;
        }
        capacity = incoming_len + outgoing_len + separator_len + 1U;
        value = (char *)malloc(capacity);
        if (value == NULL)
                return -1;

        errno = 0;
        if (separator_len != 0)
                written = snprintf(value, capacity, "%s|%s", incoming, outgoing);
        else
                written = snprintf(value, capacity, "%s",
                                   incoming_len != 0 ? incoming : outgoing);
        if (written < 0 || (size_t)written >= capacity) {
                saved_errno = errno;
                free(value);
                errno = saved_errno != 0 ? saved_errno : EIO;
                return -1;
        }

        *filter = value;
        return 0;
}

#endif
