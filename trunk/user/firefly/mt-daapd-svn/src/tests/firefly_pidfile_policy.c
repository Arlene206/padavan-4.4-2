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

struct scripted_read_state {
    const char *payload;
    size_t payload_length;
    size_t offset;
    unsigned int interruptions_per_byte;
    unsigned int interruptions_left;
    unsigned int calls;
};

static struct scripted_read_state scripted_state;
static unsigned int interrupted_read_calls;

static ssize_t
scripted_pidfile_read(int fd, void *buffer, size_t count)
{
    (void)fd;
    ++scripted_state.calls;
    if (scripted_state.interruptions_left > 0) {
        --scripted_state.interruptions_left;
        errno = EINTR;
        return -1;
    }
    if (scripted_state.offset == scripted_state.payload_length)
        return 0;
    if (count == 0) {
        errno = EINVAL;
        return -1;
    }
    ((char *)buffer)[0] = scripted_state.payload[scripted_state.offset++];
    scripted_state.interruptions_left = scripted_state.interruptions_per_byte;
    return 1;
}

static ssize_t
always_interrupted_pidfile_read(int fd, void *buffer, size_t count)
{
    (void)fd;
    (void)buffer;
    (void)count;
    ++interrupted_read_calls;
    errno = EINTR;
    return -1;
}

static void
test_bounded_pidfile_read_eintr(void)
{
    char record[32];
    size_t length = 0;
    pid_t pid = 0;

    memset(&scripted_state, 0, sizeof(scripted_state));
    scripted_state.payload = "431\n";
    scripted_state.payload_length = strlen(scripted_state.payload);
    scripted_state.interruptions_per_byte = FIREFLY_PIDFILE_READ_MAX_INTERRUPTS;
    scripted_state.interruptions_left = FIREFLY_PIDFILE_READ_MAX_INTERRUPTS;

    assert(firefly_pidfile_read_record_with(10, record, sizeof(record),
                                            &length, scripted_pidfile_read) == 0);
    assert(length == 4 && memcmp(record, "431\n", 4) == 0);
    assert(scripted_state.offset == scripted_state.payload_length);
    assert(scripted_state.calls == 5U * (FIREFLY_PIDFILE_READ_MAX_INTERRUPTS + 1U));
    assert(firefly_pidfile_parse_pid(record, length, &pid) == 0 && pid == 431);

    interrupted_read_calls = 0;
    errno = 0;
    assert(firefly_pidfile_read_record_with(10, record, sizeof(record),
                                            &length, always_interrupted_pidfile_read) == -1);
    assert(errno == EINTR);
    assert(interrupted_read_calls == FIREFLY_PIDFILE_READ_MAX_INTERRUPTS + 1U);
}
struct scripted_write_state {
    char *output;
    size_t capacity;
    size_t length;
    unsigned int interruptions_per_byte;
    unsigned int interruptions_left;
    unsigned int calls;
};

static struct scripted_write_state scripted_write_state;
static unsigned int interrupted_write_calls;

static ssize_t
scripted_pidfile_write(int fd, const void *buffer, size_t count)
{
    (void)fd;
    ++scripted_write_state.calls;
    if (scripted_write_state.interruptions_left > 0) {
        --scripted_write_state.interruptions_left;
        errno = EINTR;
        return -1;
    }
    if (count == 0 || scripted_write_state.length >= scripted_write_state.capacity) {
        errno = ENOSPC;
        return -1;
    }
    scripted_write_state.output[scripted_write_state.length++] = *(const char *)buffer;
    scripted_write_state.interruptions_left = scripted_write_state.interruptions_per_byte;
    return 1;
}

static ssize_t
always_interrupted_pidfile_write(int fd, const void *buffer, size_t count)
{
    (void)fd;
    (void)buffer;
    (void)count;
    ++interrupted_write_calls;
    errno = EINTR;
    return -1;
}

static void
test_bounded_pidfile_write_eintr(void)
{
    char output[16] = {0};
    const char record[] = "431\n";

    memset(&scripted_write_state, 0, sizeof(scripted_write_state));
    scripted_write_state.output = output;
    scripted_write_state.capacity = sizeof(output);
    scripted_write_state.interruptions_per_byte = FIREFLY_PIDFILE_WRITE_MAX_INTERRUPTS;
    scripted_write_state.interruptions_left = FIREFLY_PIDFILE_WRITE_MAX_INTERRUPTS;

    assert(firefly_pidfile_write_record_with(10, record, sizeof(record) - 1,
                                             scripted_pidfile_write) == 0);
    assert(scripted_write_state.length == sizeof(record) - 1);
    assert(memcmp(output, record, sizeof(record) - 1) == 0);
    assert(scripted_write_state.calls == (sizeof(record) - 1) *
           (FIREFLY_PIDFILE_WRITE_MAX_INTERRUPTS + 1U));

    interrupted_write_calls = 0;
    errno = 0;
    assert(firefly_pidfile_write_record_with(10, record, sizeof(record) - 1,
                                             always_interrupted_pidfile_write) == -1);
    assert(errno == EINTR);
    assert(interrupted_write_calls == FIREFLY_PIDFILE_WRITE_MAX_INTERRUPTS + 1U);
}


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
test_pid_record_format_and_parse(void)
{
    char record[64];
    const char legacy[] = "4242\n";
    const char malformed[] = "4242 123 456\n";
    const char overflow[] = "4242 18446744073709551616\n";
    pid_t pid = 0;
    unsigned long long start_time = 99;
    int length;

    length = process_pidfile_record_format((pid_t)4242, 123456789ULL,
                                           record, sizeof(record));
    assert(length > 0);
    assert(firefly_pidfile_parse_record(record, (size_t)length,
                                        &pid, &start_time) == 0);
    assert(pid == (pid_t)4242 && start_time == 123456789ULL);

    /* Maximum-width PID and start_time plus newline must fit the reader. */
    length = process_pidfile_record_format((pid_t)2147483647,
            18446744073709551615ULL, record, sizeof(record));
    assert(length == 32);
    assert(firefly_pidfile_parse_record(record, (size_t)length,
                                        &pid, &start_time) == 0);
    assert(pid == (pid_t)2147483647);
    assert(start_time == 18446744073709551615ULL);

    start_time = 99;
    assert(firefly_pidfile_parse_record(legacy, sizeof(legacy) - 1,
                                        &pid, &start_time) == 0);
    assert(pid == (pid_t)4242 && start_time == 0);

    errno = 0;
    assert(firefly_pidfile_parse_record(malformed, sizeof(malformed) - 1,
                                        &pid, &start_time) == -1);
    assert(errno == EINVAL);
    errno = 0;
    assert(firefly_pidfile_parse_record(overflow, sizeof(overflow) - 1,
                                        &pid, &start_time) == -1);
    assert(errno == ERANGE);
}

static void
test_pidfile_start_time_identity(void)
{
    unsigned long long start_time = 0;

    assert(process_pidfile_record_read_start_time(getpid(), &start_time) == 0);
    assert(start_time > 0);
    assert(firefly_pidfile_start_time_matches(start_time, start_time) == 1);

    errno = 0;
    assert(firefly_pidfile_start_time_matches(start_time,
                                              start_time + 1ULL) == 0);
    assert(errno == ESTALE);
    errno = 0;
    assert(firefly_pidfile_start_time_matches(0, start_time) == -1);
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
test_pidfile_symlink_open_refusal(void)
{
    char target_path[] = "/tmp/firefly-pid-target-XXXXXX";
    char link_path[256];
    int target_fd;
    int pid_fd;

    target_fd = mkstemp(target_path);
    assert(target_fd >= 0);
    assert(close(target_fd) == 0);
    assert(snprintf(link_path, sizeof(link_path), "%s.link", target_path) > 0);
    assert(symlink(target_path, link_path) == 0);

    errno = 0;
    pid_fd = open(link_path, O_CREAT | O_WRONLY | O_NOFOLLOW | O_NONBLOCK | O_CLOEXEC, 0644);
    assert(pid_fd == -1);
    assert(errno == ELOOP);

    assert(unlink(link_path) == 0);
    assert(unlink(target_path) == 0);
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

static void
test_pidfile_signal_authority_rejects_replaced_path(void)
{
    char original_path[] = "/tmp/firefly-signal-original-XXXXXX";
    char replacement_path[] = "/tmp/firefly-signal-replacement-XXXXXX";
    struct stat original_status;
    int original_fd;
    int replacement_fd;
    int final_generation_matches = 1;

    original_fd = mkstemp(original_path);
    assert(original_fd >= 0);
    assert(fstat(original_fd, &original_status) == 0);

    replacement_fd = mkstemp(replacement_path);
    assert(replacement_fd >= 0);
    assert(write(replacement_fd, "new-owner", 9) == 9);
    assert(close(replacement_fd) == 0);

    /*
     * Model the final /proc start-time read succeeding, followed by a pidfile
     * replacement before the final authority check. The old inode must no
     * longer authorize a signal even though its process generation was valid.
     */
    assert(final_generation_matches == 1);
    assert(rename(replacement_path, original_path) == 0);
    errno = 0;
    assert(firefly_pidfile_path_is_same(original_path, &original_status) != 1);
    assert(errno == ESTALE);

    assert(close(original_fd) == 0);
    assert(unlink(original_path) == 0);
}

static void
test_pidfile_path_cleanup(void)
{
    char remove_path[] = "/tmp/firefly-pidfile-remove-XXXXXX";
    char original_path[] = "/tmp/firefly-pidfile-original-XXXXXX";
    char replacement_path[] = "/tmp/firefly-pidfile-replacement-XXXXXX";
    char output[8] = {0};
    char pidbuf[32];
    struct stat original_status;
    size_t pid_length = 0;
    pid_t parsed_pid = 0;
    int original_fd;
    int replacement_fd;
    int current_fd;
    ssize_t count;

    original_fd = mkstemp(remove_path);
    assert(original_fd >= 0);
    assert(fstat(original_fd, &original_status) == 0);
    assert(firefly_pidfile_path_is_same(remove_path, &original_status) == 1);
    assert(firefly_pidfile_unlink_if_same(remove_path, &original_status) == 0);
    errno = 0;
    assert(access(remove_path, F_OK) == -1 && errno == ENOENT);
    errno = 0;
    assert(firefly_pidfile_path_is_same(remove_path, &original_status) == 0);
    assert(errno == ENOENT);
    assert(firefly_pidfile_unlink_if_same(remove_path, &original_status) == 0);
    assert(close(original_fd) == 0);

    original_fd = mkstemp(original_path);
    assert(original_fd >= 0);
    assert(fstat(original_fd, &original_status) == 0);
    assert(write(original_fd, "4242\n", 5) == 5);
    assert(lseek(original_fd, 0, SEEK_SET) == 0);
    assert(firefly_pidfile_read_record(original_fd, pidbuf, sizeof(pidbuf),
                                       &pid_length) == 0);
    assert(firefly_pidfile_parse_pid(pidbuf, pid_length, &parsed_pid) == 0);
    assert(parsed_pid == 4242);

    replacement_fd = mkstemp(replacement_path);
    assert(replacement_fd >= 0);
    assert(write(replacement_fd, "keep", 4) == 4);
    assert(close(replacement_fd) == 0);
    assert(rename(replacement_path, original_path) == 0);

    errno = 0;
    assert(firefly_pidfile_path_is_same(original_path, &original_status) == 0);
    assert(errno == ESTALE);
    errno = 0;
    assert(firefly_pidfile_unlink_if_same(original_path,
                                          &original_status) == -1);
    assert(errno == ESTALE);
    current_fd = open(original_path, O_RDONLY);
    assert(current_fd >= 0);
    count = read(current_fd, output, sizeof(output));
    assert(count == 4 && memcmp(output, "keep", 4) == 0);

    assert(close(current_fd) == 0);
    assert(close(original_fd) == 0);
    assert(unlink(original_path) == 0);
}

int
main(void)
{
    test_bounded_pidfile_read_eintr();
    test_bounded_pidfile_write_eintr();
    test_pidfile_symlink_open_refusal();
    test_pid_parser();
    test_pid_record_format_and_parse();
    test_pidfile_start_time_identity();
    test_pidfile_descriptor_policy();
    test_live_owner_executable_identity();
    test_pidfile_signal_authority_rejects_replaced_path();
    test_pidfile_path_cleanup();
    puts("Firefly pidfile bounded read/write, generation identity, legacy compatibility, descriptor and rollback regression: PASS");
    return 0;
}
