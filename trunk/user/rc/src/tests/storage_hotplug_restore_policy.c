#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "storage_hotplug_restore_policy.h"

struct restore_fixture {
	const char *expected[4];
	int results[4];
	int errors[4];
	int calls;
};

static int
restore_device(const char *device_name, void *context)
{
	struct restore_fixture *fixture = (struct restore_fixture *)context;
	int index = fixture->calls++;

	assert(index < 4);
	assert(strcmp(device_name, fixture->expected[index]) == 0);
	if (fixture->results[index] != 0) {
		errno = fixture->errors[index];
		return fixture->results[index];
	}
	return 0;
}

static void
test_snapshot_disk_identity_rejects_replacement_serial(void)
{
	storage_hotplug_disk_identity_t snapshot = {
		"sda", "ACME", "USB Disk", 1, 8, 0, 1000000ULL, "SERIAL-001"
	};
	storage_hotplug_disk_identity_t current = {
		"sda", "ACME", "USB Disk", 1, 8, 0, 1000000ULL, "SERIAL-001"
	};

	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 1);

	current.identity = "SERIAL-REPLACEMENT";
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 0);

	current.identity = NULL;
	errno = 0;
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == -1);
	assert(errno == EIO);

	/* Legacy devices with no exposed unique ID retain model-based matching. */
	snapshot.identity = "";
	current.identity = "";
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 1);
}

static void
test_snapshot_disk_identity_requires_same_device_and_model(void)
{
	storage_hotplug_disk_identity_t snapshot = {
		"sda", "ACME", "USB Disk", 1, 8, 0, 1000000ULL, "SERIAL-001"
	};
	storage_hotplug_disk_identity_t current = {
		"sda", "ACME", "USB Disk", 1, 8, 0, 1000000ULL, "SERIAL-001"
	};

	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 1);

	current.vendor = "Other";
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 0);
	current.vendor = "ACME";
	current.model = "Replacement Disk";
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 0);
	current.model = "USB Disk";

	current.port_root++;
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 0);
	current.port_root--;
	current.minor++;
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 0);
	current.minor--;
	current.size_in_kilobytes++;
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 0);
	current.size_in_kilobytes--;
	current.device = "sdb";
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 0);
}

static void
test_snapshot_disk_identity_fails_closed_without_metadata(void)
{
	storage_hotplug_disk_identity_t snapshot = {
		"sda", "ACME", "USB Disk", 1, 8, 0, 1000000ULL, "SERIAL-001"
	};
	storage_hotplug_disk_identity_t current = {
		"sda", "ACME", "USB Disk", 1, 8, 0, 1000000ULL, "SERIAL-001"
	};

	/* Some MMC vendors are not in the current manufacturer-ID map. */
	current.vendor = "";
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 0);
	snapshot.vendor = "";
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 1);

	/* A known vendor is also sufficient when the model field is absent. */
	current.vendor = "ACME";
	current.model = "";
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 0);
	snapshot.vendor = "ACME";
	snapshot.model = "";
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == 1);

	/* No vendor or model on either candidate is not safe to match. */
	current.vendor = "";
	current.model = "";
	snapshot.vendor = "";
	snapshot.model = "";
	errno = 0;
	assert(storage_hotplug_snapshot_disk_identity_status(
		&snapshot, &current) == -1);
	assert(errno == EIO);

	errno = 0;
	assert(storage_hotplug_snapshot_disk_identity_status(
		NULL, &current) == -1);
	assert(errno == EINVAL);
}

static void
test_restore_rejects_replacement_disk_in_fresh_inventory(void)
{
	storage_hotplug_disk_identity_t snapshot = {
		"sda", "ACME", "USB Disk", 1, 8, 0, 1000000ULL, "SERIAL-001"
	};
	storage_hotplug_disk_identity_t current = {
		"sda", "ACME", "USB Disk", 1, 8, 0, 1000000ULL, "SERIAL-001"
	};

	assert(storage_hotplug_restore_disk_identity_confirmed(
		&snapshot, &current) == 0);
	assert(errno == 0);

	/* The kernel may reuse the same /dev node and USB port for a new disk. */
	current.vendor = "OTHER";
	errno = 0;
	assert(storage_hotplug_restore_disk_identity_confirmed(
		&snapshot, &current) == -1);
	assert(errno == ESTALE);

	/* Missing identity metadata is UNKNOWN, never a match. */
	current.vendor = "";
	current.model = "";
	errno = 0;
	assert(storage_hotplug_restore_disk_identity_confirmed(
		&snapshot, &current) == -1);
	assert(errno == EIO);
}

static void
test_unpartitioned_disk_uses_whole_device_node(void)
{
	struct restore_fixture fixture = {
		{ "sda", NULL, NULL, NULL }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0
	};

	assert(storage_hotplug_restore_disk_devices(
		"sda", NULL, 0, 1, restore_device, &fixture) == 0);
	assert(fixture.calls == 1);
	assert(errno == 0);
}

static void
test_previously_inactive_disk_is_not_mounted_on_abort(void)
{
	struct restore_fixture fixture = {
		{ NULL, NULL, NULL, NULL }, { 0, 0, 0, 0 },
		{ 0, 0, 0, 0 }, 0
	};

	assert(storage_hotplug_restore_disk_devices(
		"sda", NULL, 0, 0, restore_device, &fixture) == 0);
	assert(fixture.calls == 0);
	assert(errno == 0);
}

static void
test_partition_activity_requires_mount_or_swap_snapshot(void)
{
	assert(storage_hotplug_partition_was_active("/media/USB", 0) == 1);
	assert(storage_hotplug_partition_was_active(NULL, 1) == 1);
	assert(storage_hotplug_partition_was_active("", 0) == 0);
	assert(storage_hotplug_partition_was_active(NULL, 0) == 0);
	assert(storage_hotplug_partition_was_active("", -1) == -1);
	assert(errno == EINVAL);
}

static void
test_swap_add_nonzero_is_success_only_when_fresh_inventory_confirms_active(void)
{
	/* automount.sh exits 1 by design for swap, including successful swapon. */
	errno = EBUSY;
	assert(storage_hotplug_restore_add_status(1, 1, 1) == 0);
	assert(errno == 0);
	/* A failed swapon must remain a restore failure. */
	errno = EBUSY;
	assert(storage_hotplug_restore_add_status(1, 1, 0) == -1);
	assert(errno == EBUSY);
	/* Filesystem ADD failures are not hidden by unrelated swap state. */
	errno = 0;
	assert(storage_hotplug_restore_add_status(1, 0, 1) == -1);
	assert(errno == EIO);
	/* Successful mdev operations remain successful for either device type. */
	errno = EBUSY;
	assert(storage_hotplug_restore_add_status(0, 0, 0) == 0);
	assert(errno == 0);
}

static void
test_restore_target_needed_skips_targets_that_survived_partial_eject(void)
{
	assert(storage_hotplug_restore_target_needed(1, 0) == 1);
	assert(storage_hotplug_restore_target_needed(1, 1) == 0);
	assert(storage_hotplug_restore_target_needed(0, 0) == 0);
	assert(storage_hotplug_restore_target_needed(0, 1) == 0);

	errno = 0;
	assert(storage_hotplug_restore_target_needed(-1, 0) == -1);
	assert(errno == EINVAL);
	assert(storage_hotplug_restore_target_needed(1, 2) == -1);
	assert(errno == EINVAL);
}

static void
test_successful_add_requires_current_active_target_confirmation(void)
{
	errno = EBUSY;
	assert(storage_hotplug_restore_confirmed_add_status(1) == 0);
	assert(errno == 0);

	errno = 0;
	assert(storage_hotplug_restore_confirmed_add_status(0) == -1);
	assert(errno == EIO);

	assert(storage_hotplug_restore_confirmed_add_status(-1) == -1);
	assert(errno == EINVAL);
	assert(storage_hotplug_restore_confirmed_add_status(2) == -1);
	assert(errno == EINVAL);
}

static void
test_swap_add_status_rejects_non_boolean_inventory(void)
{
	errno = 0;
	assert(storage_hotplug_restore_add_status(1, -1, 1) == -1);
	assert(errno == EINVAL);
	assert(storage_hotplug_restore_add_status(1, 1, 2) == -1);
	assert(errno == EINVAL);
}

struct partition_presence_fixture {
	const char *present[4];
	size_t count;
	int error;
	int invalid_result;
};

static int
partition_device_is_present(const char *device_name, void *context)
{
	struct partition_presence_fixture *fixture = context;
	size_t i;

	if (!fixture || !device_name || !*device_name) {
		errno = EINVAL;
		return -1;
	}
	if (fixture->error) {
		errno = fixture->error;
		return -1;
	}
	if (fixture->invalid_result)
		return fixture->invalid_result;
	for (i = 0; i < fixture->count; ++i)
		if (fixture->present[i] &&
		    strcmp(fixture->present[i], device_name) == 0)
			return 1;
	return 0;
}

static void
test_restore_requires_all_snapshot_active_partitions_in_current_inventory(void)
{
	const char *targets[] = { "sda1", "sda2" };
	struct partition_presence_fixture fixture = {
		{ "sda1", "sda2", NULL, NULL }, 2, 0, 0
	};

	assert(storage_hotplug_restore_snapshot_partitions_present(
		targets, 2, partition_device_is_present, &fixture) == 0);
	assert(errno == 0);
	fixture.count = 1;
	errno = 0;
	assert(storage_hotplug_restore_snapshot_partitions_present(
		targets, 2, partition_device_is_present, &fixture) == -1);
	assert(errno == EIO);
	fixture.count = 2;
	fixture.error = EACCES;
	errno = 0;
	assert(storage_hotplug_restore_snapshot_partitions_present(
		targets, 2, partition_device_is_present, &fixture) == -1);
	assert(errno == EACCES);
	fixture.error = 0;
	fixture.invalid_result = 2;
	errno = 0;
	assert(storage_hotplug_restore_snapshot_partitions_present(
		targets, 2, partition_device_is_present, &fixture) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(storage_hotplug_restore_snapshot_partitions_present(
		targets, 2, NULL, &fixture) == -1);
	assert(errno == EINVAL);
}

static void
test_partitioned_disk_restores_each_partition_only(void)
{
	const char *partitions[] = { "sda1", "sda2" };
	struct restore_fixture fixture = {
		{ "sda1", "sda2", NULL, NULL }, { 0, 0, 0, 0 },
		{ 0, 0, 0, 0 }, 0
	};

	assert(storage_hotplug_restore_disk_devices(
		"sda", partitions, 2, 0, restore_device, &fixture) == 0);
	assert(fixture.calls == 2);
	assert(errno == 0);
}

static void
test_whole_device_and_partitions_are_restored_when_all_were_active(void)
{
	const char *partitions[] = { "sda1", "sda2" };
	struct restore_fixture fixture = {
		{ "sda", "sda1", "sda2", NULL },
		{ 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0
	};

	assert(storage_hotplug_restore_disk_devices(
		"sda", partitions, 2, 1, restore_device, &fixture) == 0);
	assert(fixture.calls == 3);
	assert(errno == 0);
}

/*
 * automount deliberately treats a whole-disk ADD as a successful no-op when
 * the device has a partition table. Fresh inventory confirmation must reject
 * that false success, while still attempting each independently active child
 * partition and preserving the whole-device failure.
 */
static int
restore_device_with_silent_whole_disk_add(const char *device_name,
					  void *context)
{
	struct restore_fixture *fixture = context;
	int index = fixture->calls++;

	assert(index < 4);
	assert(strcmp(device_name, fixture->expected[index]) == 0);
	if (strcmp(device_name, "sda") == 0)
		return storage_hotplug_restore_confirmed_add_status(0);

	if (fixture->results[index] != 0) {
		errno = fixture->errors[index];
		return fixture->results[index];
	}
	return 0;
}

static void
test_partitioned_whole_disk_add_noop_fails_closed_after_partition_restore(void)
{
	const char *partitions[] = { "sda1", "sda2" };
	struct restore_fixture fixture = {
		{ "sda", "sda1", "sda2", NULL },
		{ 0, 0, 0, 0 }, { 0, 0, 0, 0 }, 0
	};

	assert(storage_hotplug_restore_disk_devices(
		"sda", partitions, 2, 1,
		restore_device_with_silent_whole_disk_add, &fixture) == -1);
	assert(fixture.calls == 3);
	assert(errno == EIO);
}

static void
test_all_restore_targets_are_attempted_and_first_error_is_preserved(void)
{
	const char *partitions[] = { "sda1", "sda2", "sda3" };
	struct restore_fixture fixture = {
		{ "sda", "sda1", "sda2", "sda3" },
		{ -1, -1, 1, 0 }, { EACCES, EBUSY, 0, 0 }, 0
	};

	assert(storage_hotplug_restore_disk_devices(
		"sda", partitions, 3, 1, restore_device, &fixture) == -1);
	assert(fixture.calls == 4);
	assert(errno == EACCES);
}

static void
test_invalid_partition_is_rejected_without_skipping_later_devices(void)
{
	const char *partitions[] = { "sda", "sda1" };
	struct restore_fixture fixture = {
		{ "sda1", NULL, NULL, NULL }, { 0, 0, 0, 0 },
		{ 0, 0, 0, 0 }, 0
	};

	assert(storage_hotplug_restore_disk_devices(
		"sda", partitions, 2, 0, restore_device, &fixture) == -1);
	assert(fixture.calls == 1);
	assert(errno == EINVAL);
}

static void
test_invalid_arguments_fail_closed(void)
{
	struct restore_fixture fixture = {
		{ NULL, NULL, NULL, NULL }, { 0, 0, 0, 0 },
		{ 0, 0, 0, 0 }, 0
	};

	errno = 0;
	assert(storage_hotplug_restore_disk_devices(
		NULL, NULL, 0, 0, restore_device, &fixture) == -1);
	assert(errno == EINVAL);
	assert(storage_hotplug_restore_disk_devices(
		"sda", NULL, 1, 0, restore_device, &fixture) == -1);
	assert(errno == EINVAL);
	assert(storage_hotplug_restore_disk_devices(
		"sda", NULL, 0, 0, NULL, &fixture) == -1);
	assert(errno == EINVAL);
	assert(fixture.calls == 0);
}

int
main(void)
{
	test_snapshot_disk_identity_requires_same_device_and_model();
	test_snapshot_disk_identity_rejects_replacement_serial();
	test_snapshot_disk_identity_fails_closed_without_metadata();
	test_restore_rejects_replacement_disk_in_fresh_inventory();
	test_unpartitioned_disk_uses_whole_device_node();
	test_previously_inactive_disk_is_not_mounted_on_abort();
	test_partition_activity_requires_mount_or_swap_snapshot();
	test_swap_add_nonzero_is_success_only_when_fresh_inventory_confirms_active();
	test_swap_add_status_rejects_non_boolean_inventory();
	test_restore_target_needed_skips_targets_that_survived_partial_eject();
	test_successful_add_requires_current_active_target_confirmation();
	test_restore_requires_all_snapshot_active_partitions_in_current_inventory();
	test_partitioned_disk_restores_each_partition_only();
	test_whole_device_and_partitions_are_restored_when_all_were_active();
	test_partitioned_whole_disk_add_noop_fails_closed_after_partition_restore();
	test_all_restore_targets_are_attempted_and_first_error_is_preserved();
	test_invalid_partition_is_rejected_without_skipping_later_devices();
	test_invalid_arguments_fail_closed();
	puts("storage hotplug firmware-abort restore policy: PASS");
	return 0;
}
