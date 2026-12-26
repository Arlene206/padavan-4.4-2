#include <assert.h>
#include <errno.h>
#include <stdio.h>

#include "procps_name_policy.h"

static void
test_matching_snapshot_is_authorized(void)
{
	errno = EIO;
	assert(procps_name_match_decide(1, 1, 1, 1, 1, 0) == 1);
	assert(errno == 0);
}

static void
test_exec_or_generation_changes_are_skipped(void)
{
	assert(procps_name_match_decide(1, 0, 1, 1, 1, 0) == 0);
	assert(procps_name_match_decide(1, 1, 0, 1, 1, 0) == 0);
	assert(procps_name_match_decide(1, 1, 1, 0, 1, 0) == 0);
	/* PID start_time is stable across execve; the current-name predicate
	 * must independently reject an executable/argv change. */
	assert(procps_name_match_decide(1, 1, 1, 1, 0, 0) == 0);
	assert(errno == 0);
}

static void
test_argv0_execve_changes_are_skipped(void)
{
	/* mdev's discovery predicate is argv[0] basename, not comm. */
	assert(procps_name_match_decide(1, 1, 1, 0, 1, 0) == 0);
	assert(procps_name_match_decide(1, 1, 1, 1, 0, 0) == 0);
	assert(errno == 0);
}

static void
test_vanished_process_is_skipped(void)
{
	errno = EACCES;
	assert(procps_name_match_decide(0, 0, 0, 0, 0, 0) == 0);
	assert(errno == 0);
}

static void
test_incomplete_reads_fail_closed(void)
{
	assert(procps_name_match_decide(-1, 0, 0, 0, 0, EACCES) == -1);
	assert(errno == EACCES);
	assert(procps_name_match_decide(-1, 0, 0, 0, 0, 0) == -1);
	assert(errno == EIO);
}

static void
test_invalid_policy_inputs_fail_closed(void)
{
	assert(procps_name_match_decide(2, 1, 1, 1, 1, 0) == -1);
	assert(errno == EINVAL);
	assert(procps_name_match_decide(1, 2, 1, 1, 1, 0) == -1);
	assert(errno == EINVAL);
}

static void
test_ifplugd_interface_argument_matches(void)
{
	char symlink_invocation[] = "/sbin/ifplugd\0-n\0-i\0eth0\0";
	char attached_argument[] = "ifplugd\0-nieth0\0";
	char busybox_invocation[] = "/bin/busybox\0ifplugd\0-ieth1\0";
	char proc_self_exe_invocation[] = "/proc/self/exe\0ifplugd\0-i\0eth2\0";
	char default_interface[] = "ifplugd\0-n\0";
	char wrong_interface[] = "ifplugd\0-i\0eth1\0";
	char repeated_interface[] = "ifplugd\0-i\0eth1\0-i\0eth0\0";
	char option_value[] = "ifplugd\0-r\0-i\0action.sh\0";
	char after_positional[] = "ifplugd\0action\0-i\0eth1\0";
	char after_double_dash[] = "ifplugd\0--\0-i\0eth1\0";
	char malformed[] = { 'i', 'f', 'p', 'l', 'u', 'g', 'd' };

	assert(procps_argv_option_value_matches(
		symlink_invocation, sizeof(symlink_invocation) - 1U,
		"ifplugd", "-i", "eth0", "eth0") == 1);
	assert(procps_argv_option_value_matches(
		attached_argument, sizeof(attached_argument) - 1U,
		"ifplugd", "-i", "eth0", "eth0") == 1);
	assert(procps_argv_option_value_matches(
		busybox_invocation, sizeof(busybox_invocation) - 1U,
		"ifplugd", "-i", "eth1", "eth0") == 1);
	assert(procps_argv_option_value_matches(
		proc_self_exe_invocation, sizeof(proc_self_exe_invocation) - 1U,
		"ifplugd", "-i", "eth2", "eth0") == 1);
	assert(procps_argv_option_value_matches(
		default_interface, sizeof(default_interface) - 1U,
		"ifplugd", "-i", "eth0", "eth0") == 1);
	assert(procps_argv_option_value_matches(
		default_interface, sizeof(default_interface) - 1U,
		"ifplugd", "-i", "eth1", "eth0") == 0);
	assert(procps_argv_option_value_matches(
		wrong_interface, sizeof(wrong_interface) - 1U,
		"ifplugd", "-i", "eth0", "eth0") == 0);
	assert(procps_argv_option_value_matches(
		repeated_interface, sizeof(repeated_interface) - 1U,
		"ifplugd", "-i", "eth0", "eth0") == 1);
	assert(procps_argv_option_value_matches(
		option_value, sizeof(option_value) - 1U,
		"ifplugd", "-i", "eth0", "eth0") == 1);
	assert(procps_argv_option_value_matches(
		after_positional, sizeof(after_positional) - 1U,
		"ifplugd", "-i", "eth0", "eth0") == 1);
	assert(procps_argv_option_value_matches(
		after_double_dash, sizeof(after_double_dash) - 1U,
		"ifplugd", "-i", "eth0", "eth0") == 1);
	assert(procps_argv_option_value_matches(
		malformed, sizeof(malformed),
		"ifplugd", "-i", "eth0", "eth0") == -1);
	assert(errno == EPROTO);
}

int
main(void)
{
	test_matching_snapshot_is_authorized();
	test_exec_or_generation_changes_are_skipped();
	test_argv0_execve_changes_are_skipped();
	test_ifplugd_interface_argument_matches();
	test_vanished_process_is_skipped();
	test_incomplete_reads_fail_closed();
	test_invalid_policy_inputs_fail_closed();
	puts("BusyBox process-name, argv-option and PID-generation policy regression: PASS");
	return 0;
}
