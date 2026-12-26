#include <assert.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include "openvpn_process_stop_policy.h"

static void
expect_pid(const char *text, size_t length, pid_t expected)
{
	pid_t pid = 0;
	assert(openvpn_process_stop_parse_pid(text, length, &pid) == 0);
	assert(pid == expected);
}

static void
expect_invalid(const char *text, size_t length, int expected_errno)
{
	pid_t pid = 0;
	errno = 0;
	assert(openvpn_process_stop_parse_pid(text, length, &pid) == -1);
	assert(errno == expected_errno);
}

int
main(void)
{
	expect_pid("4242", 4, (pid_t)4242);
	expect_pid("4242\n", 5, (pid_t)4242);
	expect_pid("00042\n", 6, (pid_t)42);
	expect_pid("2147483647", 10, (pid_t)INT_MAX);
	expect_invalid(NULL, 0, EINVAL);
	expect_invalid("", 0, EINVAL);
	expect_invalid("0", 1, EINVAL);
	expect_invalid("1\n", 2, EINVAL);
	expect_invalid("+42", 3, EINVAL);
	expect_invalid("-42", 3, EINVAL);
	expect_invalid("42 ", 3, EINVAL);
	expect_invalid("42\n\n", 4, EINVAL);
	expect_invalid("2147483648", 10, ERANGE);
	assert(openvpn_process_stop_result(PROCESS_PRESENCE_ABSENT, 0) == 0);
	assert(openvpn_process_stop_result(PROCESS_PRESENCE_RUNNING, 0) == -1);
	assert(openvpn_process_stop_result(PROCESS_PRESENCE_UNKNOWN, 0) == -1);
	assert(openvpn_process_stop_result(PROCESS_PRESENCE_ABSENT, EIO) == EIO);
	assert(openvpn_process_stop_result(PROCESS_PRESENCE_RUNNING, EPERM) == EPERM);

	/* Distinguish the other OpenVPN role from this missing PID authority. */
	{
		struct process_identity inventory_identity, other_identity;
		memset(&inventory_identity, 0, sizeof(inventory_identity));
		memset(&other_identity, 0, sizeof(other_identity));
		inventory_identity.pid = other_identity.pid = (pid_t)4242;
		inventory_identity.start_time = other_identity.start_time = 99;
		inventory_identity.argv0_hash = other_identity.argv0_hash = 11;
		inventory_identity.argv1_hash = other_identity.argv1_hash = 22;
		inventory_identity.argv2_hash =
			process_inventory_argument_hash("openvpn-srv", 11);
		other_identity.argv2_hash = inventory_identity.argv2_hash;
		strcpy(inventory_identity.comm, "openvpn");
		strcpy(other_identity.comm, "openvpn");
		assert(openvpn_process_stop_identity_matches_role(
			&inventory_identity, "openvpn-srv"));
		assert(!openvpn_process_stop_identity_matches_role(
			&inventory_identity, "openvpn-cli"));
		assert(openvpn_process_stop_missing_pidfile_other_identity_is_only_process(
			1, &inventory_identity, &other_identity));
		other_identity.argv2_hash =
			process_inventory_argument_hash("openvpn-cli", 11);
		assert(!openvpn_process_stop_missing_pidfile_other_identity_is_only_process(
			1, &inventory_identity, &other_identity));
		other_identity.argv2_hash = inventory_identity.argv2_hash;
		other_identity.start_time++;
		assert(!openvpn_process_stop_missing_pidfile_other_identity_is_only_process(
			1, &inventory_identity, &other_identity));
		other_identity.start_time--;
		assert(!openvpn_process_stop_missing_pidfile_other_identity_is_only_process(
			2, &inventory_identity, &other_identity));
		assert(!openvpn_process_stop_missing_pidfile_other_identity_is_only_process(
			1, &inventory_identity, NULL));
		assert(!openvpn_process_stop_missing_pidfile_other_identity_is_only_process(
			0, NULL, &other_identity));
	}

	errno = 0;
	assert(openvpn_process_stop_missing_pidfile_presence(
		PROCESS_PRESENCE_ABSENT, 0, 0) == PROCESS_PRESENCE_ABSENT);
	assert(errno == 0);
	errno = 0;
	assert(openvpn_process_stop_missing_pidfile_presence(
		PROCESS_PRESENCE_RUNNING, 0, 0) == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EAGAIN);
	errno = 0;
	assert(openvpn_process_stop_missing_pidfile_presence(
		PROCESS_PRESENCE_RUNNING, 0, 1) == PROCESS_PRESENCE_ABSENT);
	assert(errno == 0);
	errno = 0;
	assert(openvpn_process_stop_missing_pidfile_presence(
		PROCESS_PRESENCE_UNKNOWN, EACCES, 0) == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EACCES);
	errno = 0;
	assert(openvpn_process_stop_missing_pidfile_presence(
		PROCESS_PRESENCE_UNKNOWN, 0, 0) == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EIO);
	errno = 0;
	assert(openvpn_process_stop_missing_pidfile_presence(
		(enum process_presence)7, 0, 0) == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EINVAL);
	puts("OpenVPN numeric PID and fail-closed stop policy: PASS");
	return 0;
}
