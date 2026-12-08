#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "xl2tpd_pidfile_policy.h"

static void
test_pidfile_pid_parser(void)
{
    pid_t pid = 0;
    const char valid[] = "431\n";
    const char no_newline[] = "432";
    const char malformed[] = "431junk";
    const char zero[] = "0\n";
    const char negative[] = "-2\n";
    const char overflow[] = "999999999999999999999999999999\n";

    assert(xl2tpd_pidfile_parse_pid(valid, sizeof(valid) - 1, &pid) == 0);
    assert(pid == 431);
    assert(xl2tpd_pidfile_parse_pid(no_newline, sizeof(no_newline) - 1, &pid) == 0);
    assert(pid == 432);

    errno = 0;
    assert(xl2tpd_pidfile_parse_pid(malformed, sizeof(malformed) - 1, &pid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(xl2tpd_pidfile_parse_pid(zero, sizeof(zero) - 1, &pid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(xl2tpd_pidfile_parse_pid(negative, sizeof(negative) - 1, &pid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(xl2tpd_pidfile_parse_pid(overflow, sizeof(overflow) - 1, &pid) == -1);
    assert(errno == ERANGE);
    errno = 0;
    assert(xl2tpd_pidfile_parse_pid("", 0, &pid) == -1);
    assert(errno == EINVAL);
}

static void
test_pidfile_live_owner_executable_identity(void)
{
    char proc_root[] = "/tmp/xl2tpd-proc-XXXXXX";
    char self_dir[256], same_dir[256], other_dir[256];
    char self_exe[256], same_exe[256], other_exe[256];

    assert(mkdtemp(proc_root) != NULL);
    assert(snprintf(self_dir, sizeof(self_dir), "%s/self", proc_root) > 0);
    assert(snprintf(same_dir, sizeof(same_dir), "%s/4242", proc_root) > 0);
    assert(snprintf(other_dir, sizeof(other_dir), "%s/4243", proc_root) > 0);
    assert(snprintf(self_exe, sizeof(self_exe), "%s/exe", self_dir) > 0);
    assert(snprintf(same_exe, sizeof(same_exe), "%s/exe", same_dir) > 0);
    assert(snprintf(other_exe, sizeof(other_exe), "%s/exe", other_dir) > 0);
    assert(mkdir(self_dir, 0700) == 0);
    assert(mkdir(same_dir, 0700) == 0);
    assert(mkdir(other_dir, 0700) == 0);
    assert(symlink("/proc/self/exe", self_exe) == 0);
    assert(symlink("/proc/self/exe", same_exe) == 0);
    assert(symlink("/dev/null", other_exe) == 0);

    assert(xl2tpd_pidfile_owner_matches(4242, getpid(), proc_root) == 1);
    assert(xl2tpd_pidfile_owner_matches(4243, getpid(), proc_root) == 0);
    /* A missing proc entry means the old daemon exited before this check. */
    assert(xl2tpd_pidfile_owner_matches(4244, getpid(), proc_root) == 0);
    assert(xl2tpd_pidfile_owner_matches(getpid(), getpid(), proc_root) == 0);

    errno = 0;
    assert(xl2tpd_pidfile_owner_matches(4242, getpid(), "/tmp") == -1);
    assert(errno == ENOENT);
    errno = 0;
    assert(xl2tpd_pidfile_owner_matches(0, getpid(), proc_root) == 0);

    assert(unlink(self_exe) == 0);
    assert(unlink(same_exe) == 0);
    assert(unlink(other_exe) == 0);
    assert(rmdir(self_dir) == 0);
    assert(rmdir(same_dir) == 0);
    assert(rmdir(other_dir) == 0);
    assert(rmdir(proc_root) == 0);
}

int
main(void)
{
    test_pidfile_pid_parser();
    test_pidfile_live_owner_executable_identity();
    puts("xl2tpd pidfile parser and live-owner executable identity regression: PASS");
    return 0;
}
