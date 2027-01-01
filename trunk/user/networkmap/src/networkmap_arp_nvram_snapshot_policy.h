#ifndef NETWORKMAP_ARP_NVRAM_SNAPSHOT_POLICY_H
#define NETWORKMAP_ARP_NVRAM_SNAPSHOT_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>

/*
 * These values jointly describe the bridge ARP scan domain. Read them under
 * one NVRAM transaction: DHCP lease publication updates the temporary LAN
 * address/netmask as a pair, and independent nvram_safe_get() calls can mix
 * two committed generations or hide an I/O/lock failure as an empty string.
 */
#define NETWORKMAP_ARP_HWADDR_TEXT_SIZE 24U
#define NETWORKMAP_ARP_IPV4_TEXT_SIZE 16U

struct networkmap_arp_nvram_snapshot {
	char hardware_address[NETWORKMAP_ARP_HWADDR_TEXT_SIZE];
	char ipv4_address[NETWORKMAP_ARP_IPV4_TEXT_SIZE];
	char netmask[NETWORKMAP_ARP_IPV4_TEXT_SIZE];
};

struct networkmap_arp_nvram_snapshot_ops {
	int (*begin)(void *context);
	int (*get)(void *context, const char *name, char **value);
	int (*end)(void *context);
};

static inline int
networkmap_arp_nvram_snapshot_copy_value(
	const struct networkmap_arp_nvram_snapshot_ops *ops, void *context,
	const char *name, char *destination, size_t destination_capacity)
{
	char *value = NULL;
	size_t length;
	int api_result, saved_errno;

	if (!ops || !ops->get || !name || !destination ||
	    destination_capacity == 0U) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	api_result = ops->get(context, name, &value);
	saved_errno = errno;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0)
		return EINVAL;
	if (api_result != 1 || !value)
		return EIO;

	length = strlen(value);
	if (length >= destination_capacity)
		return ENAMETOOLONG;
	memcpy(destination, value, length + 1U);
	return 0;
}

/*
 * Always release a successfully opened transaction. The first read error
 * remains primary over a later unlock error; a failed close invalidates the
 * entire snapshot rather than exposing a possibly stale tuple.
 */
static inline int
networkmap_arp_nvram_snapshot_read(
	const struct networkmap_arp_nvram_snapshot_ops *ops, void *context,
	struct networkmap_arp_nvram_snapshot *snapshot)
{
	int begin_status, status, end_status, saved_errno;

	if (!ops || !ops->begin || !ops->get || !ops->end || !snapshot) {
		errno = EINVAL;
		return EINVAL;
	}
	memset(snapshot, 0, sizeof(*snapshot));

	errno = 0;
	begin_status = ops->begin(context);
	saved_errno = errno;
	if (begin_status != 0) {
		status = begin_status > 0 ? begin_status :
			(saved_errno > 0 ? saved_errno : EIO);
		errno = status;
		return status;
	}

	status = networkmap_arp_nvram_snapshot_copy_value(
		ops, context, "lan_hwaddr", snapshot->hardware_address,
		sizeof(snapshot->hardware_address));
	if (status == 0)
		status = networkmap_arp_nvram_snapshot_copy_value(
			ops, context, "lan_ipaddr_t", snapshot->ipv4_address,
			sizeof(snapshot->ipv4_address));
	if (status == 0)
		status = networkmap_arp_nvram_snapshot_copy_value(
			ops, context, "lan_netmask_t", snapshot->netmask,
			sizeof(snapshot->netmask));

	errno = 0;
	end_status = ops->end(context);
	saved_errno = errno;
	if (status == 0 && end_status != 0)
		status = end_status > 0 ? end_status :
			(saved_errno > 0 ? saved_errno : EIO);

	if (status != 0)
		memset(snapshot, 0, sizeof(*snapshot));
	errno = status;
	return status;
}

#endif /* NETWORKMAP_ARP_NVRAM_SNAPSHOT_POLICY_H */
