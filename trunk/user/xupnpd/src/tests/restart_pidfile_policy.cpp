#include <assert.h>
#include <errno.h>
#include "restart_pidfile_policy.h"

static void test_pidfile_identity_parser(void)
{
    pid_t pid = 0;
    unsigned long long start_time = 0;
    const char valid[] = "12345 987654";
    const char newline[] = "12345 987654\n";
    const char crlf[] = "12345 987654\r\n";
    const char legacy[] = "12345";
    const char no_start[] = "12345 ";
    const char zero_pid[] = "0 987654";
    const char zero_start[] = "12345 0";
    const char negative[] = "-12345 987654";
    const char signed_value[] = "+12345 987654";
    const char leading_space[] = " 12345 987654";
    const char trailing_text[] = "12345 987654junk";
    const char extra_line[] = "12345 987654\n\n";
    const char pid_overflow[] = "2147483648 987654";
    const char start_overflow[] =
        "12345 18446744073709551616";

    assert(xupnpd_parse_pidfile_identity(
        valid, sizeof(valid) - 1U, &pid, &start_time) == 0);
    assert(pid == 12345 && start_time == 987654ULL);
    assert(xupnpd_parse_pidfile_identity(
        newline, sizeof(newline) - 1U, &pid, &start_time) == 0);
    assert(xupnpd_parse_pidfile_identity(
        crlf, sizeof(crlf) - 1U, &pid, &start_time) == 0);

    assert(xupnpd_parse_pidfile_identity(
        legacy, sizeof(legacy) - 1U, &pid, &start_time) == -1);
    assert(errno == EINVAL);
    assert(xupnpd_parse_pidfile_identity(
        no_start, sizeof(no_start) - 1U, &pid, &start_time) == -1);
    assert(xupnpd_parse_pidfile_identity(
        zero_pid, sizeof(zero_pid) - 1U, &pid, &start_time) == -1);
    assert(xupnpd_parse_pidfile_identity(
        zero_start, sizeof(zero_start) - 1U, &pid, &start_time) == -1);
    assert(xupnpd_parse_pidfile_identity(
        negative, sizeof(negative) - 1U, &pid, &start_time) == -1);
    assert(xupnpd_parse_pidfile_identity(
        signed_value, sizeof(signed_value) - 1U, &pid, &start_time) == -1);
    assert(xupnpd_parse_pidfile_identity(
        leading_space, sizeof(leading_space) - 1U, &pid, &start_time) == -1);
    assert(xupnpd_parse_pidfile_identity(
        trailing_text, sizeof(trailing_text) - 1U, &pid, &start_time) == -1);
    assert(xupnpd_parse_pidfile_identity(
        extra_line, sizeof(extra_line) - 1U, &pid, &start_time) == -1);
    assert(xupnpd_parse_pidfile_identity(
        pid_overflow, sizeof(pid_overflow) - 1U, &pid, &start_time) == -1);
    assert(errno == ERANGE);
    assert(xupnpd_parse_pidfile_identity(
        start_overflow, sizeof(start_overflow) - 1U,
        &pid, &start_time) == -1);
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

static void test_stale_restart_decision_requires_exact_generation(void)
{
    const pid_t expected_pid = 4242;
    const unsigned long long expected_start_time = 987654ULL;

    assert(xupnpd_stale_restart_decide(
        0, expected_pid, expected_start_time, 0,
        expected_pid, expected_start_time) ==
        XUPNPD_STALE_RESTART_UNLINK_PIDFILE);
    assert(xupnpd_stale_restart_decide(
        0, -1, 0, 1, expected_pid, expected_start_time) ==
        XUPNPD_STALE_RESTART_WITH_MISSING_PIDFILE);

    /* Same numeric PID, different start time: a new owner, never unlink it. */
    assert(xupnpd_stale_restart_decide(
        0, expected_pid, expected_start_time + 1ULL, 0,
        expected_pid, expected_start_time) == XUPNPD_STALE_RESTART_NONE);
    /* Legacy PID-only files cannot authorize stale cleanup or a restart. */
    assert(xupnpd_stale_restart_decide(
        0, expected_pid, 0, 0, expected_pid, expected_start_time) ==
        XUPNPD_STALE_RESTART_NONE);
    assert(xupnpd_stale_restart_decide(
        0, 7000, 123456ULL, 0, expected_pid, expected_start_time) ==
        XUPNPD_STALE_RESTART_NONE);
    assert(xupnpd_stale_restart_decide(
        1, expected_pid, expected_start_time, 0,
        expected_pid, expected_start_time) == XUPNPD_STALE_RESTART_NONE);
    assert(xupnpd_stale_restart_decide(
        2, expected_pid, expected_start_time, 0,
        expected_pid, expected_start_time) == XUPNPD_STALE_RESTART_NONE);
    assert(xupnpd_stale_restart_decide(
        -1, expected_pid, expected_start_time, 0,
        expected_pid, expected_start_time) == XUPNPD_STALE_RESTART_NONE);
    assert(xupnpd_stale_restart_decide(
        2, -1, 0, 1, expected_pid, expected_start_time) ==
        XUPNPD_STALE_RESTART_NONE);
    assert(xupnpd_stale_restart_decide(
        0, -1, 0, 1, 0, expected_start_time) ==
        XUPNPD_STALE_RESTART_NONE);
    assert(xupnpd_stale_restart_decide(
        0, -1, 0, 1, expected_pid, 0) ==
        XUPNPD_STALE_RESTART_NONE);
}

static void test_restart_caller_matches_pidfile(void)
{
    /* Main-loop calls run in the daemon process itself. */
    assert(xupnpd_restart_caller_matches_pidfile(4242, 1, 4242));
    /* HTTP UI callbacks run in a direct child forked by process_http(). */
    assert(xupnpd_restart_caller_matches_pidfile(5151, 4242, 4242));
    /* A sibling, unrelated process, or invalid PID cannot restart the daemon. */
    assert(!xupnpd_restart_caller_matches_pidfile(5151, 7, 4242));
    assert(!xupnpd_restart_caller_matches_pidfile(1, 4242, 4242));
    assert(!xupnpd_restart_caller_matches_pidfile(5151, 4242, 1));
}


static void test_restart_signal_requires_same_generation(void)
{
    assert(xupnpd_restart_signal_allowed(1, 0, 1));
    /* A daemon may unlink its PID file before its process exits. */
    assert(xupnpd_restart_signal_allowed(1, ENOENT, 0));

    /* A new PID-file owner, an unreadable file or unknown /proc is never signalled. */
    assert(!xupnpd_restart_signal_allowed(1, 0, 0));
    assert(!xupnpd_restart_signal_allowed(1, EACCES, 1));
    assert(!xupnpd_restart_signal_allowed(0, 0, 1));
    assert(!xupnpd_restart_signal_allowed(2, 0, 1));
    assert(!xupnpd_restart_signal_allowed(-1, 0, 1));
    assert(!xupnpd_restart_signal_allowed(1, EIO, 0));
}

static void test_session_shutdown_requires_isolated_session(void)
{
    assert(!xupnpd_session_group_shutdown_allowed(-1));
    assert(!xupnpd_session_group_shutdown_allowed(0));
    assert(xupnpd_session_group_shutdown_allowed(1));
    assert(xupnpd_session_group_shutdown_allowed(4242));
}

int main(void)
{
    test_session_shutdown_requires_isolated_session();
    test_pidfile_identity_parser();
    test_proc_stat_start_time_parser();
    test_stale_restart_decision_requires_exact_generation();
    test_restart_caller_matches_pidfile();
    test_restart_signal_requires_same_generation();
    return 0;
}
