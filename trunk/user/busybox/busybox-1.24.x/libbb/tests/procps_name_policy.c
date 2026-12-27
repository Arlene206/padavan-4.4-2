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
test_comm_and_argv_must_identify_the_same_process(void)
{
	char short_comm[] = "dropbear";
	char unrelated_comm[] = "worker";
	char fifteen_byte_comm[] = "abcdefghijklmno";
	char short_argv0[] = "/usr/sbin/dropbear\0-c\0/etc/dropbear.conf\0";
	char spoofed_argv0[] = "/usr/sbin/dropbear\0--fake\0";
	char spoofed_argv1[] = "/usr/bin/python\0/usr/sbin/dropbear\0";
	char executable_argv0[] = "/usr/sbin/abcdefghijklmno\0";
	char script_argv1[] = "/usr/bin/python\0/etc/scripts/abcdefghijklmno-helper\0";
	char unrelated_script_argv1[] = "/usr/bin/python\0/etc/scripts/other-helper\0";
	char malformed_argv[] = { '/', 'u', 's', 'r', '/', 's', 'b', 'i', 'n' };

	/* Short comm is exact, and argv[0] can corroborate the executable. */
	assert(procps_name_comm_argv_matches(
		short_comm, short_argv0, sizeof(short_argv0) - 1U,
		"dropbear") == 1);

	/* Neither argv[0] nor argv[1] can spoof an unrelated comm. */
	assert(procps_name_comm_argv_matches(
		unrelated_comm, spoofed_argv0, sizeof(spoofed_argv0) - 1U,
		"dropbear") == 0);
	assert(procps_name_comm_argv_matches(
		unrelated_comm, spoofed_argv1, sizeof(spoofed_argv1) - 1U,
		"dropbear") == 0);

	/* A full 15-byte comm is ambiguous; exact argv[0] resolves it. */
	assert(procps_name_comm_argv_matches(
		fifteen_byte_comm, executable_argv0,
		sizeof(executable_argv0) - 1U, "abcdefghijklmno") == 1);

	/* A longer script/app name needs the matching argv[1] basename. */
	assert(procps_name_comm_argv_matches(
		fifteen_byte_comm, script_argv1, sizeof(script_argv1) - 1U,
		"abcdefghijklmno-helper") == 1);
	assert(procps_name_comm_argv_matches(
		fifteen_byte_comm, unrelated_script_argv1,
		sizeof(unrelated_script_argv1) - 1U,
		"abcdefghijklmno-helper") == 0);

	/* A matching argv basename is insufficient when the comm prefix differs. */
	assert(procps_name_comm_argv_matches(
		unrelated_comm, executable_argv0,
		sizeof(executable_argv0) - 1U, "abcdefghijklmno") == 0);
	assert(procps_name_comm_argv_matches(
		fifteen_byte_comm, malformed_argv, sizeof(malformed_argv),
		"abcdefghijklmno-helper") == 0);
	assert(procps_name_comm_argv_matches(
		fifteen_byte_comm, NULL, 0, "abcdefghijklmno-helper") == 0);
	assert(procps_name_comm_argv_matches(
		fifteen_byte_comm, executable_argv0,
		sizeof(executable_argv0) - 1U, NULL) == 0);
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

static void
test_env_shebang_script_name_uses_argv2(void)
{
	char env_interpreter[] =
		"/usr/bin/env\0python3\0/etc/scripts/abcdefghijklmno-helper\0";
	char env_optional_argument_spoof[] =
		"/usr/bin/env\0abcdefghijklmno-helper\0/etc/scripts/other-helper\0";
	char other_interpreter_argv2[] =
		"/usr/bin/python3\0--debug\0/etc/scripts/abcdefghijklmno-helper\0";

	/* For #!/usr/bin/env python3, Linux places the script path at argv[2]. */
	assert(procps_name_comm_argv_matches(
		"abcdefghijklmno", env_interpreter,
		sizeof(env_interpreter) - 1U,
		"abcdefghijklmno-helper") == 1);

	/* env's argv[1] is an interpreter/option, not corroborating script identity. */
	assert(procps_name_comm_argv_matches(
		"abcdefghijklmno", env_optional_argument_spoof,
		sizeof(env_optional_argument_spoof) - 1U,
		"abcdefghijklmno-helper") == 0);

	/* argv[2] is not accepted for unrelated interpreter invocations. */
	assert(procps_name_comm_argv_matches(
		"abcdefghijklmno", other_interpreter_argv2,
		sizeof(other_interpreter_argv2) - 1U,
		"abcdefghijklmno-helper") == 0);
}


int
main(void)
{
	test_matching_snapshot_is_authorized();
	test_exec_or_generation_changes_are_skipped();
	test_argv0_execve_changes_are_skipped();
	test_comm_and_argv_must_identify_the_same_process();
	test_env_shebang_script_name_uses_argv2();
	test_ifplugd_interface_argument_matches();
	test_vanished_process_is_skipped();
	test_incomplete_reads_fail_closed();
	test_invalid_policy_inputs_fail_closed();
	puts("BusyBox process-name, argv-option and PID-generation policy regression: PASS");
	return 0;
}
