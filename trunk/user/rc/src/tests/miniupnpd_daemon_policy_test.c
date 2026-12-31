#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <signal.h>
#include <string.h>

#include "miniupnpd_daemon_policy.h"
#include "miniupnpd_lan_interface_policy.h"


struct miniupnpd_fake_signal {
	const enum process_presence *states;
	size_t state_count;
	size_t next_state;
	int validation_error;
	int signal_error;
	pid_t signal_error_pid;
	int signal_attempt_count;
	int signal_count;
	pid_t signalled_pids[4];
	int signalled_signals[4];
};

static enum process_presence
miniupnpd_fake_validate(void *context, const struct process_identity *identity)
{
	struct miniupnpd_fake_signal *fake = (struct miniupnpd_fake_signal *)context;
	assert(identity != NULL && identity->pid > 0);
	if (fake->next_state >= fake->state_count) {
		errno = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (fake->states[fake->next_state] == PROCESS_PRESENCE_UNKNOWN)
		errno = fake->validation_error ? fake->validation_error : EIO;
	return fake->states[fake->next_state++];
}

static int
miniupnpd_fake_send(void *context, pid_t pid, int signal_number)
{
	struct miniupnpd_fake_signal *fake = (struct miniupnpd_fake_signal *)context;
	fake->signal_attempt_count++;
	if (fake->signal_error &&
	    (!fake->signal_error_pid || fake->signal_error_pid == pid)) {
		errno = fake->signal_error;
		return -1;
	}
	assert(fake->signal_count < 4);
	fake->signalled_pids[fake->signal_count] = pid;
	fake->signalled_signals[fake->signal_count] = signal_number;
	fake->signal_count++;
	return 0;
}

static void
miniupnpd_test_presence_policy(void)
{
	assert(miniupnpd_start_allowed(PROCESS_PRESENCE_ABSENT));
	assert(!miniupnpd_start_allowed(PROCESS_PRESENCE_RUNNING));
	assert(!miniupnpd_start_allowed(PROCESS_PRESENCE_UNKNOWN));
	assert(!miniupnpd_start_allowed((enum process_presence)7));
	assert(miniupnpd_action_for_presence(PROCESS_PRESENCE_ABSENT, 1) ==
	       MINIUPNPD_DAEMON_START);
	assert(miniupnpd_action_for_presence(PROCESS_PRESENCE_ABSENT, 0) ==
	       MINIUPNPD_DAEMON_SKIP);
	assert(miniupnpd_action_for_presence(PROCESS_PRESENCE_RUNNING, 1) ==
	       MINIUPNPD_DAEMON_NOTIFY);
	assert(miniupnpd_action_for_presence(PROCESS_PRESENCE_RUNNING, 0) ==
	       MINIUPNPD_DAEMON_NOTIFY);
	assert(miniupnpd_action_for_presence(PROCESS_PRESENCE_UNKNOWN, 1) ==
	       MINIUPNPD_DAEMON_ABORT);
	assert(miniupnpd_action_for_presence(PROCESS_PRESENCE_UNKNOWN, 0) ==
	       MINIUPNPD_DAEMON_ABORT);
	assert(miniupnpd_action_for_presence((enum process_presence)7, 1) ==
	       MINIUPNPD_DAEMON_ABORT);
	assert(miniupnpd_action_for_presence(PROCESS_PRESENCE_ABSENT, -1) ==
	       MINIUPNPD_DAEMON_ABORT);
	assert(miniupnpd_action_for_presence(PROCESS_PRESENCE_ABSENT, 2) ==
	       MINIUPNPD_DAEMON_ABORT);
	assert(miniupnpd_presence_error(PROCESS_PRESENCE_RUNNING, 0) == 0);
	assert(miniupnpd_presence_error(PROCESS_PRESENCE_ABSENT, 0) == 0);
	assert(miniupnpd_presence_error(PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	assert(miniupnpd_presence_error(PROCESS_PRESENCE_UNKNOWN, 0) == EIO);
	assert(miniupnpd_presence_error((enum process_presence)7, 0) == EINVAL);
}

static void
miniupnpd_test_lifecycle_status_preserves_errno(void)
{
	/* Positive API statuses are authoritative over stale errno. */
	assert(miniupnpd_operation_errno(ENOSPC, EACCES) == ENOSPC);
	assert(miniupnpd_operation_errno(ENOSPC, 0) == ENOSPC);
	/* Negative service-lifecycle results retain their operation errno. */
	assert(miniupnpd_operation_errno(-1, EPERM) == EPERM);
	assert(miniupnpd_operation_errno(-2, EACCES) == EACCES);
	assert(miniupnpd_operation_errno(-3, 0) == EIO);
	assert(miniupnpd_operation_errno(0, EACCES) == 0);

	/*
	 * Lock acquisition failures are logged before returning. Simulate the
	 * logger clobbering errno and verify the public wrapper restores it.
	 */
	{
		int lock_errno, lock_status;

		errno = EBUSY;
		lock_errno = errno > 0 ? errno : EIO;
		errno = EBADF;
		lock_status = miniupnpd_lock_failure_restore_errno(lock_errno);
		assert(lock_status == EBUSY && errno == EBUSY);

		/* Missing errno is normalized to EIO and restored after diagnostics. */
		errno = 0;
		lock_errno = errno > 0 ? errno : EIO;
		errno = EBADF;
		lock_status = miniupnpd_lock_failure_restore_errno(lock_errno);
		assert(lock_status == EIO && errno == EIO);
	}
}

static void
miniupnpd_test_identity_bound_signal(void)
{
	struct process_identity identities[2];
	struct process_snapshot snapshot;
	struct miniupnpd_fake_signal fake;
	const enum process_presence running[] = {
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING
	};
	const enum process_presence unknown_preflight[] = {
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_UNKNOWN
	};
	const enum process_presence unknown_revalidate[] = {
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_UNKNOWN
	};
	const enum process_presence all_vanished[] = {
		PROCESS_PRESENCE_RUNNING, PROCESS_PRESENCE_RUNNING,
		PROCESS_PRESENCE_ABSENT, PROCESS_PRESENCE_ABSENT
	};

	memset(identities, 0, sizeof(identities));
	identities[0].pid = 101;
	identities[1].pid = 202;
	memset(&snapshot, 0, sizeof(snapshot));
	snapshot.state = PROCESS_PRESENCE_RUNNING;
	snapshot.items = identities;
	snapshot.count = 2;

	memset(&fake, 0, sizeof(fake));
	fake.states = running;
	fake.state_count = 4;
	assert(miniupnpd_signal_snapshot(&snapshot, SIGUSR1,
					 miniupnpd_fake_validate,
					 miniupnpd_fake_send, &fake) == 0);
	assert(fake.next_state == 4 && fake.signal_count == 2);
	assert(fake.signalled_pids[0] == 101 && fake.signalled_pids[1] == 202);
	assert(fake.signalled_signals[0] == SIGUSR1 &&
	       fake.signalled_signals[1] == SIGUSR1);

	memset(&fake, 0, sizeof(fake));
	fake.states = unknown_preflight;
	fake.state_count = 2;
	fake.validation_error = EACCES;
	errno = 0;
	assert(miniupnpd_signal_snapshot(&snapshot, SIGUSR1,
					 miniupnpd_fake_validate,
					 miniupnpd_fake_send, &fake) == -1);
	assert(errno == EACCES && fake.signal_count == 0);

	memset(&fake, 0, sizeof(fake));
	fake.states = unknown_revalidate;
	fake.state_count = 4;
	fake.validation_error = EPERM;
	errno = 0;
	assert(miniupnpd_signal_snapshot(&snapshot, SIGUSR1,
					 miniupnpd_fake_validate,
					 miniupnpd_fake_send, &fake) == -1);
	assert(errno == EPERM && fake.signal_count == 1);

	memset(&fake, 0, sizeof(fake));
	fake.states = all_vanished;
	fake.state_count = 4;
	errno = 0;
	assert(miniupnpd_signal_snapshot(&snapshot, SIGUSR1,
					 miniupnpd_fake_validate,
					 miniupnpd_fake_send, &fake) == -1);
	assert(errno == ESRCH && fake.signal_attempt_count == 0 &&
	       fake.signal_count == 0);

	memset(&fake, 0, sizeof(fake));
	fake.states = running;
	fake.state_count = 4;
	fake.signal_error = ESRCH;
	errno = 0;
	assert(miniupnpd_signal_snapshot(&snapshot, SIGUSR1,
					 miniupnpd_fake_validate,
					 miniupnpd_fake_send, &fake) == -1);
	assert(errno == ESRCH && fake.signal_attempt_count == 2 &&
	       fake.signal_count == 0);

	/* One stale generation is harmless when a later live instance accepts
	 * the refresh; only an all-ESRCH snapshot is a failed notification. */
	memset(&fake, 0, sizeof(fake));
	fake.states = running;
	fake.state_count = 4;
	fake.signal_error = ESRCH;
	fake.signal_error_pid = 101;
	assert(miniupnpd_signal_snapshot(&snapshot, SIGUSR1,
					 miniupnpd_fake_validate,
					 miniupnpd_fake_send, &fake) == 0);
	assert(fake.signal_attempt_count == 2 && fake.signal_count == 1 &&
	       fake.signalled_pids[0] == 202);

	memset(&fake, 0, sizeof(fake));
	fake.states = running;
	fake.state_count = 4;
	fake.signal_error = EPERM;
	errno = 0;
	assert(miniupnpd_signal_snapshot(&snapshot, SIGUSR1,
					 miniupnpd_fake_validate,
					 miniupnpd_fake_send, &fake) == -1);
	assert(errno == EPERM && fake.signal_count == 0);

	errno = 0;
	assert(miniupnpd_signal_snapshot(&snapshot, SIGTERM,
					 miniupnpd_fake_validate,
					 miniupnpd_fake_send, &fake) == -1);
	assert(errno == EINVAL);
}

static void
miniupnpd_test_checked_service_integer_reads(void)
{
	int value = 77;

	assert(miniupnpd_nvram_int_status(1, 0, "1", 0, &value) == 0);
	assert(value == 1);
	assert(miniupnpd_nvram_int_status(1, 0, "  -2 \t", 0, &value) == 0);
	assert(value == -2);
	assert(miniupnpd_nvram_int_status(1, 0, "", 0, &value) == 0);
	assert(value == 0);
	assert(miniupnpd_nvram_int_status(0, 0, NULL, 0, &value) == 0);
	assert(value == 0);
	assert(miniupnpd_nvram_int_status(0, 0, NULL, 7, &value) == 0);
	assert(value == 7);

	value = 77;
	assert(miniupnpd_nvram_int_status(-1, EACCES, NULL, 0, &value) == EACCES);
	assert(value == 77);
	assert(miniupnpd_nvram_int_status(-1, 0, NULL, 0, &value) == EIO);
	assert(value == 77);
	assert(miniupnpd_nvram_int_status(0, 0, "1", 0, &value) == EIO);
	assert(value == 77);
	assert(miniupnpd_nvram_int_status(1, 0, NULL, 0, &value) == EIO);
	assert(value == 77);
	assert(miniupnpd_nvram_int_status(2, 0, "1", 0, &value) == EIO);
	assert(value == 77);
	assert(miniupnpd_nvram_int_status(1, 0, "1junk", 0, &value) == EINVAL);
	assert(value == 77);
	assert(miniupnpd_nvram_int_status(1, 0, "999999999999999999999", 0,
					 &value) == ERANGE);
	assert(value == 77);
	assert(miniupnpd_nvram_int_status(1, 0, "2147483648", 0, &value) == ERANGE);
	assert(value == 77);
	assert(miniupnpd_nvram_int_status(1, 0, "1", 0, NULL) == EINVAL);
}

static void
miniupnpd_test_checked_bridge_mode_reads(void)
{
	int bridged = 77;

	assert(miniupnpd_nvram_bridge_status(1, 0, "IP_Bridged", &bridged) == 0);
	assert(bridged == 1);
	assert(miniupnpd_nvram_bridge_status(1, 0, "IP_Routed", &bridged) == 0);
	assert(bridged == 0);
	assert(miniupnpd_nvram_bridge_status(0, 0, NULL, &bridged) == 0);
	assert(bridged == 0);

	bridged = 77;
	assert(miniupnpd_nvram_bridge_status(-1, EPERM, NULL, &bridged) == EPERM);
	assert(bridged == 77);
	assert(miniupnpd_nvram_bridge_status(-1, 0, NULL, &bridged) == EIO);
	assert(bridged == 77);
	assert(miniupnpd_nvram_bridge_status(0, 0, "stale", &bridged) == EIO);
	assert(bridged == 77);
	assert(miniupnpd_nvram_bridge_status(1, 0, NULL, &bridged) == EIO);
	assert(bridged == 77);
	assert(miniupnpd_nvram_bridge_status(2, 0, "IP_Bridged", &bridged) == EIO);
	assert(bridged == 77);
	assert(miniupnpd_nvram_bridge_status(1, 0, "IP_Bridged", NULL) == EINVAL);
}

static void
miniupnpd_test_checked_update_decision(void)
{
	int should_stop = 77;

	assert(miniupnpd_update_status(0, 1, 0, 1, 0, 0,
				       &should_stop) == 0);
	assert(should_stop == 0);
	assert(miniupnpd_update_status(0, 0, 0, 1, 0, 0,
				       &should_stop) == 0);
	assert(should_stop == 1);
	assert(miniupnpd_update_status(0, 1, 0, 1, 0, 1,
				       &should_stop) == 0);
	assert(should_stop == 1);

	should_stop = 77;
	assert(miniupnpd_update_status(EACCES, 1, 0, 1, 0, 0,
				       &should_stop) == EACCES);
	assert(should_stop == 77);
	assert(miniupnpd_update_status(0, 1, EIO, 1, 0, 0,
				       &should_stop) == EIO);
	assert(should_stop == 77);
	assert(miniupnpd_update_status(0, 1, 0, 1, EPERM, 0,
				       &should_stop) == EPERM);
	assert(should_stop == 77);
	assert(miniupnpd_update_status(0, 1, 0, 1, 0, 0, NULL) == EINVAL);
}

static void
miniupnpd_test_update_desired_state(void)
{
	assert(!miniupnpd_update_should_stop(1, 1, 0));
	assert(miniupnpd_update_should_stop(0, 1, 0));
	assert(miniupnpd_update_should_stop(1, 0, 0));
	assert(miniupnpd_update_should_stop(1, 1, 1));
	assert(miniupnpd_update_should_stop(0, 0, 0));
}

static void
miniupnpd_test_failed_start_rollback_policy(void)
{
	assert(!miniupnpd_failed_start_may_leave_daemon(PROCESS_PRESENCE_ABSENT));
	assert(miniupnpd_failed_start_may_leave_daemon(PROCESS_PRESENCE_RUNNING));
	assert(miniupnpd_failed_start_may_leave_daemon(PROCESS_PRESENCE_UNKNOWN));
	assert(miniupnpd_failed_start_may_leave_daemon((enum process_presence)7));
}

static void
test_miniupnpd_lan_interface_readiness_policy(void)
{
	const uint32_t lan_ipv4 = 0xc0a80101U;
	assert(miniupnpd_lan_interface_index_status(3, 0) ==
	       MINIUPNPD_LAN_INTERFACE_READY);
	assert(miniupnpd_lan_interface_index_status(0, ENODEV) ==
	       MINIUPNPD_LAN_INTERFACE_MISSING);
	assert(miniupnpd_lan_interface_index_status(0, ENXIO) ==
	       MINIUPNPD_LAN_INTERFACE_MISSING);
	assert(miniupnpd_lan_interface_index_status(0, EACCES) ==
	       MINIUPNPD_LAN_INTERFACE_UNAVAILABLE);
	assert(miniupnpd_lan_interface_index_status(0, EPERM) ==
	       MINIUPNPD_LAN_INTERFACE_UNAVAILABLE);
	assert(miniupnpd_lan_interface_index_status(0, EIO) ==
	       MINIUPNPD_LAN_INTERFACE_UNAVAILABLE);
	assert(miniupnpd_lan_interface_index_status(0, 0) ==
	       MINIUPNPD_LAN_INTERFACE_UNAVAILABLE);


	assert(miniupnpd_lan_ifname_is_valid("br0"));
	assert(!miniupnpd_lan_ifname_is_valid(NULL));
	assert(!miniupnpd_lan_ifname_is_valid(""));
	assert(!miniupnpd_lan_ifname_is_valid("abcdefghijklmnop"));
	assert(!miniupnpd_lan_ifname_is_valid("br0/eth0"));

	assert(miniupnpd_lan_interface_readiness_status(
		"br0", 1, IFF_UP, 1, lan_ipv4, lan_ipv4) ==
		MINIUPNPD_LAN_INTERFACE_READY);
	assert(miniupnpd_lan_interface_readiness_status(
		"br0", 0, IFF_UP, 1, lan_ipv4, lan_ipv4) ==
		MINIUPNPD_LAN_INTERFACE_MISSING);
	assert(miniupnpd_lan_interface_readiness_status(
		"br0", 1, 0, 1, lan_ipv4, lan_ipv4) ==
		MINIUPNPD_LAN_INTERFACE_DOWN);
	assert(miniupnpd_lan_interface_readiness_status(
		"br0", 1, IFF_UP, 0, 0, lan_ipv4) ==
		MINIUPNPD_LAN_INTERFACE_NO_IPV4);
	assert(miniupnpd_lan_interface_readiness_status(
		"br0", 1, IFF_UP, 1, 0xc0a80102U, lan_ipv4) ==
		MINIUPNPD_LAN_INTERFACE_ADDRESS_MISMATCH);
	assert(miniupnpd_lan_interface_readiness_status(
		"br0", 1, IFF_UP, 1, lan_ipv4, 0) ==
		MINIUPNPD_LAN_INTERFACE_INVALID);
}

static void
test_miniupnpd_lan_interface_close_policy(void)
{
	assert(miniupnpd_lan_interface_cleanup_errno(EBUSY, -1, EBADF) == EBUSY);
	assert(miniupnpd_lan_interface_cleanup_errno(EFAULT, -1, EIO) == EFAULT);
	assert(miniupnpd_lan_interface_cleanup_errno(0, -1, EBADF) == EBADF);
	assert(miniupnpd_lan_interface_cleanup_errno(0, -1, 0) == EIO);
	assert(miniupnpd_lan_interface_cleanup_errno(0, 0, EBADF) == 0);
	assert(miniupnpd_lan_interface_close_readiness_status(
		MINIUPNPD_LAN_INTERFACE_READY, -1) == MINIUPNPD_LAN_INTERFACE_UNAVAILABLE);
	assert(miniupnpd_lan_interface_close_readiness_status(
		MINIUPNPD_LAN_INTERFACE_READY, 0) == MINIUPNPD_LAN_INTERFACE_READY);
	assert(miniupnpd_lan_interface_close_readiness_status(
		MINIUPNPD_LAN_INTERFACE_DOWN, -1) == MINIUPNPD_LAN_INTERFACE_DOWN);
	assert(miniupnpd_lan_interface_close_readiness_status(
		MINIUPNPD_LAN_INTERFACE_ADDRESS_MISMATCH, -1) ==
		MINIUPNPD_LAN_INTERFACE_ADDRESS_MISMATCH);
}

struct miniupnpd_fake_lan_snapshot {
	int begin_status;
	int begin_error;
	int end_status;
	int end_error;
	int fail_copy_number;
	int copy_count;
	int begin_count;
	int end_count;
	int opened;
};

static int
miniupnpd_fake_lan_snapshot_begin(void *context)
{
	struct miniupnpd_fake_lan_snapshot *fake =
		(struct miniupnpd_fake_lan_snapshot *)context;

	fake->begin_count++;
	if (fake->begin_status != 0) {
		if (fake->begin_error)
			errno = fake->begin_error;
		return fake->begin_status;
	}
	fake->opened = 1;
	return 0;
}

static int
miniupnpd_fake_lan_snapshot_copy(void *context, const char *name,
				 char *destination, size_t destination_size)
{
	struct miniupnpd_fake_lan_snapshot *fake =
		(struct miniupnpd_fake_lan_snapshot *)context;
	const char *value = NULL;

	assert(fake->opened);
	fake->copy_count++;
	if (fake->copy_count == fake->fail_copy_number) {
		errno = EIO;
		return -1;
	}
	if (strcmp(name, "lan_ipaddr") == 0)
		value = "192.168.50.1";
	else if (strcmp(name, "lan_netmask") == 0)
		value = "255.255.255.0";
	else if (strcmp(name, "lan_hwaddr") == 0)
		value = "00:11:22:aa:bb:cc";
	else if (strcmp(name, "lan_ifname") == 0)
		value = "br0";
	else
		return EINVAL;
	if (strlen(value) + 1 > destination_size)
		return ENOSPC;
	strcpy(destination, value);
	return 0;
}

static int
miniupnpd_fake_lan_snapshot_end(void *context)
{
	struct miniupnpd_fake_lan_snapshot *fake =
		(struct miniupnpd_fake_lan_snapshot *)context;

	assert(fake->opened);
	fake->end_count++;
	fake->opened = 0;
	if (fake->end_status != 0) {
		if (fake->end_error)
			errno = fake->end_error;
		return fake->end_status;
	}
	return 0;
}

static void
test_miniupnpd_lan_identity_snapshot_transaction(void)
{
	static const struct miniupnpd_lan_snapshot_ops ops = {
		miniupnpd_fake_lan_snapshot_begin,
		miniupnpd_fake_lan_snapshot_copy,
		miniupnpd_fake_lan_snapshot_end
	};
	struct miniupnpd_fake_lan_snapshot fake;
	char lan_addr[32], lan_mask[32], lan_hwaddr[32], lan_ifname[16];

	memset(&fake, 0, sizeof(fake));
	errno = 0;
	assert(miniupnpd_lan_identity_snapshot_with(
		&ops, &fake, lan_addr, sizeof(lan_addr),
		lan_mask, sizeof(lan_mask), lan_hwaddr, sizeof(lan_hwaddr),
		lan_ifname, sizeof(lan_ifname)) == 0);
	assert(fake.begin_count == 1 && fake.end_count == 1);
	assert(fake.copy_count == 4 && !fake.opened);
	assert(strcmp(lan_addr, "192.168.50.1") == 0);
	assert(strcmp(lan_mask, "255.255.255.0") == 0);
	assert(strcmp(lan_hwaddr, "00:11:22:aa:bb:cc") == 0);
	assert(strcmp(lan_ifname, "br0") == 0);

	/* A failed read still closes the transaction; the first error wins. */
	memset(&fake, 0, sizeof(fake));
	fake.fail_copy_number = 3;
	fake.end_status = -1;
	fake.end_error = EACCES;
	errno = 0;
	assert(miniupnpd_lan_identity_snapshot_with(
		&ops, &fake, lan_addr, sizeof(lan_addr),
		lan_mask, sizeof(lan_mask), lan_hwaddr, sizeof(lan_hwaddr),
		lan_ifname, sizeof(lan_ifname)) == EIO);
	assert(errno == EIO && fake.copy_count == 3);
	assert(fake.begin_count == 1 && fake.end_count == 1 && !fake.opened);

	/* A release failure is reported when all four reads succeeded. */
	memset(&fake, 0, sizeof(fake));
	fake.end_status = -1;
	fake.end_error = EACCES;
	errno = 0;
	assert(miniupnpd_lan_identity_snapshot_with(
		&ops, &fake, lan_addr, sizeof(lan_addr),
		lan_mask, sizeof(lan_mask), lan_hwaddr, sizeof(lan_hwaddr),
		lan_ifname, sizeof(lan_ifname)) == EACCES);
	assert(errno == EACCES && fake.copy_count == 4);
	assert(fake.begin_count == 1 && fake.end_count == 1 && !fake.opened);

	/* Positive errno-style begin status must not depend on errno being set. */
	memset(&fake, 0, sizeof(fake));
	fake.begin_status = EBUSY;
	errno = 0;
	assert(miniupnpd_lan_identity_snapshot_with(
		&ops, &fake, lan_addr, sizeof(lan_addr),
		lan_mask, sizeof(lan_mask), lan_hwaddr, sizeof(lan_hwaddr),
		lan_ifname, sizeof(lan_ifname)) == EBUSY);
	assert(errno == EBUSY && fake.copy_count == 0);
	assert(fake.begin_count == 1 && fake.end_count == 0 && !fake.opened);
}

static void
test_miniupnpd_lan_hwaddr_status(void)
{
	static const unsigned char expected[6] = {
		0x00, 0x11, 0x22, 0xaa, 0xbb, 0xcc
	};
	unsigned char actual[6];

	memset(actual, 0, sizeof(actual));
	assert(miniupnpd_lan_hwaddr_status("00:11:22:aa:bb:cc", actual) == 0);
	assert(memcmp(actual, expected, sizeof(expected)) == 0);

	memset(actual, 0xa5, sizeof(actual));
	assert(miniupnpd_lan_hwaddr_status(NULL, actual) == EINVAL);
	assert(actual[0] == 0xa5 && actual[5] == 0xa5);
	assert(miniupnpd_lan_hwaddr_status("", actual) == EINVAL);
	assert(actual[0] == 0xa5 && actual[5] == 0xa5);
	assert(miniupnpd_lan_hwaddr_status("00:11:22", actual) == EINVAL);
	assert(actual[0] == 0xa5 && actual[5] == 0xa5);
	assert(miniupnpd_lan_hwaddr_status("00:11:22:aa:bb:cg", actual) == EINVAL);
	assert(actual[0] == 0xa5 && actual[5] == 0xa5);
	assert(miniupnpd_lan_hwaddr_status("00-11-22-aa-bb-cc", actual) == EINVAL);
	assert(actual[0] == 0xa5 && actual[5] == 0xa5);
}

int
main(void)
{
	test_miniupnpd_lan_interface_readiness_policy();
	test_miniupnpd_lan_interface_close_policy();
	test_miniupnpd_lan_hwaddr_status();
	test_miniupnpd_lan_identity_snapshot_transaction();

	miniupnpd_test_presence_policy();
	miniupnpd_test_lifecycle_status_preserves_errno();
	miniupnpd_test_identity_bound_signal();
	miniupnpd_test_checked_service_integer_reads();
	miniupnpd_test_checked_bridge_mode_reads();
	miniupnpd_test_checked_update_decision();
	miniupnpd_test_update_desired_state();
	miniupnpd_test_failed_start_rollback_policy();

	assert(miniupnpd_start_policy_status(EIO, 0) == EIO);
	assert(miniupnpd_start_policy_status(EIO, 1) == EIO);
	assert(miniupnpd_start_policy_status(0, 0) == ESRCH);
	assert(miniupnpd_start_policy_status(0, 1) == 0);
	assert(miniupnpd_start_policy_status(0, 7) == 0);

	assert(miniupnpd_stop_policy_status(EIO, 0) == EIO);
	assert(miniupnpd_stop_policy_status(EIO, 1) == EIO);
	assert(miniupnpd_stop_policy_status(0, 1) == EBUSY);
	assert(miniupnpd_stop_policy_status(0, 0) == 0);
	assert(miniupnpd_stop_policy_status(-1, 0) == -1);

	puts("miniupnpd daemon lifecycle policy: PASS");
	return 0;
}
