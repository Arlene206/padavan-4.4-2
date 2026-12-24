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

#include "../mgr/skipd_pidfile_policy.h"

static void
write_file(const char *path, const char *contents)
{
    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    size_t length = strlen(contents);
    size_t written = 0;

    assert(fd >= 0);
    while (written < length) {
        ssize_t count = write(fd, contents + written, length - written);

        if (count < 0 && errno == EINTR)
            continue;
        assert(count > 0);
        written += (size_t)count;
    }
    assert(close(fd) == 0);
}

static int
path_exists(const char *path)
{
    struct stat st;

    return lstat(path, &st) == 0;
}

int
main(void)
{
    char directory[] = "/tmp/skipd-pidfile-test-XXXXXX";
    char path[256];
    char target[256];
    char link_path[256];
    char pid_text[32];
    char other_pid_text[32];
    int pid_length;
    int other_pid_length;
    int fd;
    struct stat st;
    pid_t other_pid = getpid() + 1000;

    assert(mkdtemp(directory) != NULL);
    assert(snprintf(path, sizeof(path), "%s/skipd.pid", directory) > 0);
    assert(snprintf(target, sizeof(target), "%s/target", directory) > 0);
    assert(snprintf(link_path, sizeof(link_path), "%s/link", directory) > 0);

    /* Missing files are an idempotent no-op. */
    assert(skipd_pidfile_remove_if_owned(path, getpid()) == 0);
    assert(errno == 0);

    /* A valid PID file for this process is removed. */
    pid_length = snprintf(pid_text, sizeof(pid_text), "%ld\n", (long)getpid());
    assert(pid_length > 0 && (size_t)pid_length < sizeof(pid_text));
    write_file(path, pid_text);
    assert(skipd_pidfile_remove_if_owned(path, getpid()) == 1);
    assert(!path_exists(path));

    /* A valid but different PID is not this process's authority to unlink. */
    other_pid_length = snprintf(other_pid_text, sizeof(other_pid_text),
                                "%ld\n", (long)other_pid);
    assert(other_pid_length > 0 &&
           (size_t)other_pid_length < sizeof(other_pid_text));
    write_file(path, other_pid_text);
    assert(skipd_pidfile_remove_if_owned(path, getpid()) == 0);
    assert(path_exists(path));
    assert(unlink(path) == 0);

    /* Malformed/truncated content must fail closed and remain untouched. */
    write_file(path, "not-a-pid\n");
    errno = 0;
    assert(skipd_pidfile_remove_if_owned(path, getpid()) == -1);
    assert(errno == EINVAL);
    assert(path_exists(path));
    assert(unlink(path) == 0);

    /* A PID-only legacy file without the writer's newline is not trusted. */
    write_file(path, "12345");
    errno = 0;
    assert(skipd_pidfile_remove_if_owned(path, getpid()) == -1);
    assert(errno == EINVAL);
    assert(path_exists(path));
    assert(unlink(path) == 0);

    /* Symlink and hard-link paths are rejected without deleting either link. */
    write_file(target, pid_text);
    assert(symlink(target, path) == 0);
    assert(skipd_pidfile_remove_if_owned(path, getpid()) == -1);
    assert(path_exists(path));
    assert(path_exists(target));
    assert(unlink(path) == 0);

    write_file(path, pid_text);
    assert(link(path, link_path) == 0);
    errno = 0;
    assert(skipd_pidfile_remove_if_owned(path, getpid()) == -1);
    assert(errno == EPERM);
    assert(path_exists(path));
    assert(path_exists(link_path));
    assert(unlink(path) == 0);
    assert(unlink(link_path) == 0);

    /* Non-regular paths are rejected as well. */
    assert(mkdir(path, 0700) == 0);
    errno = 0;
    assert(skipd_pidfile_remove_if_owned(path, getpid()) == -1);
    assert(errno == EPERM);
    assert(rmdir(path) == 0);

    /* An inode replaced after opening must never be removed. */
    write_file(path, pid_text);
    fd = open(path, O_RDONLY);
    assert(fd >= 0);
    assert(fstat(fd, &st) == 0);
    assert(close(fd) == 0);
    assert(unlink(path) == 0);
    write_file(path, other_pid_text);
    assert(skipd_pidfile_remove_if_owned(path, getpid()) == 0);
    assert(path_exists(path));
    assert(unlink(path) == 0);

    assert(unlink(target) == 0);
    assert(rmdir(directory) == 0);
    puts("skipd PID-file ownership and orderly cleanup policy: PASS");
    return 0;
}
