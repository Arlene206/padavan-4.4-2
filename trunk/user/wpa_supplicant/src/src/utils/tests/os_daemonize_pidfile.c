#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "os_daemonize_pidfile.h"
#include "os_exec_wait_policy.h"

static void
write_file(const char *path, const char *text)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    size_t length = strlen(text);
    size_t offset = 0;

    assert(fd >= 0);
    while (offset < length) {
        ssize_t count = write(fd, text + offset, length - offset);
        assert(count > 0);
        offset += (size_t)count;
    }
    assert(close(fd) == 0);
}

static void
assert_file_equals(const char *path, const char *expected)
{
    char buffer[128];
    ssize_t count;
    int fd = open(path, O_RDONLY);

    assert(fd >= 0);
    count = read(fd, buffer, sizeof(buffer) - 1U);
    assert(count >= 0);
    buffer[count] = '\0';
    assert(close(fd) == 0);
    assert(strcmp(buffer, expected) == 0);
}

struct injected_write_step {
    ssize_t result;
    int error;
};

struct injected_writer {
    const struct injected_write_step *steps;
    size_t step_count;
    size_t step_index;
    char output[32];
    size_t output_length;
    unsigned int calls;
};

static ssize_t
injected_pidfile_write(void *context, int fd, const void *data, size_t length)
{
    struct injected_writer *writer = context;
    const struct injected_write_step *step;

    (void)fd;
    assert(writer != NULL);
    assert(writer->step_index < writer->step_count);
    step = &writer->steps[writer->step_index++];
    writer->calls++;

    if (step->result < 0) {
        errno = step->error;
        return -1;
    }
    if (step->result > 0 && (size_t)step->result <= length) {
        assert(writer->output_length + (size_t)step->result <=
               sizeof(writer->output));
        memcpy(writer->output + writer->output_length, data,
               (size_t)step->result);
        writer->output_length += (size_t)step->result;
    }
    return step->result;
}

static void
test_pidfile_writer_retries_and_resets_after_progress(void)
{
    static const struct injected_write_step steps[] = {
        { -1, EINTR }, { -1, EINTR }, { 2, 0 }, { -1, EINTR }, { 3, 0 }
    };
    struct injected_writer writer;

    memset(&writer, 0, sizeof(writer));
    writer.steps = steps;
    writer.step_count = sizeof(steps) / sizeof(steps[0]);
    assert(wpa_daemon_pidfile_write_all_with(
               7, "12345", 5, injected_pidfile_write, &writer) == 0);
    assert(writer.calls == 5U);
    assert(writer.output_length == 5U);
    assert(memcmp(writer.output, "12345", 5) == 0);
}

static void
test_pidfile_writer_bounds_consecutive_eintr(void)
{
    static const struct injected_write_step steps[] = {
        { -1, EINTR }, { -1, EINTR }, { -1, EINTR },
        { -1, EINTR }, { -1, EINTR }, { -1, EINTR },
        { -1, EINTR }, { -1, EINTR }, { -1, EINTR }
    };
    struct injected_writer writer;

    memset(&writer, 0, sizeof(writer));
    writer.steps = steps;
    writer.step_count = sizeof(steps) / sizeof(steps[0]);
    errno = 0;
    assert(wpa_daemon_pidfile_write_all_with(
               7, "1", 1, injected_pidfile_write, &writer) == -1);
    assert(errno == EINTR);
    assert(writer.calls == WPA_DAEMON_PIDFILE_MAX_EINTR + 1U);
    assert(writer.output_length == 0U);
}

static void
test_pidfile_writer_rejects_invalid_progress(void)
{
    static const struct injected_write_step zero_step[] = { { 0, 0 } };
    static const struct injected_write_step empty_errno_step[] = { { -1, 0 } };
    static const struct injected_write_step oversized_step[] = { { 6, 0 } };
    struct injected_writer writer;

    memset(&writer, 0, sizeof(writer));
    writer.steps = zero_step;
    writer.step_count = 1;
    errno = 0;
    assert(wpa_daemon_pidfile_write_all_with(
               7, "12345", 5, injected_pidfile_write, &writer) == -1);
    assert(errno == EIO);

    memset(&writer, 0, sizeof(writer));
    writer.steps = empty_errno_step;
    writer.step_count = 1;
    errno = 0;
    assert(wpa_daemon_pidfile_write_all_with(
               7, "1", 1, injected_pidfile_write, &writer) == -1);
    assert(errno == EIO);

    memset(&writer, 0, sizeof(writer));
    writer.steps = oversized_step;
    writer.step_count = 1;
    errno = 0;
    assert(wpa_daemon_pidfile_write_all_with(
               7, "12345", 5, injected_pidfile_write, &writer) == -1);
    assert(errno == EIO);

    errno = 0;
    assert(wpa_daemon_pidfile_write_all_with(
               -1, "1", 1, injected_pidfile_write, &writer) == -1);
    assert(errno == EINVAL);
}

static void
test_atomic_pid_record_and_owner_cleanup(const char *directory)
{
    char path[256];
    struct wpa_daemon_pidfile_identity identity = { 0, 0, 0 };
    struct stat st;

    assert(snprintf(path, sizeof(path), "%s/wpa.pid", directory) > 0);
    assert(wpa_daemon_pidfile_publish(path, (pid_t)12345, &identity) == 0);
    assert(identity.valid == 1);
    assert_file_equals(path, "12345\n");
    assert(stat(path, &st) == 0);
    assert(S_ISREG(st.st_mode) && st.st_nlink == 1);
    assert((st.st_mode & 0777) == 0644);
    assert(st.st_dev == identity.device && st.st_ino == identity.inode);

    assert(wpa_daemon_pidfile_publish(path, (pid_t)23456, &identity) == 0);
    assert(identity.valid == 1);
    assert_file_equals(path, "23456\n");
    assert(wpa_daemon_pidfile_remove_if_same(path, &identity) == 0);
    assert(access(path, F_OK) != 0 && errno == ENOENT);
    assert(wpa_daemon_pidfile_remove_if_same(path, &identity) == 0);
}

static void
test_legacy_pidfile_permissions_are_migrated(const char *directory)
{
    char path[256];
    struct wpa_daemon_pidfile_identity identity = { 0, 0, 0 };
    struct stat st;

    assert(snprintf(path, sizeof(path), "%s/legacy.pid", directory) > 0);
    write_file(path, "old-record\n");
    assert(chmod(path, 0666) == 0);
    assert(wpa_daemon_pidfile_publish(path, (pid_t)6789, &identity) == 0);
    assert_file_equals(path, "6789\n");
    assert(stat(path, &st) == 0);
    assert((st.st_mode & 0777) == 0644);
    assert(wpa_daemon_pidfile_remove_if_same(path, &identity) == 0);
}

static void
test_symlink_and_hardlink_targets_are_rejected(const char *directory)
{
    char path[256], target[256];
    struct wpa_daemon_pidfile_identity identity = { 0, 0, 0 };
    struct stat st;

    assert(snprintf(path, sizeof(path), "%s/link.pid", directory) > 0);
    assert(snprintf(target, sizeof(target), "%s/victim", directory) > 0);
    write_file(target, "protected\n");
    assert(symlink(target, path) == 0);
    errno = 0;
    assert(wpa_daemon_pidfile_publish(path, (pid_t)123, &identity) == -1);
    assert(errno == EPERM);
    assert_file_equals(target, "protected\n");
    assert(lstat(path, &st) == 0 && S_ISLNK(st.st_mode));
    assert(unlink(path) == 0);

    assert(link(target, path) == 0);
    errno = 0;
    assert(wpa_daemon_pidfile_publish(path, (pid_t)124, &identity) == -1);
    assert(errno == EPERM);
    assert_file_equals(target, "protected\n");
    assert(stat(path, &st) == 0 && st.st_nlink == 2);
    assert(unlink(path) == 0);
}

static void
test_non_daemon_cleanup_does_not_remove_existing_file(const char *directory)
{
    char path[256];
    struct wpa_daemon_pidfile_identity identity = { 0, 0, 0 };

    assert(snprintf(path, sizeof(path), "%s/not-owned.pid", directory) > 0);
    write_file(path, "another-process\n");
    assert(wpa_daemon_pidfile_remove_if_same(path, &identity) == 0);
    assert_file_equals(path, "another-process\n");
}

static void
test_cleanup_preserves_replacement(const char *directory)
{
    char path[256], old_path[256];
    struct wpa_daemon_pidfile_identity identity = { 0, 0, 0 };

    assert(snprintf(path, sizeof(path), "%s/replace.pid", directory) > 0);
    assert(snprintf(old_path, sizeof(old_path), "%s/old.pid", directory) > 0);
    assert(wpa_daemon_pidfile_publish(path, (pid_t)3456, &identity) == 0);
    assert(rename(path, old_path) == 0);
    write_file(path, "replacement\n");
    assert(wpa_daemon_pidfile_remove_if_same(path, &identity) == 0);
    assert_file_equals(path, "replacement\n");
    assert_file_equals(old_path, "3456\n");
}

static void
test_unsafe_parent_and_invalid_arguments(const char *directory)
{
    char unsafe_dir[256], path[320];
    struct wpa_daemon_pidfile_identity identity = { 0, 0, 0 };

    assert(snprintf(unsafe_dir, sizeof(unsafe_dir), "%s/unsafe", directory) > 0);
    assert(mkdir(unsafe_dir, 0700) == 0);
    assert(chmod(unsafe_dir, 0777) == 0);
    assert(snprintf(path, sizeof(path), "%s/wpa.pid", unsafe_dir) > 0);
    errno = 0;
    assert(wpa_daemon_pidfile_publish(path, (pid_t)123, &identity) == -1);
    assert(errno == EPERM);
    assert(chmod(unsafe_dir, 0700) == 0);
    assert(rmdir(unsafe_dir) == 0);

    errno = 0;
    assert(wpa_daemon_pidfile_publish("", (pid_t)123, &identity) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(wpa_daemon_pidfile_publish("/tmp/invalid.pid", (pid_t)0, &identity) == -1);
    assert(errno == EINVAL);
}

struct injected_wait_step {
    pid_t result;
    int status;
    int error;
};

struct injected_waiter {
    const struct injected_wait_step *steps;
    size_t step_count;
    size_t step_index;
    pid_t expected_pid;
    unsigned int calls;
};

static struct injected_waiter *active_waiter;

static pid_t
injected_waitpid(pid_t pid, int *status, int options)
{
    const struct injected_wait_step *step;

    assert(active_waiter != NULL);
    assert(pid == active_waiter->expected_pid);
    assert(options == 0);
    assert(active_waiter->step_index < active_waiter->step_count);
    step = &active_waiter->steps[active_waiter->step_index++];
    active_waiter->calls++;
    if (step->result < 0) {
        errno = step->error;
        return -1;
    }
    *status = step->status;
    return step->result;
}

static void
test_os_exec_wait_retries_eintr_until_exact_child_is_reaped(void)
{
    static const struct injected_wait_step steps[] = {
        { -1, 0, EINTR }, { -1, 0, EINTR }, { 42, 0x1234, 0 }
    };
    struct injected_waiter waiter;
    int status = -1;

    memset(&waiter, 0, sizeof(waiter));
    waiter.steps = steps;
    waiter.step_count = sizeof(steps) / sizeof(steps[0]);
    waiter.expected_pid = 42;
    active_waiter = &waiter;
    assert(wpa_os_exec_wait_for_child(42, &status, injected_waitpid) == 0);
    assert(errno == 0);
    assert(waiter.calls == 3U && waiter.step_index == 3U);
    assert(status == 0x1234);
    active_waiter = NULL;
}

static void
test_os_exec_wait_preserves_terminal_wait_errors(void)
{
    static const struct injected_wait_step steps[] = {
        { -1, 0, ECHILD }
    };
    struct injected_waiter waiter;
    int status = 0;

    memset(&waiter, 0, sizeof(waiter));
    waiter.steps = steps;
    waiter.step_count = 1;
    waiter.expected_pid = 43;
    active_waiter = &waiter;
    errno = 0;
    assert(wpa_os_exec_wait_for_child(43, &status, injected_waitpid) == -1);
    assert(errno == ECHILD);
    assert(waiter.calls == 1U);
    active_waiter = NULL;
}

static void
test_os_exec_wait_rejects_unexpected_wait_results(void)
{
    static const struct injected_wait_step zero_step[] = {
        { 0, 0, 0 }
    };
    static const struct injected_wait_step wrong_pid_step[] = {
        { 45, 0, 0 }
    };
    struct injected_waiter waiter;
    int status = 0;

    memset(&waiter, 0, sizeof(waiter));
    waiter.steps = zero_step;
    waiter.step_count = 1;
    waiter.expected_pid = 44;
    active_waiter = &waiter;
    assert(wpa_os_exec_wait_for_child(44, &status, injected_waitpid) == -1);
    assert(errno == ECHILD);
    active_waiter = NULL;

    memset(&waiter, 0, sizeof(waiter));
    waiter.steps = wrong_pid_step;
    waiter.step_count = 1;
    waiter.expected_pid = 44;
    active_waiter = &waiter;
    assert(wpa_os_exec_wait_for_child(44, &status, injected_waitpid) == -1);
    assert(errno == EIO);
    active_waiter = NULL;
}

static void
test_os_exec_wait_validates_arguments(void)
{
    int status = 0;

    assert(wpa_os_exec_wait_for_child(0, &status, injected_waitpid) == -1);
    assert(errno == EINVAL);
    assert(wpa_os_exec_wait_for_child(-1, &status, injected_waitpid) == -1);
    assert(errno == EINVAL);
    assert(wpa_os_exec_wait_for_child(42, NULL, injected_waitpid) == -1);
    assert(errno == EINVAL);
    assert(wpa_os_exec_wait_for_child(42, &status, NULL) == -1);
    assert(errno == EINVAL);
}

static void
test_os_exec_wait_reaps_real_child(void)
{
    pid_t child = fork();
    int status = 0;

    assert(child >= 0);
    if (child == 0)
        _exit(7);
    assert(wpa_os_exec_wait_for_child(child, &status, waitpid) == 0);
    assert(WIFEXITED(status));
    assert(WEXITSTATUS(status) == 7);
}

int
main(void)
{
    char directory[] = "/tmp/wpa-daemon-pidfile.XXXXXX";

    assert(mkdtemp(directory) != NULL);
    test_os_exec_wait_retries_eintr_until_exact_child_is_reaped();
    test_os_exec_wait_preserves_terminal_wait_errors();
    test_os_exec_wait_rejects_unexpected_wait_results();
    test_os_exec_wait_validates_arguments();
    test_os_exec_wait_reaps_real_child();
    test_pidfile_writer_retries_and_resets_after_progress();
    test_pidfile_writer_bounds_consecutive_eintr();
    test_pidfile_writer_rejects_invalid_progress();
    test_atomic_pid_record_and_owner_cleanup(directory);
    test_legacy_pidfile_permissions_are_migrated(directory);
    test_symlink_and_hardlink_targets_are_rejected(directory);
    test_non_daemon_cleanup_does_not_remove_existing_file(directory);
    test_cleanup_preserves_replacement(directory);
    test_unsafe_parent_and_invalid_arguments(directory);
    puts("wpa_supplicant daemon PID-file and os_exec child-wait regression: PASS");
    return 0;
}
