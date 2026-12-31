#ifndef MINIUPNPD_LAN_INTERFACE_POLICY_H
#define MINIUPNPD_LAN_INTERFACE_POLICY_H

#include <errno.h>
#include <net/if.h>
#include <stddef.h>
#include <stdint.h>

/* Pure readiness policy; the caller supplies a fresh interface snapshot. */
enum miniupnpd_lan_interface_status {
	MINIUPNPD_LAN_INTERFACE_INVALID = 0,
	MINIUPNPD_LAN_INTERFACE_MISSING,
	MINIUPNPD_LAN_INTERFACE_DOWN,
	MINIUPNPD_LAN_INTERFACE_NO_IPV4,
	MINIUPNPD_LAN_INTERFACE_ADDRESS_MISMATCH,
	MINIUPNPD_LAN_INTERFACE_UNAVAILABLE,
	MINIUPNPD_LAN_INTERFACE_READY
};

/* Keep primary ioctl/family errors ahead of secondary socket-close errors. */
static inline int
miniupnpd_lan_interface_cleanup_errno(int primary_errno, int close_status,
                                      int close_errno)
{
	if (primary_errno > 0)
		return primary_errno;
	if (close_status == 0)
		return 0;
	return close_errno > 0 ? close_errno : EIO;
}

static inline enum miniupnpd_lan_interface_status
miniupnpd_lan_interface_close_readiness_status(
	enum miniupnpd_lan_interface_status readiness, int close_status)
{
	if (readiness == MINIUPNPD_LAN_INTERFACE_READY && close_status != 0)
		return MINIUPNPD_LAN_INTERFACE_UNAVAILABLE;
	return readiness;
}

static inline int
miniupnpd_lan_ifname_is_valid(const char *ifname)
{
	const unsigned char *cursor;
	size_t length = 0;

	if (!ifname || !*ifname)
		return 0;
	for (cursor = (const unsigned char *)ifname; *cursor; cursor++) {
		if (*cursor <= 0x20 || *cursor == '/' || *cursor == 92)
			return 0;
		if (++length >= IFNAMSIZ)
			return 0;
	}
	return 1;
}

/*
 * A zero if_nametoindex() result proves absence only for the documented
 * missing-interface errors. Permission, resource and errno-less failures
 * leave interface presence UNKNOWN and must not be collapsed to ENODEV.
 */
static inline enum miniupnpd_lan_interface_status
miniupnpd_lan_interface_index_status(unsigned int interface_index,
				     int saved_errno)
{
	if (interface_index != 0)
		return MINIUPNPD_LAN_INTERFACE_READY;
	if (saved_errno == ENODEV || saved_errno == ENXIO)
		return MINIUPNPD_LAN_INTERFACE_MISSING;
	return MINIUPNPD_LAN_INTERFACE_UNAVAILABLE;
}

static inline enum miniupnpd_lan_interface_status
miniupnpd_lan_interface_readiness_status(
	const char *ifname, int interface_present, unsigned int interface_flags,
	int has_ipv4, uint32_t actual_ipv4, uint32_t expected_ipv4)
{
	if (!miniupnpd_lan_ifname_is_valid(ifname) || expected_ipv4 == 0)
		return MINIUPNPD_LAN_INTERFACE_INVALID;
	if (!interface_present)
		return MINIUPNPD_LAN_INTERFACE_MISSING;
	if (!(interface_flags & IFF_UP))
		return MINIUPNPD_LAN_INTERFACE_DOWN;
	if (!has_ipv4 || actual_ipv4 == 0)
		return MINIUPNPD_LAN_INTERFACE_NO_IPV4;
	if (actual_ipv4 != expected_ipv4)
		return MINIUPNPD_LAN_INTERFACE_ADDRESS_MISMATCH;
	return MINIUPNPD_LAN_INTERFACE_READY;
}

#endif
