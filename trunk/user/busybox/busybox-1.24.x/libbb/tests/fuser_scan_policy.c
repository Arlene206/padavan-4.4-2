#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "fuser_scan_policy.h"

static void
test_errors_override_partial_matches(void)
{
	assert(fuser_scan_result_merge(FUSER_SCAN_EMPTY, FUSER_SCAN_EMPTY) == FUSER_SCAN_EMPTY);
	assert(fuser_scan_result_merge(FUSER_SCAN_EMPTY, FUSER_SCAN_MATCH) == FUSER_SCAN_MATCH);
	assert(fuser_scan_result_merge(FUSER_SCAN_MATCH, FUSER_SCAN_EMPTY) == FUSER_SCAN_MATCH);
	assert(fuser_scan_result_merge(FUSER_SCAN_MATCH, FUSER_SCAN_ERROR) == FUSER_SCAN_ERROR);
	assert(fuser_scan_result_merge(FUSER_SCAN_ERROR, FUSER_SCAN_MATCH) == FUSER_SCAN_ERROR);
	assert(fuser_scan_result_merge(FUSER_SCAN_EMPTY, FUSER_SCAN_ERROR) == FUSER_SCAN_ERROR);
}

static void
test_scan_cleanup_preserves_first_error(void)
{
	assert(fuser_scan_preserve_error(0, EACCES) == EACCES);
	assert(fuser_scan_preserve_error(EIO, EACCES) == EIO);
	assert(fuser_scan_preserve_error(0, 0) == EIO);
}

static void
test_signals_require_complete_positive_inventory(void)
{
	assert(!fuser_scan_may_signal(FUSER_SCAN_ERROR));
	assert(!fuser_scan_may_signal(FUSER_SCAN_EMPTY));
	assert(fuser_scan_may_signal(FUSER_SCAN_MATCH));
}

static void
test_empty_or_pid1_only_procfs_inventory_is_incomplete(void)
{
	errno = 0;
	assert(fuser_scan_require_non_init_inventory(FUSER_SCAN_EMPTY, 1) == FUSER_SCAN_EMPTY);
	assert(fuser_scan_require_non_init_inventory(FUSER_SCAN_MATCH, 1) == FUSER_SCAN_MATCH);
	assert(fuser_scan_require_non_init_inventory(FUSER_SCAN_EMPTY, 0) == FUSER_SCAN_ERROR);
	assert(errno == EIO);
	errno = EACCES;
	assert(fuser_scan_require_non_init_inventory(FUSER_SCAN_ERROR, 0) == FUSER_SCAN_ERROR);
	assert(errno == EACCES);
}

static void
test_proc_net_socket_identity_failures_are_errors(void)
{
	assert(fuser_scan_socket_setup_error(0, 0, 0, 0, 0, 0) == 0);
	assert(fuser_scan_socket_setup_error(7, 0, 0, 0, 0, 0) == 0);
	assert(fuser_scan_socket_setup_error(-1, EMFILE, 0, 0, 0, 0) == EMFILE);
	assert(fuser_scan_socket_setup_error(-1, 0, 0, 0, 0, 0) == EIO);
	assert(fuser_scan_socket_setup_error(7, 0, -1, EACCES, -1, EIO) == EACCES);
	assert(fuser_scan_socket_setup_error(7, 0, -1, 0, 0, 0) == EIO);
	assert(fuser_scan_socket_setup_error(7, 0, 0, 0, -1, EPERM) == EPERM);
	assert(fuser_scan_socket_setup_error(7, 0, 0, 0, -1, 0) == EIO);
}

static void
test_start_time_parser_handles_parentheses_in_comm(void)
{
	const char *record =
		"345 (worker) name) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 987654 1000 2\n";
	unsigned long long start_time = 0;

	assert(fuser_scan_parse_start_time(record, strlen(record), 345, &start_time));
	assert(start_time == 987654ULL);
}

static void
test_start_time_parser_rejects_wrong_pid_and_invalid_state(void)
{
	const char *record =
		"345 (worker) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 987654 1000 2\n";
	const char *bad_state =
		"345 (worker) ? 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 987654 1000 2\n";
	unsigned long long start_time = 0;

	assert(!fuser_scan_parse_start_time(record, strlen(record), 346, &start_time));
	assert(!fuser_scan_parse_start_time(bad_state, strlen(bad_state), 345, &start_time));
}

static void
test_start_time_parser_rejects_truncated_and_overflow(void)
{
	const char *truncated =
		"345 (worker) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 ";
	const char *overflow =
		"345 (worker) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 18446744073709551616 1000 2\n";
	const char *signed_time =
		"345 (worker) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 +987654 1000 2\n";
	unsigned long long start_time = 0;

	assert(!fuser_scan_parse_start_time(truncated, strlen(truncated), 345, &start_time));
	assert(!fuser_scan_parse_start_time(overflow, strlen(overflow), 345, &start_time));
	assert(!fuser_scan_parse_start_time(signed_time, strlen(signed_time), 345, &start_time));
}

static void
test_only_disappearance_errors_are_ignored(void)
{
	assert(fuser_scan_error_is_gone(ENOENT));
	assert(fuser_scan_error_is_gone(ESRCH));
	assert(!fuser_scan_error_is_gone(EACCES));
	assert(!fuser_scan_error_is_gone(EPERM));
	assert(!fuser_scan_error_is_gone(EIO));
	assert(!fuser_scan_error_is_gone(EINTR));
}

static void
test_match_vector_growth_is_geometric_and_bounded(void)
{
	size_t next = 0;
	size_t near_limit = (size_t)UINT_MAX / 2U + 1U;

	assert(fuser_scan_next_capacity(1, 1, 16, &next) && next == 2);
	assert(fuser_scan_next_capacity(8, 8, 16, &next) && next == 16);
	assert(fuser_scan_next_capacity(0, 0, 16, &next) && next == 1);
	assert(fuser_scan_next_capacity(near_limit, near_limit, 1, &next));
	assert(next == (size_t)UINT_MAX);
	assert(!fuser_scan_next_capacity(1, 1, 0, &next));
	assert(!fuser_scan_next_capacity(1, 1, (size_t)-1, &next));
	assert(!fuser_scan_next_capacity(1, (size_t)UINT_MAX, 1, &next));
}

static void
test_network_target_parser_accepts_exact_protocols(void)
{
	unsigned port = 0;
	enum fuser_network_protocol protocol = FUSER_NETWORK_TCP;

	assert(fuser_scan_parse_network_target("0/TCP", &port, &protocol));
	assert(port == 0 && protocol == FUSER_NETWORK_TCP);
	assert(fuser_scan_parse_network_target("53/UDP", &port, &protocol));
	assert(port == 53 && protocol == FUSER_NETWORK_UDP);
	assert(fuser_scan_parse_network_target("65535/TCP6", &port, &protocol));
	assert(port == 65535U && protocol == FUSER_NETWORK_TCP6);
	assert(fuser_scan_parse_network_target("443/UDP6", &port, &protocol));
	assert(port == 443 && protocol == FUSER_NETWORK_UDP6);
	assert(strcmp(fuser_scan_network_protocol_name(protocol), "udp6") == 0);
}

static void
test_network_target_parser_rejects_partial_or_invalid_tokens(void)
{
	static const char *invalid[] = {
		"", "/TCP", "abc/TCP", "-1/TCP", "+1/TCP", "65536/TCP",
		"999999999999999999999/TCP", "123", "123/", "123/SCTP",
		"123/tcp", "123/TCP6junk", "123/UDP-extra", "123/TCP/extra",
		"123/TCP "
	};
	unsigned port = 77;
	enum fuser_network_protocol protocol = FUSER_NETWORK_UDP;
	size_t i;

	for (i = 0; i < sizeof(invalid) / sizeof(invalid[0]); i++) {
		assert(!fuser_scan_parse_network_target(invalid[i], &port, &protocol));
		assert(port == 77 && protocol == FUSER_NETWORK_UDP);
	}
	assert(fuser_scan_network_protocol_name((enum fuser_network_protocol)99) == NULL);
}


static void
test_network_protocol_names_match_procfs_table_paths(void)
{
	assert(strcmp(fuser_scan_network_protocol_name(FUSER_NETWORK_TCP), "tcp") == 0);
	assert(strcmp(fuser_scan_network_protocol_name(FUSER_NETWORK_UDP), "udp") == 0);
	assert(strcmp(fuser_scan_network_protocol_name(FUSER_NETWORK_TCP6), "tcp6") == 0);
	assert(strcmp(fuser_scan_network_protocol_name(FUSER_NETWORK_UDP6), "udp6") == 0);
	assert(fuser_scan_network_protocol_name((enum fuser_network_protocol)99) == NULL);
}

int
main(void)
{
	test_errors_override_partial_matches();
	test_scan_cleanup_preserves_first_error();
	test_signals_require_complete_positive_inventory();
	test_empty_or_pid1_only_procfs_inventory_is_incomplete();
	test_proc_net_socket_identity_failures_are_errors();
	test_start_time_parser_handles_parentheses_in_comm();
	test_start_time_parser_rejects_wrong_pid_and_invalid_state();
	test_start_time_parser_rejects_truncated_and_overflow();
	test_only_disappearance_errors_are_ignored();
	test_match_vector_growth_is_geometric_and_bounded();
	test_network_target_parser_accepts_exact_protocols();
	test_network_target_parser_rejects_partial_or_invalid_tokens();
	test_network_protocol_names_match_procfs_table_paths();
	puts("BusyBox fuser bounded PID-generation and staging regression: PASS");
	return 0;
}
