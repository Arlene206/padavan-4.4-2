#ifndef PADAVAN_FIREWALL_RP_FILTER_POLICY_H
#define PADAVAN_FIREWALL_RP_FILTER_POLICY_H

#include <errno.h>

/*
 * Interface-presence probes are tri-state in practice. Only ENODEV/ENXIO
 * mean the interface is absent; resource, permission and I/O failures must
 * not silently skip rp_filter snapshot/enforcement on an existing interface.
 * probe_status is get_interface_index()'s result; positive means present,
 * negative means failure and zero is not a valid Linux interface index.
 */
static int
firewall_rp_filter_interface_presence_status(int probe_status,
                                             int probe_errno,
                                             int *interface_present)
{
	if (!interface_present)
		return EINVAL;
	if (probe_status > 0) {
		*interface_present = 1;
		return 0;
	}
	if (probe_status == 0)
		return EIO;
	if (probe_errno == ENODEV || probe_errno == ENXIO) {
		*interface_present = 0;
		return 0;
	}
	return probe_errno > 0 ? probe_errno : EIO;
}

/*
 * An absent interface is tolerable while retaining the restrictive default
 * mode, but a feature requiring rp_filter=0 must not proceed without it.
 * A successful write wins over a stale interface-presence snapshot.
 */
static int
firewall_rp_filter_write_status(int interface_present, int configured_value,
				int write_status, int write_errno)
{
	if (write_status == 0)
		return 0;
	if (!interface_present)
		return configured_value == 1 ? 0 : ENODEV;
	if (write_status > 0)
		return write_status;
	return write_errno > 0 ? write_errno : EIO;
}

/*
 * /proc/sys/net/ipv4/conf/<ifname>/rp_filter emits a single integer (0..2).
 * Parse the complete value so truncated, oversized or malformed snapshots
 * never become a rollback target.
 */
static int
firewall_rp_filter_parse_value(const char *text, int *value)
{
	const unsigned char *cursor = (const unsigned char *)text;
	int parsed;

	if (!cursor || !value)
		return EINVAL;
	while (*cursor == ' ' || *cursor == '\t')
		++cursor;
	if (*cursor < '0' || *cursor > '2')
		return EINVAL;
	parsed = (int)(*cursor - '0');
	++cursor;
	while (*cursor == ' ' || *cursor == '\t' ||
	       *cursor == '\r' || *cursor == '\n')
		++cursor;
	if (*cursor != '\0')
		return EINVAL;
	*value = parsed;
	return 0;
}

/*
 * Restore the old value only when the setting still has the value this
 * rebuild attempted to publish. An unrelated writer's newer setting wins.
 */
static int
firewall_rp_filter_should_restore_snapshot(int snapshot_valid,
					   int write_attempted,
					   int operation_failed,
					   int rollback_failed)
{
	return snapshot_valid && write_attempted && operation_failed &&
	       !rollback_failed;
}

/*
 * 0: already restored, 1: current value is ours and may be restored,
 * EAGAIN: an unrelated writer changed the value and must not be overwritten.
 */
static int
firewall_rp_filter_restore_decision(int current_value, int expected_value,
				    int previous_value)
{
	if (current_value == previous_value)
		return 0;
	if (current_value != expected_value)
		return EAGAIN;
	return 1;
}

/*
 * A failed compare-and-restore (including EAGAIN because another writer
 * changed the sysctl) leaves the effective rp_filter policy unknown.
 * Do not enable packet forwarding until the mismatch is resolved.
 */
static int
firewall_rp_filter_recovery_requires_forwarding_disable(int restore_status)
{
	return restore_status != 0;
}

#endif /* PADAVAN_FIREWALL_RP_FILTER_POLICY_H */
