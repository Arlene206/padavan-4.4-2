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


static void
test_generation_status_overrides_reused_numeric_pid_liveness(void)
{
	assert(lpd_queue_owner_is_active(1, 1, 0) == 1);
	/* A reused PID must not keep the old job marked as active. */
	assert(lpd_queue_owner_is_active(1, 0, 1) == 0);
	/* Malformed or unreadable identity remains active to avoid duplicates. */
	assert(lpd_queue_owner_is_active(1, -1, 0) == 1);
	assert(lpd_queue_owner_is_active(1, -1, 1) == 1);
}

static void
test_inconsistent_generation_pair_fails_closed(void)
{
	/* An identity paired with a missing, malformed or non-process PID is UNKNOWN. */
	assert(lpd_queue_owner_record_is_active(1, (pid_t)0, -1, 0) == 1);
	assert(lpd_queue_owner_record_is_active(1, (pid_t)1, -1, 0) == 1);
	assert(lpd_queue_owner_record_is_active(1, (pid_t)-1, -1, 0) == 1);
	/* A valid generation still distinguishes a reused PID from its owner. */
	assert(lpd_queue_owner_record_is_active(1, (pid_t)1234, 1, 0) == 1);
	assert(lpd_queue_owner_record_is_active(1, (pid_t)1234, 0, 0) == 0);
}

static void
test_unparseable_generation_value_remains_active(void)
{
	/* Find_first_key sees a bare marker while Find_str_value has no value. */
	assert(lpd_queue_owner_record_is_active(1, (pid_t)1234, -1, 0) == 1);
}


static void
test_legacy_records_keep_numeric_pid_fallback(void)
{
	assert(lpd_queue_owner_is_active(0, 0, 1) == 1);
	assert(lpd_queue_owner_is_active(0, 1, 0) == 0);
	assert(lpd_queue_owner_record_is_active(0, (pid_t)0, 0, 1) == 0);
	assert(lpd_queue_owner_record_is_active(0, (pid_t)-1, 0, 1) == 0);
	assert(lpd_queue_owner_record_is_active(0, (pid_t)1234, 0, 1) == 1);
	assert(lpd_queue_owner_record_is_active(0, (pid_t)1234, 0, 0) == 0);
}

static void
test_queue_restart_cleanup_preserves_live_and_unknown_owners(void)
{
	/* A surviving worker or unreadable generation must not be erased. */
	assert(lpd_queue_owner_record_is_active(1, (pid_t)1234, 1, 0) == 1);
	assert(lpd_queue_owner_record_is_active(1, (pid_t)1234, -1, 0) == 1);
	assert(lpd_queue_owner_record_is_active(1, (pid_t)0, -1, 0) == 1);
	/* A reused PID is not the old worker and can be reclaimed. */
	assert(lpd_queue_owner_record_is_active(1, (pid_t)1234, 0, 1) == 0);
	/* A legacy record remains active only while its PID probe says alive. */
	assert(lpd_queue_owner_record_is_active(0, (pid_t)1234, 0, 1) == 1);
	assert(lpd_queue_owner_record_is_active(0, (pid_t)1234, 0, 0) == 0);
}


static void
test_legacy_server_pid_parser_rejects_malformed_fields(void)
{
	pid_t server_pid = (pid_t)-1;

	assert(lpd_queue_owner_parse_legacy_pid("1234", &server_pid) == 0);
	assert(server_pid == (pid_t)1234);
	/* Leading zeroes remain decimal, matching Set_decimal_value()/atoi. */
	assert(lpd_queue_owner_parse_legacy_pid("01234", &server_pid) == 0);
	assert(server_pid == (pid_t)1234);
	assert(lpd_queue_owner_parse_legacy_pid("0", &server_pid) == 0);
	assert(server_pid == (pid_t)0);
	assert(lpd_queue_owner_parse_legacy_pid("0x0", &server_pid) == -1);
	assert(lpd_queue_owner_parse_legacy_pid("+1234", &server_pid) == -1);
	assert(lpd_queue_owner_parse_legacy_pid("-1", &server_pid) == -1);
	assert(lpd_queue_owner_parse_legacy_pid(" 1234", &server_pid) == -1);
	assert(lpd_queue_owner_parse_legacy_pid("bare", &server_pid) == -1);
	assert(lpd_queue_owner_parse_legacy_pid("1234tail", &server_pid) == -1);
	assert(lpd_queue_owner_parse_legacy_pid("", &server_pid) == -1);
	assert(lpd_queue_owner_parse_legacy_pid(NULL, &server_pid) == -1);
	assert(lpd_queue_owner_parse_legacy_pid(
		"999999999999999999999999999999999999", &server_pid) == -1);
	errno = EBUSY;
	assert(lpd_queue_owner_parse_legacy_pid("1234", &server_pid) == 0);
	assert(errno == EBUSY);
	assert(lpd_queue_owner_parse_legacy_pid("12x", &server_pid) == -1);
	assert(errno == EBUSY);
}

static void
test_malformed_legacy_owner_fields_fail_closed(void)
{
	assert(lpd_queue_owner_legacy_record_is_active(0, 0, (pid_t)0, 0) == 0);
	assert(lpd_queue_owner_legacy_record_is_active(1, 0, (pid_t)0, 0) == 1);
	assert(lpd_queue_owner_legacy_record_is_active(1, 1, (pid_t)0, 0) == 0);
	assert(lpd_queue_owner_legacy_record_is_active(1, 1, (pid_t)1, 0) == 1);
	assert(lpd_queue_owner_legacy_record_is_active(1, 1, (pid_t)-1, 0) == 1);
	assert(lpd_queue_owner_legacy_record_is_active(1, 1, (pid_t)1234, 0) == 0);
	assert(lpd_queue_owner_legacy_record_is_active(1, 1, (pid_t)1234, 1) == 1);
}


int
main(void)
{	test_recorded_job_owner_requires_exact_pid_generation();
	test_generation_status_overrides_reused_numeric_pid_liveness();
	test_inconsistent_generation_pair_fails_closed();
	test_unparseable_generation_value_remains_active();
	test_legacy_records_keep_numeric_pid_fallback();
	test_queue_restart_cleanup_preserves_live_and_unknown_owners();
	test_legacy_server_pid_parser_rejects_malformed_fields();
	test_malformed_legacy_owner_fields_fail_closed();

	test_record_preserves_legacy_pid_prefix();
	test_invalid_pid_and_start_time_are_rejected();
	test_format_bounds_and_null_arguments();
	puts("LPRng queue-owner PID-generation record regression: PASS");
	return 0;
}
