#ifndef WAN_IFNAME_POLICY_H
#define WAN_IFNAME_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

/*
 * Copy an NVRAM-backed network interface name only after checking both the
 * kernel-sized destination bound and the token alphabet used by config files.
 * On failure, leave a valid destination empty.
 */
static inline int
wan_ifname_copy(char *destination, size_t destination_size,
                const char *source)
{
        size_t length;
        unsigned char c;

        if (destination == NULL || destination_size == 0)
                return EINVAL;
        destination[0] = '\0';
        if (source == NULL)
                return EINVAL;

        for (length = 0; length < destination_size; ++length) {
                c = (unsigned char)source[length];
                if (c == '\0')
                        break;
                if (!((c >= 'a' && c <= 'z') ||
                      (c >= 'A' && c <= 'Z') ||
                      (c >= '0' && c <= '9') ||
                      c == '_' || c == '-' || c == '.'))
                        return EINVAL;
        }
        if (length == destination_size)
                return ENAMETOOLONG;
        /*
         * "all" and "default" are virtual sysctl selector directories, not
         * concrete interfaces. Accepting them here would route a WAN-specific
         * update into global/future-interface configuration instead.
         */
        if (strcmp(source, "all") == 0 || strcmp(source, "default") == 0)
                return EINVAL;
        if (length == 0 ||
            (length == 1 && source[0] == '.') ||
            (length == 2 && source[0] == '.' && source[1] == '.'))
                return EINVAL;

        memcpy(destination, source, length + 1);
        return 0;
}

/* Preserve read/close errors before validating a copied interface token. */
static inline int
wan_ifname_snapshot_status(int read_status, const char *value,
                           char *destination, size_t destination_size)
{
        if (destination == NULL || destination_size == 0)
                return EINVAL;
        destination[0] = '\0';
        if (read_status != 0)
                return read_status > 0 ? read_status : EIO;
        return wan_ifname_copy(destination, destination_size, value);
}

#endif /* WAN_IFNAME_POLICY_H */
