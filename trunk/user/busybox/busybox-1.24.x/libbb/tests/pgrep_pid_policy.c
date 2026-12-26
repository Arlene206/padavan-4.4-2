#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../procps_stat_policy.h"
#include "pgrep_pid_policy.h"

struct pgrep_read_script {
	const char *data;
	size_t length;
	size_t offset;
	size_t chunk;
	unsigned int calls;
	unsigned int fail_call;
	int fail_error;
};

static ssize_t pgrep_test_read(int fd, void *buffer,
                               size_t length, void *context)
{
	struct pgrep_read_script *script = context;

	(void)fd;
	size_t amount;

	script->calls++;
	if (script->fail_call != 0 && script->calls == script->fail_call) {
		errno = script->fail_error;
		return -1;
	}
	if (script->offset == script->length)
		return 0;
	amount = script->length - script->offset;
	if (amount > length)
		amount = length;
	if (script->chunk != 0 && amount > script->chunk)
		amount = script->chunk;
	memcpy(buffer, script->data + script->offset, amount);
	script->offset += amount;
	return (ssize_t)amount;
}

static void test_bounded_procfs_record_read(void)
{
	const char payload[] = "worker\0--config\0/tmp/service.conf";
	const char exact[] = "1234";
	const char oversized[] = "12345";
	const char interrupted[] = "abcdef";
	struct pgrep_read_script script;
	char buffer[64];
	size_t length;

	memset(&script, 0, sizeof(script));
	script.data = payload;
	script.length = sizeof(payload) - 1U;
	script.chunk = 3U;
	length = 0;
	assert(pgrep_pid_read_bounded_record_with(
		7, buffer, sizeof(buffer), &length, pgrep_test_read, &script) == 0);
	assert(length == sizeof(payload) - 1U);
	assert(memcmp(buffer, payload, length) == 0);
	assert(buffer[length] == '\0');
	assert(script.offset == script.length);
	assert(script.calls > 3U);
	assert(errno == 0);

	memset(&script, 0, sizeof(script));
	script.data = exact;
	script.length = sizeof(exact) - 1U;
	script.chunk = 2U;
	length = 99U;
	assert(pgrep_pid_read_bounded_record_with(
		7, buffer, sizeof(exact), &length, pgrep_test_read, &script) == 0);
	assert(length == sizeof(exact) - 1U);
	assert(memcmp(buffer, exact, length) == 0);
	assert(buffer[length] == '\0');

	memset(&script, 0, sizeof(script));
	script.data = oversized;
	script.length = sizeof(oversized) - 1U;
	script.chunk = 2U;
	length = 77U;
	assert(pgrep_pid_read_bounded_record_with(
		7, buffer, sizeof(exact), &length, pgrep_test_read, &script) == -1);
	assert(errno == EOVERFLOW);
	assert(length == 77U);

	memset(&script, 0, sizeof(script));
	script.data = interrupted;
	script.length = sizeof(interrupted) - 1U;
	script.chunk = 2U;
	script.fail_call = 2U;
	script.fail_error = EACCES;
	length = 55U;
	assert(pgrep_pid_read_bounded_record_with(
		7, buffer, sizeof(buffer), &length, pgrep_test_read, &script) == -1);
	assert(errno == EACCES);
	assert(length == 55U);
}

static void test_stat_identity_parser(void)
{
	char record[] = "123 (worker ) child) S 11 22 33 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 98765 0\n";
	char zero_record[] = "123 (worker ) child) S 11 22 33 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0\n";
	char comm[32];
	unsigned int ppid = 0, sid = 0;
	unsigned long long start_time = 0;

	assert(pgrep_stat_identity_parse(record, strlen(record), 123,
					 comm, sizeof(comm), &ppid, &sid,
					 &start_time) == 0);
	assert(strcmp(comm, "worker ) child") == 0);

	assert(ppid == 11);
	assert(sid == 33);
	assert(start_time == 98765UL);
	assert(errno == 0);

	/* pkill must reject a token the generic process listing parser can decode. */
	assert(pgrep_stat_identity_parse(zero_record, strlen(zero_record), 123,
					 comm, sizeof(comm), &ppid, &sid,
					 &start_time) == -1);
	assert(errno == EPROTO);

	assert(pgrep_stat_identity_parse(record, strlen(record), 124,
					 comm, sizeof(comm), &ppid, &sid,
					 &start_time) == -1);
	assert(errno == EPROTO);
	assert(pgrep_stat_identity_parse(record, strlen(record), 123,
					 comm, 0, &ppid, &sid,
					 &start_time) == -1);
	assert(errno == EINVAL);
}

static void test_candidate_result(void)
{
	assert(pgrep_pid_candidate_result(1, 1, 1, 1, 1, 1, 1, 0) == 1);
	assert(errno == 0);
	assert(pgrep_pid_candidate_result(1, 1, 1, 1, 1, 1, 0, 0) == 0);
	assert(errno == 0);

	/* execve/argv/comm/PPID/session changes invalidate old selection state. */
	assert(pgrep_pid_candidate_result(1, 1, 1, 1, 1, 0, 1, 0) == 0);
	assert(errno == 0);
	assert(pgrep_pid_candidate_result(1, 1, 0, 1, 1, 1, 1, 0) == 0);
	assert(errno == 0);
	assert(pgrep_pid_candidate_result(1, 0, 1, 1, 1, 1, 1, 0) == 0);
	assert(errno == 0);

	assert(pgrep_pid_candidate_result(1, -1, 1, 1, 1, 1, 1, EACCES) == -1);
	assert(errno == EACCES);
	assert(pgrep_pid_candidate_result(1, 1, 1, -1, 1, 1, 1, 0) == -1);
	assert(errno == EIO);
	assert(pgrep_pid_candidate_result(1, 1, 1, 1, 1, 2, 1, 0) == -1);
	assert(errno == EINVAL);
	assert(pgrep_pid_candidate_result(1, 0, -1, 1, 1, 1, 1, EACCES) == -1);
	assert(errno == EACCES);
}


static void test_start_time_selection_uses_process_age(void)
{
	/* No prior candidate always selects the first valid start-time sample. */
	assert(pgrep_pid_start_time_preferred(100UL, 0UL, 0, 1) == 1);
	assert(pgrep_pid_start_time_preferred(100UL, 0UL, 0, 0) == 1);

	/* Oldest means the smallest start_time, independent of PID traversal order. */
	assert(pgrep_pid_start_time_preferred(90UL, 100UL, 1, 1) == 1);
	assert(pgrep_pid_start_time_preferred(110UL, 100UL, 1, 1) == 0);

	/* Newest means the largest start_time, not the last enumerated PID. */
	assert(pgrep_pid_start_time_preferred(110UL, 100UL, 1, 0) == 1);
	/* The start-time counter must not wrap at 32-bit ULONG_MAX. */
	assert(pgrep_pid_start_time_preferred(
		4294967296ULL, 4294967295ULL, 1, 0) == 1);
	assert(pgrep_pid_start_time_preferred(
		4294967295ULL, 4294967296ULL, 1, 1) == 1);
	assert(pgrep_pid_start_time_preferred(90UL, 100UL, 1, 0) == 0);

	/* Equal clock ticks do not replace the first candidate. */
	assert(pgrep_pid_start_time_preferred(100UL, 100UL, 1, 1) == 0);
	assert(pgrep_pid_start_time_preferred(100UL, 100UL, 1, 0) == 0);

	errno = 0;
	assert(pgrep_pid_start_time_preferred(100UL, 0UL, 2, 1) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(pgrep_pid_start_time_preferred(100UL, 0UL, 0, 2) == -1);
	assert(errno == EINVAL);
}

static void test_scan_error_signal_gate(void)
{
	assert(pgrep_pid_scan_error_blocks_signal(0) == 0);
	assert(pgrep_pid_scan_error_blocks_signal(EIO) == 1);
	assert(pgrep_pid_scan_error_blocks_signal(EACCES) == 1);
}

static void test_kill_result_controls_pkills_exit_status(void)
{
	assert(pgrep_pid_signal_result(0, EPERM) == 1);
	assert(errno == 0);
	assert(pgrep_pid_signal_result(-1, EPERM) == 0);
	assert(errno == EPERM);
	assert(pgrep_pid_signal_result(-1, 0) == 0);
	assert(errno == EIO);
	assert(pgrep_pid_signal_result(1, 0) == -1);
	assert(errno == EINVAL);

	assert(pgrep_pid_signal_exit_status(0U) == 1);
	assert(pgrep_pid_signal_exit_status(1U) == 0);
	assert(pgrep_pid_signal_exit_status(2U) == 0);
}

int main(void)
{
	test_bounded_procfs_record_read();
	test_start_time_selection_uses_process_age();
	test_scan_error_signal_gate();
	test_stat_identity_parser();
	test_candidate_result();
	test_kill_result_controls_pkills_exit_status();
	puts("BusyBox pgrep oldest/newest selection, pkill current-command and PID-generation policy regression: PASS");
	return 0;
}
