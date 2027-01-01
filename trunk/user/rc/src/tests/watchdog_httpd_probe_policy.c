#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <sys/wait.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "watchdog_httpd_probe_policy.h"

static void
test_login_timestamp_requires_complete_decimal_value(void)
{
    unsigned long timestamp = 0;

    assert(watchdog_httpd_login_timestamp_parse("12345", &timestamp) == 0);
    assert(timestamp == 12345UL);
    assert(watchdog_httpd_login_timestamp_parse("0", &timestamp) == 0);
    assert(watchdog_httpd_login_timestamp_parse(NULL, &timestamp) == EINVAL);
    assert(watchdog_httpd_login_timestamp_parse("", &timestamp) == EINVAL);
    assert(watchdog_httpd_login_timestamp_parse("12x", &timestamp) == EINVAL);
    assert(watchdog_httpd_login_timestamp_parse("-1", &timestamp) == EINVAL);
    assert(watchdog_httpd_login_timestamp_parse(
               "999999999999999999999999999999999999", &timestamp) == ERANGE);
}

static void
test_probe_requires_trustworthy_http_configuration(void)
{
    assert(watchdog_httpd_probe_config_usable(0, 1, 80, 0));
    assert(!watchdog_httpd_probe_config_usable(EIO, 1, 80, 0));
    assert(!watchdog_httpd_probe_config_usable(0, 0, 80, 0));
    assert(!watchdog_httpd_probe_config_usable(0, 1, 0, 0));
    assert(!watchdog_httpd_probe_config_usable(0, 1, 65536, 0));
    assert(!watchdog_httpd_probe_config_usable(0, 1, 80, 1));
    assert(!watchdog_httpd_probe_config_usable(0, 1, 80, 2));
}

static void
test_port_recheck_does_not_hide_read_errors_or_changes(void)
{
    assert(watchdog_httpd_probe_port_unchanged(0, 8080, 8080));
    assert(!watchdog_httpd_probe_port_unchanged(0, 8081, 8080));
    assert(!watchdog_httpd_probe_port_unchanged(EIO, 8080, 8080));
    assert(!watchdog_httpd_probe_port_unchanged(0, 0, 8080));
    assert(!watchdog_httpd_probe_port_unchanged(0, 8080, 0));
}

static void
test_private_probe_directory_is_owner_only(void)
{
    char directory[] = "/tmp/watchdog-httpd-probe-test.XXXXXX";
    char result[PATH_MAX];
    struct stat st;
    int fd, length;

    assert(mkdtemp(directory) != NULL);
    assert(lstat(directory, &st) == 0);
    assert(S_ISDIR(st.st_mode));
    assert(st.st_uid == geteuid());
    assert((st.st_mode & 0777) == 0700);

    length = snprintf(result, sizeof(result), "%s/result", directory);
    assert(length > 0 && (size_t)length < sizeof(result));
    fd = open(result, O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW, 0600);
    assert(fd >= 0);
    assert(fstat(fd, &st) == 0);
    assert(S_ISREG(st.st_mode));
    assert(st.st_uid == geteuid());
    assert((st.st_mode & 0777) == 0600);
    assert(close(fd) == 0);
    assert(unlink(result) == 0);
    assert(rmdir(directory) == 0);
}

static void
test_probe_command_execution_failure_skips_httpd_dead_decision(void)
{
    assert(watchdog_httpd_probe_command_status(0, 0) == 0);
    /* wget connection failures are normal observations, not launcher errors. */
    assert(watchdog_httpd_probe_command_status(1 << 8, 0) == 0);
    assert(watchdog_httpd_probe_command_status(-1, EAGAIN) == EAGAIN);
    assert(watchdog_httpd_probe_command_status(-1, 0) == EIO);
    assert(watchdog_httpd_probe_command_status(126 << 8, 0) == EACCES);
    assert(watchdog_httpd_probe_command_status(127 << 8, 0) == ENOENT);
    assert(watchdog_httpd_probe_command_status(SIGTERM, 0) == EIO);
}

static void
test_recovery_requires_a_successful_exact_enable_token(void)
{
    assert(watchdog_httpd_recovery_enabled(0, "1"));
    assert(!watchdog_httpd_recovery_enabled(EIO, "1"));
    assert(!watchdog_httpd_recovery_enabled(EACCES, "1"));
    assert(!watchdog_httpd_recovery_enabled(0, NULL));
    assert(!watchdog_httpd_recovery_enabled(0, "0"));
    assert(!watchdog_httpd_recovery_enabled(0, "01"));
    assert(!watchdog_httpd_recovery_enabled(0, "1x"));
}

static void
test_probe_file_io_errors_skip_restart_decision(void)
{
    assert(watchdog_httpd_probe_file_io_status(0, 0, 0, 0, 0) == 0);
    assert(watchdog_httpd_probe_file_io_status(ENOENT, 0, 0, 0, 0) == 0);
    assert(watchdog_httpd_probe_file_io_status(EACCES, 0, 0, 0, 0) == EACCES);
    assert(watchdog_httpd_probe_file_io_status(EMFILE, 0, 0, 0, 0) == EMFILE);
    assert(watchdog_httpd_probe_file_io_status(EIO, 0, 0, 0, 0) == EIO);
    assert(watchdog_httpd_probe_file_io_status(0, 1, EIO, 0, 0) == EIO);
    assert(watchdog_httpd_probe_file_io_status(0, 1, 0, 0, 0) == EIO);
    assert(watchdog_httpd_probe_file_io_status(0, 0, 0, -1, EIO) == EIO);
    assert(watchdog_httpd_probe_file_io_status(0, 0, 0, -1, 0) == EIO);
}

int
main(void)
{
    test_login_timestamp_requires_complete_decimal_value();
    test_probe_requires_trustworthy_http_configuration();
    test_port_recheck_does_not_hide_read_errors_or_changes();
    test_probe_file_io_errors_skip_restart_decision();
    test_probe_command_execution_failure_skips_httpd_dead_decision();
    test_recovery_requires_a_successful_exact_enable_token();
    test_private_probe_directory_is_owner_only();
    puts("watchdog HTTPD probe safety policy: PASS");
    return 0;
}
