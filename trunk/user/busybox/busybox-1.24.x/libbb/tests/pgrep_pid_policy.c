#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "../procps_stat_policy.h"
#include "pgrep_pid_policy.h"

static void test_stat_identity_parser(void)
{
	char record[] = "123 (worker ) child) S 11 22 33 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 98765 0\n";
	char comm[32];
	unsigned int ppid = 0, sid = 0;
	unsigned long start_time = 0;

	assert(pgrep_stat_identity_parse(record, strlen(record), 123,
					 comm, sizeof(comm), &ppid, &sid,
					 &start_time) == 0);
	assert(strcmp(comm, "worker ) child") == 0);
	assert(ppid == 11);
	assert(sid == 33);
	assert(start_time == 98765UL);
	assert(errno == 0);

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

int main(void)
{
	test_stat_identity_parser();
	test_candidate_result();
	puts("BusyBox pkill current-command and PID-generation policy regression: PASS");
	return 0;
}
