#ifndef USB_PRINTER_P910ND_POLICY_H
#define USB_PRINTER_P910ND_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

#include <process_inventory.h>

#define USB_PRINTER_P910ND_DEVICE_PREFIX "/dev/usb/lp"

static inline int
usb_printer_p910nd_port_from_device(const char *device, char *port,
                                    size_t port_size)
{
    static const char prefix[] = USB_PRINTER_P910ND_DEVICE_PREFIX;
    size_t prefix_size = sizeof(prefix) - 1;
    char index;

    if (!device || !port) {
        errno = EINVAL;
        return EINVAL;
    }
    if (port_size < 2) {
        errno = ENAMETOOLONG;
        return ENAMETOOLONG;
    }
    if (strncmp(device, prefix, prefix_size) != 0) {
        errno = EINVAL;
        return EINVAL;
    }

    index = device[prefix_size];
    if (index < '0' || index > '9' || device[prefix_size + 1] != '\0') {
        errno = EINVAL;
        return EINVAL;
    }

    port[0] = index;
    port[1] = '\0';
    return 0;
}

/* p910nd rewrites "p910nd" to the matching per-port process argv[0]. */
static inline int
usb_printer_p910nd_process_name(char port, char *name, size_t name_size)
{
    static const char template_name[] = "p9100d";

    if (!name || port < '0' || port > '9') {
        errno = EINVAL;
        return EINVAL;
    }
    if (name_size < sizeof(template_name)) {
        errno = ENAMETOOLONG;
        return ENAMETOOLONG;
    }

    memcpy(name, template_name, sizeof(template_name));
    name[4] = port;
    return 0;
}

/*
 * Merge the current per-port process observation with the legacy p910nd
 * alias. A RUNNING current daemon wins; only a confirmed ABSENT current name
 * permits the alias scan result to decide whether a new port-zero launch is
 * safe. Invalid or UNKNOWN states remain fail-closed with errno preserved.
 */
static inline enum process_presence
usb_printer_p910nd_presence_merge(enum process_presence current_presence,
				  int current_error,
				  enum process_presence legacy_presence,
				  int legacy_error,
				  int *scan_error)
{
	if (!scan_error) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	*scan_error = 0;
	if (current_presence == PROCESS_PRESENCE_RUNNING) {
		errno = 0;
		return PROCESS_PRESENCE_RUNNING;
	}
	if (current_presence != PROCESS_PRESENCE_ABSENT) {
		*scan_error = current_error > 0 ? current_error : EIO;
		errno = *scan_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (legacy_presence == PROCESS_PRESENCE_RUNNING) {
		errno = 0;
		return PROCESS_PRESENCE_RUNNING;
	}
	if (legacy_presence == PROCESS_PRESENCE_ABSENT) {
		errno = 0;
		return PROCESS_PRESENCE_ABSENT;
	}
	*scan_error = legacy_error > 0 ? legacy_error : EIO;
	errno = *scan_error;
	return PROCESS_PRESENCE_UNKNOWN;
}

#endif /* USB_PRINTER_P910ND_POLICY_H */
