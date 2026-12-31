#include <errno.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "bridge_membership_policy.h"

static void
expect_port_list_empty(const int *ifindices, unsigned int count, int expected,
		       const char *label)
{
	int actual = bridge_port_list_is_empty(ifindices, count);

	if (actual != expected) {
		fprintf(stderr, "%s: expected %d got %d\n", label, expected, actual);
		exit(1);
	}
}

static void
expect_batch_membership_safe(int attempted, int added, int detached, int expected,
			     const char *label)
{
	int actual = bridge_batch_membership_detached_safe(attempted, added, detached);

	if (actual != expected) {
		fprintf(stderr, "%s: expected %d got %d\n", label, expected, actual);
		exit(1);
	}
}

static void
expect_batch_bridge_removal(int created, int empty, int expected, const char *label)
{
	int actual = bridge_batch_can_remove_created_bridge(created, empty);

	if (actual != expected) {
		fprintf(stderr, "%s: expected %d got %d\n", label, expected, actual);
		exit(1);
	}
}

static void
expect_existing_bridge_restore(int existed, int was_up, int wan_detached_safe,
			       int bwan_detached_safe, int expected, const char *label)
{
	int actual = bridge_batch_can_restore_existing_bridge(
		existed, was_up, wan_detached_safe, bwan_detached_safe);

	if (actual != expected) {
		fprintf(stderr, "%s: expected %d got %d\n", label, expected, actual);
		exit(1);
	}
}

static void
expect_bridge_port_isolation_value(int configured_mode, int between_mode,
				   int expected, const char *label)
{
	int actual = bridge_port_isolation_mode_value(configured_mode, between_mode);

	if (actual != expected) {
		fprintf(stderr, "%s: expected %d got %d\n", label, expected, actual);
		exit(1);
	}
}

static void
expect_membership(const int *ifindices, unsigned int count, int ifindex,
		  int expected, const char *label)
{
	int actual = bridge_port_list_contains(ifindices, count, ifindex);

	if (actual != expected) {
		fprintf(stderr, "%s: expected %d got %d\n", label, expected, actual);
		exit(1);
	}
}

static void
expect_ifindex_lookup_status(int ioctl_status, int saved_errno, int expected,
			     const char *label)
{
	int actual = bridge_ifindex_lookup_status(ioctl_status, saved_errno);

	if (actual != expected) {
		fprintf(stderr, "%s: expected %d got %d\n", label, expected, actual);
		exit(1);
	}
}

static void
expect_membership_request(int is_add, int membership, int expected, const char *label)
{
	int actual = bridge_membership_request_satisfied(is_add, membership);

	if (actual != expected) {
		fprintf(stderr, "%s: expected %d got %d\n", label, expected, actual);
		exit(1);
	}
}

static void
expect_membership_retry_errno(int membership, int operation_errno,
			      int recheck_errno, int expected,
			      const char *label)
{
	int actual = bridge_membership_retry_errno(
		membership, operation_errno, recheck_errno);

	if (actual != expected) {
		fprintf(stderr, "%s: expected %d got %d\\n", label, expected, actual);
		exit(1);
	}
}

static void
expect_membership_change(int is_add, int membership_before, int operation_status,
			 int expected, const char *label)
{
	int actual = bridge_membership_operation_changed(is_add, membership_before,
						 operation_status);

	if (actual != expected) {
		fprintf(stderr, "%s: expected %d got %d\n", label, expected, actual);
		exit(1);
	}
}

static void
expect_membership_race(int is_add, int error_number, int expected, const char *label)
{
	int actual = bridge_membership_race_is_idempotent(is_add, error_number);

	if (actual != expected) {
		fprintf(stderr, "%s: expected %d got %d\n", label, expected, actual);
		exit(1);
	}
}

static void
expect_remove_vlan(int do_if_rem, const char *ifname, const char *lan_ifname,
		   int expected, const char *label)
{
	int actual = bridge_cleanup_should_remove_vlan(do_if_rem, ifname, lan_ifname);

	if (actual != expected) {
		fprintf(stderr, "%s: expected %d got %d\n", label, expected, actual);
		exit(1);
	}
}


static int m2u_fast_leave;
static int m2u_to_unicast;
static const char *m2u_calls[8];
static int m2u_call_values[8];
static int m2u_call_status[8];
static int m2u_call_errno[8];
static int m2u_call_count;

static int
m2u_record(const char *operation, int value)
{
	int index = m2u_call_count++;
	assert(index >= 0 && index < 8);
	m2u_calls[index] = operation;
	m2u_call_values[index] = value;
	if (m2u_call_status[index] != 0) {
		errno = m2u_call_errno[index] ? m2u_call_errno[index] : EIO;
		return -1;
	}
	return 0;
}

static int
m2u_get_mock(const char *ifname, const char *param, int *value)
{
	const char *operation;
	assert(strcmp(ifname, "eth2.35") == 0);
	assert(value != NULL);
	if (strcmp(param, "multicast_fast_leave") == 0) {
		operation = "get-fast";
		if (m2u_record(operation, 0) != 0)
			return -1;
		*value = m2u_fast_leave;
		return 0;
	}
	assert(strcmp(param, "multicast_to_unicast") == 0);
	operation = "get-m2u";
	if (m2u_record(operation, 0) != 0)
		return -1;
	*value = m2u_to_unicast;
	return 0;
}

static int
m2u_set_mock(const char *ifname, const char *param, int value)
{
	const char *operation;
	int ret;
	assert(strcmp(ifname, "eth2.35") == 0);
	if (strcmp(param, "multicast_fast_leave") == 0)
		operation = "set-fast";
	else {
		assert(strcmp(param, "multicast_to_unicast") == 0);
		operation = "set-m2u";
	}
	ret = m2u_record(operation, value);
	if (ret != 0)
		return ret;
	if (strcmp(param, "multicast_fast_leave") == 0)
		m2u_fast_leave = value;
	else
		m2u_to_unicast = value;
	return 0;
}

static const bridge_port_m2u_ops_t m2u_ops = {
	m2u_get_mock, m2u_set_mock
};

static void
m2u_reset(int fast_leave, int to_unicast)
{
	int i;
	m2u_fast_leave = fast_leave;
	m2u_to_unicast = to_unicast;
	m2u_call_count = 0;
	for (i = 0; i < 8; ++i) {
		m2u_calls[i] = NULL;
		m2u_call_values[i] = 0;
		m2u_call_status[i] = 0;
		m2u_call_errno[i] = 0;
	}
}

static int
m2u_apply(int enabled, int *rollback_status, int *rollback_errno)
{
	return bridge_port_m2u_apply_with_ops(
		"eth2.35", enabled, &m2u_ops, rollback_status, rollback_errno);
}

static void
test_m2u_update_snapshots_both_flags_before_mutation(void)
{
	int rollback_status, rollback_errno;
	m2u_reset(0, 0);
	assert(m2u_apply(1, &rollback_status, &rollback_errno) == 0);
	assert(m2u_call_count == 4);
	assert(strcmp(m2u_calls[0], "get-fast") == 0);
	assert(strcmp(m2u_calls[1], "get-m2u") == 0);
	assert(strcmp(m2u_calls[2], "set-fast") == 0 && m2u_call_values[2] == 1);
	assert(strcmp(m2u_calls[3], "set-m2u") == 0 && m2u_call_values[3] == 1);
	assert(m2u_fast_leave == 1 && m2u_to_unicast == 1);
	assert(rollback_status == 0 && rollback_errno == 0);
}

static void
test_m2u_second_write_failure_restores_first_flag(void)
{
	int rollback_status, rollback_errno;
	m2u_reset(0, 0);
	m2u_call_status[3] = -1;
	m2u_call_errno[3] = EIO;
	errno = 0;
	assert(m2u_apply(1, &rollback_status, &rollback_errno) == -1);
	assert(errno == EIO);
	assert(m2u_call_count == 6);
	assert(strcmp(m2u_calls[4], "set-m2u") == 0 && m2u_call_values[4] == 0);
	assert(strcmp(m2u_calls[5], "set-fast") == 0 && m2u_call_values[5] == 0);
	assert(m2u_fast_leave == 0 && m2u_to_unicast == 0);
	assert(rollback_status == 0 && rollback_errno == 0);
}

static void
test_m2u_rollback_failures_are_reported_without_losing_primary_errno(void)
{
	int rollback_status, rollback_errno;
	m2u_reset(0, 0);
	m2u_call_status[3] = -1;
	m2u_call_errno[3] = EIO;
	m2u_call_status[4] = -1;
	m2u_call_errno[4] = EBUSY;
	m2u_call_status[5] = -1;
	m2u_call_errno[5] = ENODEV;
	errno = 0;
	assert(m2u_apply(1, &rollback_status, &rollback_errno) == -1);
	assert(errno == EIO);
	assert(rollback_status == -1 && rollback_errno == EBUSY);
	assert(m2u_fast_leave == 1 && m2u_to_unicast == 0);
	assert(m2u_call_count == 6);
}

static void
test_m2u_first_write_failure_restores_attempted_flag(void)
{
	int rollback_status, rollback_errno;
	m2u_reset(0, 0);
	m2u_call_status[2] = -1;
	m2u_call_errno[2] = EPERM;
	errno = 0;
	assert(m2u_apply(1, &rollback_status, &rollback_errno) == -1);
	assert(errno == EPERM);
	assert(m2u_call_count == 4);
	assert(strcmp(m2u_calls[2], "set-fast") == 0 &&
	       m2u_call_values[2] == 1);
	assert(strcmp(m2u_calls[3], "set-fast") == 0 &&
	       m2u_call_values[3] == 0);
	assert(m2u_fast_leave == 0 && m2u_to_unicast == 0);
	assert(rollback_status == 0 && rollback_errno == 0);
}

static void
test_m2u_snapshot_failure_does_not_mutate_either_flag(void)
{
	int rollback_status, rollback_errno;
	m2u_reset(0, 0);
	m2u_call_status[1] = -1;
	m2u_call_errno[1] = EACCES;
	errno = 0;
	assert(m2u_apply(1, &rollback_status, &rollback_errno) == -1);
	assert(errno == EACCES);
	assert(m2u_call_count == 2);
	assert(m2u_fast_leave == 0 && m2u_to_unicast == 0);
}

static void
test_m2u_snapshot_rejects_non_boolean_flag_state(void)
{
	int rollback_status, rollback_errno;
	m2u_reset(2, 0);
	errno = 0;
	assert(m2u_apply(1, &rollback_status, &rollback_errno) == -1);
	assert(errno == EPROTO);
	assert(m2u_call_count == 2);
	assert(m2u_fast_leave == 2 && m2u_to_unicast == 0);
	assert(rollback_status == 0 && rollback_errno == 0);
}

static void
test_m2u_repeated_target_state_is_idempotent(void)
{
	int rollback_status, rollback_errno;
	m2u_reset(1, 1);
	assert(m2u_apply(1, &rollback_status, &rollback_errno) == 0);
	assert(m2u_call_count == 2);
	assert(m2u_fast_leave == 1 && m2u_to_unicast == 1);
}

struct bridge_batch_test_entry {
	int id;
	int status;
	int error_number;
};

struct bridge_batch_test_trace {
	int ids[4];
	unsigned int count;
};

static int
bridge_batch_test_rollback(void *opaque, void *context)
{
	struct bridge_batch_test_entry *entry =
		(struct bridge_batch_test_entry *)opaque;
	struct bridge_batch_test_trace *trace =
		(struct bridge_batch_test_trace *)context;

	assert(trace->count < 4);
	trace->ids[trace->count++] = entry->id;
	errno = entry->error_number;
	return entry->status;
}

static void
test_bridge_batch_rollback_reverse_and_first_error(void)
{
	struct bridge_batch_test_entry entries[3] = {
		{1, 0, 0}, {2, -1, EACCES}, {3, EBUSY, 0}
	};
	struct bridge_batch_test_trace trace = {{0}, 0};
	unsigned int failures = 0;
	int status;

	errno = 0;
	status = bridge_batch_rollback_reverse(
		entries, sizeof(entries[0]), 3, bridge_batch_test_rollback,
		&trace, &failures);
	assert(status == EBUSY && errno == EBUSY);
	assert(failures == 2 && trace.count == 3);
	assert(trace.ids[0] == 3 && trace.ids[1] == 2 && trace.ids[2] == 1);

	entries[2].status = -1;
	entries[2].error_number = ENOSPC;
	entries[1].status = EIO;
	entries[1].error_number = 0;
	trace.count = 0;
	failures = 0;
	errno = 0;
	status = bridge_batch_rollback_reverse(
		entries, sizeof(entries[0]), 3, bridge_batch_test_rollback,
		&trace, &failures);
	assert(status == ENOSPC && errno == ENOSPC);
	assert(failures == 2 && trace.count == 3);
	assert(trace.ids[0] == 3 && trace.ids[1] == 2 && trace.ids[2] == 1);

	assert(bridge_batch_rollback_reverse(
		NULL, sizeof(entries[0]), 0, bridge_batch_test_rollback,
		&trace, &failures) == 0);
	assert(bridge_batch_rollback_reverse(
		NULL, sizeof(entries[0]), 1, bridge_batch_test_rollback,
		&trace, &failures) == EINVAL);
}

int
main(void)
{
	int ifindices[BRIDGE_PORT_LIST_CAPACITY] = {0};
	int empty_list[1] = {0};

	expect_port_list_empty(ifindices, BRIDGE_PORT_LIST_CAPACITY, 1, "empty bridge inventory");
	expect_port_list_empty(NULL, BRIDGE_PORT_LIST_CAPACITY, -1, "unknown bridge inventory");
	expect_batch_membership_safe(0, 0, 0, 1, "attach not attempted");
	expect_batch_membership_safe(1, 1, 1, 1, "owned membership detached");
	expect_batch_membership_safe(1, 1, 0, 0, "owned membership detach failed");
	expect_batch_membership_safe(1, 0, 1, 0, "idempotent/pre-existing membership not owned");
	expect_batch_membership_safe(1, 0, 0, 0, "failed or ambiguous attach not assumed detached");
	expect_batch_bridge_removal(1, 1, 1, "created empty bridge can be removed");
	expect_batch_bridge_removal(0, 1, 0, "pre-existing bridge is preserved");
	expect_batch_bridge_removal(1, 0, 0, "created non-empty bridge is preserved");
	expect_batch_bridge_removal(1, -1, 0, "unknown bridge inventory is preserved");
	expect_existing_bridge_restore(1, 1, 1, 1, 1, "pre-existing bridge restored after safe detach");
	expect_existing_bridge_restore(0, 1, 1, 1, 0, "new bridge is not restored as pre-existing");
	expect_existing_bridge_restore(1, 0, 1, 1, 0, "previously-down bridge remains down");
	expect_existing_bridge_restore(1, 1, 0, 1, 0, "failed WAN-port detach keeps bridge down");
	expect_existing_bridge_restore(1, 1, 1, 0, 0, "failed VLAN-port detach keeps bridge down");
	expect_bridge_port_isolation_value(0, 2, 0, "none mode clears stale WAN isolate_mode");
	expect_bridge_port_isolation_value(1, 2, 0, "non-between mode clears stale WAN isolate_mode");
	expect_bridge_port_isolation_value(2, 2, 1, "between mode enables WAN isolate_mode");
	expect_bridge_port_isolation_value(7, 2, 0, "unexpected non-between value does not isolate ports");
	expect_port_list_empty(empty_list, 1, 1, "single empty port inventory");

	ifindices[0] = 3;
	ifindices[17] = 22;
	ifindices[BRIDGE_PORT_LIST_CAPACITY - 1] = 1024;

	expect_membership(ifindices, BRIDGE_PORT_LIST_CAPACITY, 3, 1, "first bridge port");
	expect_membership(ifindices, BRIDGE_PORT_LIST_CAPACITY, 22, 1, "middle bridge port");
	expect_membership(ifindices, BRIDGE_PORT_LIST_CAPACITY, 1024, 1, "last bridge port");
	expect_membership(ifindices, BRIDGE_PORT_LIST_CAPACITY, 99, 0, "different interface");
	expect_membership(ifindices, 0, 3, 0, "empty port list");
	expect_membership(NULL, BRIDGE_PORT_LIST_CAPACITY, 3, 0, "missing port list");
	expect_membership(ifindices, BRIDGE_PORT_LIST_CAPACITY, 0, 0, "zero interface index");
	expect_membership(ifindices, BRIDGE_PORT_LIST_CAPACITY, -1, 0, "negative interface index");

	/* Only a real ENODEV may mean that the candidate bridge port is absent. */
	expect_ifindex_lookup_status(0, EIO, 0, "successful interface lookup");
	expect_ifindex_lookup_status(-1, ENODEV, -ENODEV, "missing interface");
	expect_ifindex_lookup_status(-1, EACCES, -1, "interface lookup permission failure");
	expect_ifindex_lookup_status(-1, EPERM, -1, "interface lookup operation not permitted");
	expect_ifindex_lookup_status(-1, EIO, -1, "interface lookup I/O failure");
	expect_ifindex_lookup_status(-1, EBUSY, -1, "interface lookup transient failure");

	/* A concurrent detach satisfies bridge state without transferring cleanup ownership. */
	assert(bridge_membership_race_is_idempotent(0, EINVAL));
	assert(bridge_membership_request_satisfied(0, 0));
	assert(bridge_cleanup_detach_was_performed(0));
	assert(!bridge_cleanup_detach_was_performed(-1));
	assert(!bridge_cleanup_detach_was_performed(EINVAL));

	/* The requested membership state is idempotent in both directions. */
	expect_membership_request(1, 1, 1, "add already present");
	expect_membership_request(1, 0, 0, "add missing");
	expect_membership_request(1, -1, 0, "add unknown inventory");
	expect_membership_request(0, 0, 1, "delete already absent");
	expect_membership_request(0, 1, 0, "delete still present");
	expect_membership_request(0, -1, 0, "delete unknown inventory");
	expect_membership_change(1, 0, 0, 1, "new add owns membership change");
	expect_membership_change(1, 1, 0, 0, "already-attached add owns no change");
	expect_membership_change(1, 0, -1, 0, "failed add owns no change");
	expect_membership_change(0, 1, 0, 1, "new delete owns membership change");
	expect_membership_change(0, 0, 0, 0, "already-absent delete owns no change");
	expect_membership_change(0, 1, -1, 0, "failed delete owns no change");
	expect_membership_change(1, -1, 0, 0, "unknown add inventory owns no change");
	expect_membership_change(0, 2, 0, 0, "invalid membership inventory owns no change");
	expect_membership_race(1, EBUSY, 1, "duplicate add race");
	expect_membership_race(0, EINVAL, 1, "duplicate delete race");
	expect_membership_race(1, EINVAL, 0, "add unexpected EINVAL");
	expect_membership_race(0, EBUSY, 0, "delete unexpected EBUSY");

	expect_membership_retry_errno(-1, EBUSY, EACCES, EACCES,
				    "failed membership recheck errno wins");
	expect_membership_retry_errno(-1, EINVAL, 0, EIO,
				    "missing recheck errno becomes EIO");
	expect_membership_retry_errno(0, EBUSY, EACCES, EBUSY,
				    "successful unsatisfied recheck keeps add errno");
	expect_membership_retry_errno(1, EINVAL, EIO, EINVAL,
				    "successful unsatisfied recheck keeps delete errno");
	expect_membership_retry_errno(0, 0, EIO, EIO,
				    "missing operation errno becomes EIO");

	expect_remove_vlan(0, "eth2.35", "br0", 0, "removal disabled");
	expect_remove_vlan(1, "br0", "br0", 0, "LAN bridge preserved");
	expect_remove_vlan(1, "eth2", "br0", 0, "physical port preserved");
	expect_remove_vlan(1, "eth2.35", "br0", 1, "VLAN port selected");
	expect_remove_vlan(1, NULL, "br0", 0, "missing interface name");
	expect_remove_vlan(1, "", "br0", 0, "empty interface name");

	if (bridge_cleanup_should_set_interface_down(0, 1) != 0 ||
	    bridge_cleanup_should_set_interface_down(1, 0) != 0 ||
	    bridge_cleanup_should_set_interface_down(1, 1) != 1) {
		fprintf(stderr, "bridge cleanup down-flag policy mismatch\n");
		return 1;
	}
	if (bridge_cleanup_status_update(0, 0) != 0 ||
	    bridge_cleanup_status_update(0, -1) != -1 ||
	    bridge_cleanup_status_update(-1, 0) != -1) {
		fprintf(stderr, "bridge cleanup error aggregation mismatch\n");
		return 1;
	}

	if (!bridge_cleanup_missing_interface_is_success(-1, ENODEV) ||
	    bridge_cleanup_missing_interface_is_success(-1, EACCES) ||
	    bridge_cleanup_missing_interface_is_success(-1, EIO) ||
	    bridge_cleanup_missing_interface_is_success(0, ENODEV)) {
		fprintf(stderr, "bridge cleanup vanished-interface policy mismatch\\n");
		return 1;
	}

	/* Rollback must not delete a VLAN unless this call created it and */
	/* the bridge membership is known to be detached. */
	if (!bridge_rollback_can_remove_created_vlan(1, 1) ||
	    bridge_rollback_can_remove_created_vlan(0, 1) ||
	    bridge_rollback_can_remove_created_vlan(1, 0)) {
		fprintf(stderr, "bridge rollback VLAN ownership gate mismatch\n");
		return 1;
	}
	if (!bridge_rollback_can_restore_interface(1, 1) ||
	    bridge_rollback_can_restore_interface(0, 1) ||
	    bridge_rollback_can_restore_interface(1, 0)) {
		fprintf(stderr, "bridge rollback interface-state gate mismatch\n");
		return 1;
	}

	test_bridge_batch_rollback_reverse_and_first_error();
	test_m2u_update_snapshots_both_flags_before_mutation();
	test_m2u_second_write_failure_restores_first_flag();
	test_m2u_first_write_failure_restores_attempted_flag();
	test_m2u_rollback_failures_are_reported_without_losing_primary_errno();
	test_m2u_snapshot_failure_does_not_mutate_either_flag();
	test_m2u_repeated_target_state_is_idempotent();
	test_m2u_snapshot_rejects_non_boolean_flag_state();

	puts("Bridge membership and teardown policy regression: PASS");
	return 0;
}
