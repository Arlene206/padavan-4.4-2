#include <assert.h>
#include <errno.h>
#include <stddef.h>

#include "smp_affinity_policy.h"

static void
test_optional_missing_nodes_do_not_degrade_startup(void)
{
	assert(smp_affinity_record_status(0, ENOENT) == 0);
	assert(smp_affinity_record_status(ENOENT, 0) == 0);
	assert(smp_affinity_record_status(ENOENT, EIO) == EIO);
}

static void
test_real_write_errors_are_preserved(void)
{
	assert(smp_affinity_record_status(0, EIO) == EIO);
	assert(smp_affinity_record_status(0, EACCES) == EACCES);
	assert(smp_affinity_record_status(0, ENOSPC) == ENOSPC);
	assert(smp_affinity_record_status(EIO, 0) == EIO);
	assert(smp_affinity_record_status(EIO, ENOSPC) == EIO);
	assert(smp_affinity_record_status(ENOSPC, EACCES) == ENOSPC);
}

static void
test_interface_probe_distinguishes_absence_from_unknown(void)
{
	int exists = 1;

	assert(smp_affinity_interface_probe_result(0, 0, &exists) == 0);
	assert(exists == 1);
	assert(smp_affinity_interface_probe_result(0x8000, 0, &exists) == 0);
	assert(exists == 1);

	assert(smp_affinity_interface_probe_result(-1, ENODEV, &exists) == 0);
	assert(exists == 0);
	assert(smp_affinity_interface_probe_result(-1, ENXIO, &exists) == 0);
	assert(exists == 0);

	assert(smp_affinity_interface_probe_result(-1, EACCES, &exists) == EACCES);
	assert(exists == 0);
	assert(smp_affinity_interface_probe_result(-1, EPERM, &exists) == EPERM);
	assert(exists == 0);
	assert(smp_affinity_interface_probe_result(-1, EIO, &exists) == EIO);
	assert(exists == 0);
	assert(smp_affinity_interface_probe_result(-1, 0, &exists) == EIO);
	assert(exists == 0);
	/* ENOENT is for optional sysfs queue files, not interface ioctl probes. */
	assert(smp_affinity_interface_probe_result(-1, ENOENT, &exists) == ENOENT);
	assert(exists == 0);
	assert(smp_affinity_interface_probe_result(-1, EIO, NULL) == EINVAL);
}

int
main(void)
{
	assert(smp_affinity_record_status(0, 0) == 0);
	test_optional_missing_nodes_do_not_degrade_startup();
	test_real_write_errors_are_preserved();
	test_interface_probe_distinguishes_absence_from_unknown();
	return 0;
}
