#ifndef PADAVAN_SMP_AFFINITY_POLICY_H
#define PADAVAN_SMP_AFFINITY_POLICY_H
#include <errno.h>
/*
 * IRQ and queue topology differs between boards and drivers. Missing optional
 * procfs/sysfs nodes are ignored; permission and I/O failures are preserved.
 */
static inline int
smp_affinity_interface_probe_result(int probe_status, int probe_errno,
				    int *interface_exists)
{
	if (!interface_exists)
		return EINVAL;
	*interface_exists = 0;
	if (probe_status >= 0) {
		*interface_exists = 1;
		return 0;
	}
	/* Only a kernel-confirmed missing netdevice is optional. */
	if (probe_errno == ENODEV || probe_errno == ENXIO)
		return 0;
	return probe_errno > 0 ? probe_errno : EIO;
}

static inline int
smp_affinity_record_status(int first_status, int operation_status)
{
	if (first_status == ENOENT)
		first_status = 0;
	if (operation_status == ENOENT)
		operation_status = 0;
	return first_status != 0 ? first_status : operation_status;
}
#endif /* PADAVAN_SMP_AFFINITY_POLICY_H */
