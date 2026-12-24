#include <assert.h>
#include <errno.h>
#include "restart_pidfile_policy.h"

static void test_pidfile_parser(void)
{
	pid_t pid = 0;
	const char valid[] = "12345";
	const char newline[] = "12345\n";
	const char crlf[] = "12345\r\n";
	const char zero[] = "0";
	const char negative[] = "-12345";
	const char signed_value[] = "+12345";
	const char leading_space[] = " 12345";
	const char trailing_text[] = "12345garbage";
	const char extra_line[] = "12345\n\n";
	const char overflow[] = "2147483648";

	assert(xupnpd_parse_pidfile(valid, sizeof(valid) - 1U, &pid) == 0);
	assert(pid == 12345);
	assert(xupnpd_parse_pidfile(newline, sizeof(newline) - 1U, &pid) == 0);
	assert(pid == 12345);
	assert(xupnpd_parse_pidfile(crlf, sizeof(crlf) - 1U, &pid) == 0);
	assert(pid == 12345);
	assert(xupnpd_parse_pidfile(zero, sizeof(zero) - 1U, &pid) == -1);
	assert(xupnpd_parse_pidfile(negative, sizeof(negative) - 1U, &pid) == -1);
	assert(xupnpd_parse_pidfile(signed_value, sizeof(signed_value) - 1U, &pid) == -1);
	assert(xupnpd_parse_pidfile(leading_space, sizeof(leading_space) - 1U, &pid) == -1);
	assert(xupnpd_parse_pidfile(trailing_text, sizeof(trailing_text) - 1U, &pid) == -1);
	assert(xupnpd_parse_pidfile(extra_line, sizeof(extra_line) - 1U, &pid) == -1);
	assert(xupnpd_parse_pidfile(overflow, sizeof(overflow) - 1U, &pid) == -1);
	assert(errno == ERANGE);
}

static void test_proc_stat_start_time_parser(void)
{
	const char valid[] =
		"4242 (xupnpd (worker) with spaces) S 1 2 3 4 5 6 7 8 9 "
		"10 11 12 13 14 15 16 17 18 987654\n";
	const char malformed[] =
		"4242 (xupnpd) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 nope\n";
	const char zero_start_time[] =
		"4242 (xupnpd) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 0\n";
	const char truncated[] =
		"4242 (xupnpd) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17\n";
	const char overflow[] =
		"4242 (xupnpd) S 1 2 3 4 5 6 7 8 9 10 11 12 13 14 15 16 17 18 "
		"18446744073709551616\n";
	unsigned long long start_time = 0;

	assert(xupnpd_parse_proc_stat_start_time(
		valid, sizeof(valid) - 1U, 4242, &start_time) == 0);
	assert(start_time == 987654ULL);
	assert(xupnpd_parse_proc_stat_start_time(
		valid, sizeof(valid) - 1U, 4243, &start_time) == -1);
	assert(xupnpd_parse_proc_stat_start_time(
		malformed, sizeof(malformed) - 1U, 4242, &start_time) == -1);
	errno = 0;
	assert(xupnpd_parse_proc_stat_start_time(
		zero_start_time, sizeof(zero_start_time) - 1U, 4242,
		&start_time) == -1);
	assert(errno == EINVAL);
	assert(start_time == 987654ULL);
	assert(xupnpd_parse_proc_stat_start_time(
		truncated, sizeof(truncated) - 1U, 4242, &start_time) == -1);
	assert(xupnpd_parse_proc_stat_start_time(
		overflow, sizeof(overflow) - 1U, 4242, &start_time) == -1);
	assert(errno == ERANGE);
}


static void test_stale_restart_decision(void)
{
	const pid_t expected_pid = 4242;

	assert(xupnpd_stale_restart_decide(
		0, expected_pid, 0, expected_pid) ==
		XUPNPD_STALE_RESTART_UNLINK_PIDFILE);
	assert(xupnpd_stale_restart_decide(
		0, -1, 1, expected_pid) ==
		XUPNPD_STALE_RESTART_WITH_MISSING_PIDFILE);

	/* A live process, reused PID, or unknown procfs state must fail closed. */
	assert(xupnpd_stale_restart_decide(
		1, expected_pid, 0, expected_pid) == XUPNPD_STALE_RESTART_NONE);
	assert(xupnpd_stale_restart_decide(
		2, expected_pid, 0, expected_pid) == XUPNPD_STALE_RESTART_NONE);
	assert(xupnpd_stale_restart_decide(
		-1, expected_pid, 0, expected_pid) == XUPNPD_STALE_RESTART_NONE);
	assert(xupnpd_stale_restart_decide(
		2, -1, 1, expected_pid) == XUPNPD_STALE_RESTART_NONE);
	assert(xupnpd_stale_restart_decide(
		0, 7000, 0, expected_pid) == XUPNPD_STALE_RESTART_NONE);
	assert(xupnpd_stale_restart_decide(
		0, -1, 0, expected_pid) == XUPNPD_STALE_RESTART_NONE);
	assert(xupnpd_stale_restart_decide(
		0, -1, 1, 0) == XUPNPD_STALE_RESTART_NONE);
}

int main(void)
{
	test_pidfile_parser();
	test_proc_stat_start_time_parser();
	test_stale_restart_decision();
	return 0;
}
