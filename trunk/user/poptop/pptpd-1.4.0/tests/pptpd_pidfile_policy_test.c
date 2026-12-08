#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "../pptpd_pidfile_policy.h"

struct child_kill_state {
    pid_t pid;
    int signal_number;
    unsigned int calls;
    int result;
    int error;
};
static struct child_kill_state child_kill;

static int fake_child_kill(pid_t pid, int signal_number)
{
    child_kill.pid = pid;
    child_kill.signal_number = signal_number;
    ++child_kill.calls;
    if (child_kill.result != 0)
        errno = child_kill.error;
    return child_kill.result;
}

static void test_child_cleanup_policy(void)
{
    memset(&child_kill, 0, sizeof(child_kill));
    errno = EBUSY;
    assert(pptpd_cleanup_child_after_pidfile_failure(0,
                                                       fake_child_kill) == 0);
    assert(child_kill.calls == 0);
    assert(errno == EBUSY);

    child_kill.result = 0;
    assert(pptpd_cleanup_child_after_pidfile_failure(4321,
                                                       fake_child_kill) == 0);
    assert(child_kill.calls == 1);
    assert(child_kill.pid == 4321);
    assert(child_kill.signal_number == SIGTERM);

    memset(&child_kill, 0, sizeof(child_kill));
    child_kill.result = -1;
    child_kill.error = ESRCH;
    errno = 0;
    assert(pptpd_cleanup_child_after_pidfile_failure(4321,
                                                       fake_child_kill) == 0);
    assert(child_kill.calls == 1);
    assert(errno == 0);

    memset(&child_kill, 0, sizeof(child_kill));
    child_kill.result = -1;
    child_kill.error = EPERM;
    errno = 0;
    assert(pptpd_cleanup_child_after_pidfile_failure(4321,
                                                       fake_child_kill) == -1);
    assert(child_kill.calls == 1);
    assert(errno == EPERM);

    errno = 0;
    assert(pptpd_cleanup_child_after_pidfile_failure(4321, NULL) == -1);
    assert(errno == EINVAL);
}


struct writer_state {
    char data[32];
    size_t used;
    unsigned int calls;
    unsigned int retries;
    int fail_truncate;
};
static struct writer_state state;
static const char *replacement_path_for_write;
static int replacement_completed;

static ssize_t replace_pidfile_path_during_write(int fd, const void *data,
                                                  size_t length)
{
    if (!replacement_completed) {
        int replacement_fd;

        assert(unlink(replacement_path_for_write) == 0);
        replacement_fd = open(replacement_path_for_write,
                              O_WRONLY | O_CREAT | O_EXCL, 0600);
        assert(replacement_fd >= 0);
        assert(write(replacement_fd, "keep", 4) == 4);
        assert(close(replacement_fd) == 0);
        replacement_completed = 1;
    }
    return write(fd, data, length);
}

static int fake_truncate(int fd, off_t length)
{
    (void)fd;
    assert(length == 0);
    if (state.fail_truncate) {
        errno = EIO;
        return -1;
    }
    state.used = 0;
    return 0;
}

static ssize_t partial_writer(int fd, const void *data, size_t length)
{
    size_t n;
    (void)fd;
    if (state.retries) {
        --state.retries;
        errno = EINTR;
        return -1;
    }
    n = length > 2 ? 2 : length;
    memcpy(state.data + state.used, data, n);
    state.used += n;
    ++state.calls;
    return (ssize_t)n;
}

static ssize_t write_partial_then_fail(int fd, const void *data,
                                          size_t length)
{
    size_t n;

    if (state.calls != 0) {
        errno = EIO;
        return -1;
    }
    n = length > 2 ? 2 : length;
    ++state.calls;
    return write(fd, data, n);
}

static ssize_t endless_eintr(int fd, const void *data, size_t length)
{
    (void)fd; (void)data; (void)length;
    ++state.calls;
    errno = EINTR;
    return -1;
}

static void test_fd_policy(void)
{
    char path[] = "/tmp/pptpd-pidfile-XXXXXX";
    char linkpath[128];
    int fd, pipes[2];

    fd = mkstemp(path);
    assert(fd >= 0);
    assert(pptpd_pidfile_fd_is_safe(fd, geteuid()) == 0);
    assert(fchmod(fd, 0660) == 0);
    errno = 0;
    assert(pptpd_pidfile_fd_is_safe(fd, geteuid()) == -1 && errno == EPERM);
    assert(fchmod(fd, 0600) == 0);
    assert(snprintf(linkpath, sizeof(linkpath), "%s.link", path) > 0);
    assert(link(path, linkpath) == 0);
    errno = 0;
    assert(pptpd_pidfile_fd_is_safe(fd, geteuid()) == -1 && errno == EPERM);
    close(fd); unlink(path); unlink(linkpath);

    assert(pipe(pipes) == 0);
    errno = 0;
    assert(pptpd_pidfile_fd_is_safe(pipes[0], geteuid()) == -1 && errno == EINVAL);
    close(pipes[0]); close(pipes[1]);
}

static void test_partial_and_interrupted_writes(void)
{
    char path[] = "/tmp/pptpd-pid-write-XXXXXX";
    char output[16];
    int fd;
    ssize_t n;

    memset(&state, 0, sizeof(state));
    state.retries = 3;
    assert(pptpd_pidfile_write_record_with(12, 431, fake_truncate,
                                           partial_writer) == 0);
    assert(state.used == 4 && memcmp(state.data, "431\n", 4) == 0);

    fd = mkstemp(path);
    assert(fd >= 0);
    assert(pptpd_pidfile_write_record(fd, 8765) == 0);
    assert(lseek(fd, 0, SEEK_SET) == 0);
    n = read(fd, output, sizeof(output));
    assert(n == 5 && memcmp(output, "8765\n", 5) == 0);
    close(fd); unlink(path);
}

static void test_partial_write_cleanup(void)
{
    char path[] = "/tmp/pptpd-pidfile-cleanup-XXXXXX";
    struct stat original;
    int fd, did_truncate = 0;

    fd = mkstemp(path);
    assert(fd >= 0);
    assert(write(fd, "old-record\n", 11) == 11);
    assert(fstat(fd, &original) == 0);

    memset(&state, 0, sizeof(state));
    errno = 0;
    assert(pptpd_pidfile_write_record_with_state(
               fd, 8765, pptpd_pidfile_system_truncate,
               write_partial_then_fail, &did_truncate) == -1);
    assert(errno == EIO);
    assert(did_truncate == 1);
    assert(state.calls == 1);

    assert(pptpd_pidfile_unlink_if_same(path, original.st_dev,
                                        original.st_ino) == 0);
    errno = 0;
    assert(access(path, F_OK) == -1 && errno == ENOENT);
    close(fd);
}

static void test_cleanup_rejects_replaced_target(void)
{
    char path[] = "/tmp/pptpd-pidfile-replaced-XXXXXX";
    char output[16] = { 0 };
    struct stat original;
    int fd, replacement;
    ssize_t n;

    fd = mkstemp(path);
    assert(fd >= 0);
    assert(fstat(fd, &original) == 0);
    assert(unlink(path) == 0);

    replacement = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
    assert(replacement >= 0);
    assert(write(replacement, "keep", 4) == 4);
    assert(close(replacement) == 0);

    errno = 0;
    assert(pptpd_pidfile_unlink_if_same(path, original.st_dev,
                                        original.st_ino) == -1);
    assert(errno == ESTALE);
    replacement = open(path, O_RDONLY);
    assert(replacement >= 0);
    n = read(replacement, output, sizeof(output));
    assert(n == 4 && memcmp(output, "keep", 4) == 0);
    assert(close(replacement) == 0);

    close(fd);
    assert(unlink(path) == 0);
}

static void test_path_match_rejects_added_hardlink(void)
{
    char path[] = "/tmp/pptpd-pidfile-hardlink-XXXXXX";
    char alias[128];
    struct stat original;
    int fd;

    fd = mkstemp(path);
    assert(fd >= 0);
    assert(fstat(fd, &original) == 0);
    assert(original.st_nlink == 1);
    assert(snprintf(alias, sizeof(alias), "%s.alias", path) > 0);
    assert(link(path, alias) == 0);

    errno = 0;
    assert(pptpd_pidfile_path_matches(path, original.st_dev,
                                      original.st_ino) == -1);
    assert(errno == ESTALE);

    errno = 0;
    assert(pptpd_pidfile_unlink_if_same(path, original.st_dev,
                                        original.st_ino) == -1);
    assert(errno == ESTALE);
    assert(access(path, F_OK) == 0);
    assert(access(alias, F_OK) == 0);

    close(fd);
    assert(unlink(path) == 0);
    assert(unlink(alias) == 0);
}

static void test_pidfile_publication_rejects_replaced_target(void)
{
    char path[] = "/tmp/pptpd-pidfile-publish-race-XXXXXX";
    char content[16] = { 0 };
    struct stat original;
    int fd, replacement_fd, did_truncate = 0;
    ssize_t n;

    fd = mkstemp(path);
    assert(fd >= 0);
    assert(fstat(fd, &original) == 0);
    assert(pptpd_pidfile_path_matches(path, original.st_dev,
                                      original.st_ino) == 0);

    replacement_path_for_write = path;
    replacement_completed = 0;
    assert(pptpd_pidfile_write_record_with_state(
               fd, 431, pptpd_pidfile_system_truncate,
               replace_pidfile_path_during_write, &did_truncate) == 0);
    assert(did_truncate == 1 && replacement_completed == 1);
    assert(close(fd) == 0);

    errno = 0;
    assert(pptpd_pidfile_path_matches(path, original.st_dev,
                                      original.st_ino) == -1);
    assert(errno == ESTALE);

    replacement_fd = open(path, O_RDONLY);
    assert(replacement_fd >= 0);
    n = read(replacement_fd, content, sizeof(content));
    assert(n == 4 && memcmp(content, "keep", 4) == 0);
    assert(close(replacement_fd) == 0);
    assert(unlink(path) == 0);
    replacement_path_for_write = NULL;
}

static void test_bounded_eintr_and_truncate_failure(void)
{
    memset(&state, 0, sizeof(state));
    assert(pptpd_pidfile_write_record_with(12, 431, fake_truncate,
                                           endless_eintr) == -1);
    assert(errno == EINTR);
    assert(state.calls == PPTPD_PIDFILE_MAX_EINTR + 1U);

    {
        int did_truncate = 1;

        memset(&state, 0, sizeof(state));
        state.fail_truncate = 1;
        assert(pptpd_pidfile_write_record_with_state(
                   12, 431, fake_truncate, partial_writer,
                   &did_truncate) == -1);
        assert(errno == EIO);
        assert(did_truncate == 0);
    }
}

int main(void)
{
    test_child_cleanup_policy();
    test_fd_policy();
    test_partial_and_interrupted_writes();
    test_bounded_eintr_and_truncate_failure();
    test_partial_write_cleanup();
    test_cleanup_rejects_replaced_target();
    test_path_match_rejects_added_hardlink();
    test_pidfile_publication_rejects_replaced_target();
    puts("PoPToP pidfile policy regression: PASS");
    return 0;
}
