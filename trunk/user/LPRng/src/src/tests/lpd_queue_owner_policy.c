#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>

#include "lpd_queue_owner_policy.h"

static void
test_record_preserves_legacy_pid_prefix(void)
{
	char record[64];

	assert(lpd_queue_owner_record_format(record, sizeof(record),
					     (pid_t)1234, 987654321ULL) > 0);
	assert(strcmp(record, "1234 987654321") == 0);
}

static void
test_invalid_pid_and_start_time_are_rejected(void)
{
	char record[64];

	errno = 0;
	assert(lpd_queue_owner_record_format(record, sizeof(record),
					     (pid_t)0, 1ULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(lpd_queue_owner_record_format(record, sizeof(record),
					     (pid_t)1, 1ULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(lpd_queue_owner_record_format(record, sizeof(record),
					     (pid_t)-1, 1ULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(lpd_queue_owner_record_format(record, sizeof(record),
					     (pid_t)1234, 0ULL) == -1);
	assert(errno == EINVAL);
}

static void
test_format_bounds_and_null_arguments(void)
{
	char record[8];

	errno = 0;
	assert(lpd_queue_owner_record_format(record, sizeof(record),
					     (pid_t)123456, 123456789ULL) == -1);
	assert(errno == EOVERFLOW);
	assert(record[0] == '\0');
	errno = 0;
	assert(lpd_queue_owner_record_format(NULL, 8, (pid_t)2, 1ULL) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(lpd_queue_owner_record_format(record, 0, (pid_t)2, 1ULL) == -1);
	assert(errno == EINVAL);
}

static void
test_process_presence_keeps_unknown_distinct_from_absent(void)
{
	errno = EBUSY;
	assert(lpd_queue_owner_presence_pid(PROCESS_PRESENCE_UNKNOWN, 1234) == -1);
	assert(errno == EBUSY);
	errno = 0;
	assert(lpd_queue_owner_presence_pid(PROCESS_PRESENCE_UNKNOWN, 0) == -1);
	assert(errno == EIO);
	assert(lpd_queue_owner_presence_pid(PROCESS_PRESENCE_ABSENT, 1234) == 0);
	assert(errno == 0);
	assert(lpd_queue_owner_presence_pid(PROCESS_PRESENCE_RUNNING, 1234) == 1234);
	assert(errno == 0);
	assert(lpd_queue_owner_presence_pid(PROCESS_PRESENCE_RUNNING, 1) == -1);
	assert(errno == EPROTO);
	errno = 0;
	assert(lpd_queue_owner_presence_pid((enum process_presence)99, 1234) == -1);
	assert(errno == EINVAL);
}

static void
test_recorded_job_owner_requires_exact_pid_generation(void)
{
	assert(lpd_queue_owner_generation_matches((pid_t)1234, (pid_t)1234,
		987654321ULL, (pid_t)1234, 987654321ULL) == 1);
	assert(lpd_queue_owner_generation_matches((pid_t)1234, (pid_t)1234,
		987654321ULL, (pid_t)1234, 987654322ULL) == 0);
	assert(errno == ESRCH);
	assert(lpd_queue_owner_generation_matches((pid_t)1234, (pid_t)4321,
		987654321ULL, (pid_t)1234, 987654321ULL) == -1);
	assert(errno == EPROTO);
	assert(lpd_queue_owner_generation_matches((pid_t)1, (pid_t)1,
		987654321ULL, (pid_t)1, 987654321ULL) == -1);
	assert(errno == EINVAL);
	assert(lpd_queue_owner_generation_matches((pid_t)1234, (pid_t)1234,
		0ULL, (pid_t)1234, 987654321ULL) == -1);
	assert(errno == EINVAL);
}


int
main(void)
{	test_process_presence_keeps_unknown_distinct_from_absent();
	test_recorded_job_owner_requires_exact_pid_generation();

	test_record_preserves_legacy_pid_prefix();
	test_invalid_pid_and_start_time_are_rejected();
	test_format_bounds_and_null_arguments();
	puts("LPRng queue-owner PID-generation record regression: PASS");
	return 0;
}
