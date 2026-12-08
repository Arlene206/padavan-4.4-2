#define _GNU_SOURCE
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include "firefly_pidfile_policy.h"

static void
test_pid_parser(void)
{
    pid_t pid = 0;
    const char valid[] = "431\n";
    const char no_newline[] = "432";
    const char malformed[] = "431junk";
    const char embedded_newline[] = "431\n432";
    const char zero[] = "0\n";
    const char negative[] = "-2\n";
    const char overflow[] = "999999999999999999999999999999\n";

    assert(firefly_pidfile_parse_pid(valid, sizeof(valid) - 1, &pid) == 0);
    assert(pid == 431);
    assert(firefly_pidfile_parse_pid(no_newline, sizeof(no_newline) - 1, &pid) == 0);
    assert(pid == 432);

    errno = 0;
    assert(firefly_pidfile_parse_pid(malformed, sizeof(malformed) - 1, &pid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(firefly_pidfile_parse_pid(embedded_newline,
                                     sizeof(embedded_newline) - 1, &pid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(firefly_pidfile_parse_pid(zero, sizeof(zero) - 1, &pid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(firefly_pidfile_parse_pid(negative, sizeof(negative) - 1, &pid) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(firefly_pidfile_parse_pid(overflow, sizeof(overflow) - 1, &pid) == -1);
    assert(errno == ERANGE);
    errno = 0;
    assert(firefly_pidfile_parse_pid("", 0, &pid) == -1);
    assert(errno == EINVAL);
}

static void
test_pidfile_descriptor_policy(void)
{
    char regular_path[] = "/tmp/firefly-pidfile-XXXXXX";
    char linked_path[] = "/tmp/firefly-pidfile-link-XXXXXX";
    char hardlink_path[256];
    int regular_fd;
    int pipe_fds[2];
    int linked_fd;

    regular_fd = mkstemp(regular_path);
    assert(regular_fd >= 0);
    assert(firefly_pidfile_fd_is_safe(regular_fd, geteuid()) == 0);
    assert(fchmod(regular_fd, 0660) == 0);
    errno = 0;
    assert(firefly_pidfile_fd_is_safe(regular_fd, geteuid()) == -1);
    assert(errno == EPERM);
    assert(fchmod(regular_fd, 0600) == 0);
    assert(close(regular_fd) == 0);
    assert(unlink(regular_path) == 0);

    linked_fd = mkstemp(linked_path);
    assert(linked_fd >= 0);
    assert(snprintf(hardlink_path, sizeof(hardlink_path), "%s.hard", linked_path) > 0);
    assert(link(linked_path, hardlink_path) == 0);
    errno = 0;
    assert(firefly_pidfile_fd_is_safe(linked_fd, geteuid()) == -1);
    assert(errno == EPERM);
    assert(close(linked_fd) == 0);
    assert(unlink(linked_path) == 0);
    assert(unlink(hardlink_path) == 0);

    assert(pipe(pipe_fds) == 0);
    errno = 0;
    assert(firefly_pidfile_fd_is_safe(pipe_fds[0], geteuid()) == -1);
    assert(errno == EINVAL);
    assert(close(pipe_fds[0]) == 0);
    assert(close(pipe_fds[1]) == 0);
}

static void
test_live_owner_executable_identity(void)
{
    char proc_root[] = "/tmp/firefly-proc-XXXXXX";
    char self_dir[256];
    char same_dir[256];
    char other_dir[256];
    char self_exe[256];
    char same_exe[256];
    char other_exe[256];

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

    assert(firefly_pidfile_owner_matches(4242, getpid(), proc_root) == 1);
    assert(firefly_pidfile_owner_matches(4243, getpid(), proc_root) == 0);
    assert(firefly_pidfile_owner_matches(4244, getpid(), proc_root) == 0);
    assert(firefly_pidfile_owner_matches(getpid(), getpid(), proc_root) == 0);

    errno = 0;
    assert(firefly_pidfile_owner_matches(4242, getpid(), "/tmp") == -1);
    assert(errno == ENOENT);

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
    test_pid_parser();
    test_pidfile_descriptor_policy();
    test_live_owner_executable_identity();
    puts("Firefly pidfile parser, descriptor and executable-identity regression: PASS");
    return 0;
}
