#ifndef PADAVAN_USB_PORT_MODULE_USAGE_POLICY_H
#define PADAVAN_USB_PORT_MODULE_USAGE_POLICY_H

#include <dirent.h>
#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    DIR *(*open_dir)(const char *);
    struct dirent *(*read_dir)(DIR *);
    int (*close_dir)(DIR *);
} usb_port_module_usage_ops_t;

static int
usb_port_module_usage_name_valid(const char *module)
{
    const unsigned char *p;

    if (!module || !module[0])
        return 0;

    for (p = (const unsigned char *)module; *p; p++) {
        if (!((*p >= 'a' && *p <= 'z') ||
              (*p >= 'A' && *p <= 'Z') ||
              (*p >= '0' && *p <= '9') ||
              *p == '_' || *p == '-'))
            return 0;
    }

    return 1;
}

/*
 * USB port paths are hierarchical: "1-1.3" belongs to root port "1-1",
 * while "1-10" is a different port and must not match by string prefix.
 */
static int
usb_port_module_usage_port_matches(const char *entry_name,
                                   const char *port_prefix)
{
    size_t prefix_length;

    if (!entry_name || !port_prefix)
        return 0;

    prefix_length = strlen(port_prefix);
    if (strncmp(entry_name, port_prefix, prefix_length) != 0)
        return 0;

    return entry_name[prefix_length] == '\0' ||
           entry_name[prefix_length] == '.' ||
           entry_name[prefix_length] == ':';
}

/*
 * Return 0 with *used set only after a complete directory scan and close.
 * ENOENT means the module's sysfs binding directory is absent, so no port is
 * bound. Other open/read/close errors are UNKNOWN and must not authorize
 * stopping a shared daemon.
 */
static int
usb_port_module_usage_status(const char *module,
                             const char *const *port_prefixes,
                             size_t port_count,
                             const usb_port_module_usage_ops_t *ops,
                             int *used)
{
    char path[128];
    DIR *dir;
    struct dirent *entry;
    size_t i;
    int path_length, matched = 0, scan_error, close_status, close_error;

    if (!used)
        return EINVAL;
    *used = 0;

    if (!usb_port_module_usage_name_valid(module) ||
        !port_prefixes || port_count == 0 ||
        !ops || !ops->open_dir || !ops->read_dir || !ops->close_dir)
        return EINVAL;

    for (i = 0; i < port_count; i++) {
        if (!port_prefixes[i] || !port_prefixes[i][0])
            return EINVAL;
    }

    path_length = snprintf(path, sizeof(path),
                           "/sys/module/%s/drivers/usb:%s",
                           module, module);
    if (path_length < 0 || (size_t)path_length >= sizeof(path))
        return ENAMETOOLONG;

    errno = 0;
    dir = ops->open_dir(path);
    if (!dir) {
        scan_error = errno;
        if (scan_error == ENOENT)
            return 0;
        return scan_error > 0 ? scan_error : EIO;
    }

    for (;;) {
        errno = 0;
        entry = ops->read_dir(dir);
        if (!entry) {
            scan_error = errno;
            break;
        }

        for (i = 0; i < port_count; i++) {
            if (usb_port_module_usage_port_matches(
                    entry->d_name, port_prefixes[i])) {
                matched = 1;
                break;
            }
        }
    }

    errno = 0;
    close_status = ops->close_dir(dir);
    close_error = errno;

    if (scan_error != 0)
        return scan_error > 0 ? scan_error : EIO;
    if (close_status != 0)
        return close_error > 0 ? close_error : EIO;

    *used = matched;
    return 0;
}

#endif /* PADAVAN_USB_PORT_MODULE_USAGE_POLICY_H */
