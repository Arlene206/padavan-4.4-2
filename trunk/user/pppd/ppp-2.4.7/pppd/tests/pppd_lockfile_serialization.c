#define _GNU_SOURCE 1
#include <assert.h>
#include <errno.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "pppd_lockfile_policy.h"

static void
read_one(int fd, char expected)
{
    char value = '\0';
    ssize_t count;

    do {
        count = read(fd, &value, 1);
    } while (count < 0 && errno == EINTR);
    assert(count == 1);
    assert(value == expected);
}

static void
test_competing_processes_are_serialized(void)
{
    char directory[] = "/tmp/pppd-lock-guard-XXXXXX";
    char guard_path[256];
    int parent_guard;
    int pipe_fds[2];
    pid_t child;
    int status;
    struct pollfd event;

    assert(mkdtemp(directory) != NULL);
    assert(snprintf(guard_path, sizeof(guard_path), "%s/guard", directory) > 0);
    parent_guard = pppd_lockfile_guard_acquire(guard_path);
    assert(parent_guard >= 0);
    assert(pipe(pipe_fds) == 0);

    child = fork();
    assert(child >= 0);
    if (child == 0) {
        int child_guard;
        char result;

        close(pipe_fds[0]);
        /* Drop the inherited descriptor; acquire a separate open-file lock. */
        close(parent_guard);
        child_guard = pppd_lockfile_guard_acquire(guard_path);
        result = child_guard >= 0 ? 'A' : 'F';
        (void)write(pipe_fds[1], &result, 1);
        if (child_guard >= 0)
            (void)pppd_lockfile_guard_release(child_guard);
        close(pipe_fds[1]);
        _exit(child_guard >= 0 ? 0 : 1);
    }

    close(pipe_fds[1]);
    event.fd = pipe_fds[0];
    event.events = POLLIN;
    event.revents = 0;
    assert(poll(&event, 1, 150) == 0);

    assert(pppd_lockfile_guard_release(parent_guard) == 0);
    event.revents = 0;
    assert(poll(&event, 1, 3000) == 1);
    read_one(pipe_fds[0], 'A');
    close(pipe_fds[0]);
    assert(waitpid(child, &status, 0) == child);
    assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    assert(unlink(guard_path) == 0);
    assert(rmdir(directory) == 0);
}

static void
test_guard_rejects_symlinks(void)
{
    char directory[] = "/tmp/pppd-lock-guard-link-XXXXXX";
    char target[256];
    char link_path[256];
    int fd;

    assert(mkdtemp(directory) != NULL);
    assert(snprintf(target, sizeof(target), "%s/target", directory) > 0);
    assert(snprintf(link_path, sizeof(link_path), "%s/guard", directory) > 0);
    fd = open(target, O_CREAT | O_RDWR | O_EXCL, 0600);
    assert(fd >= 0);
    assert(close(fd) == 0);
    assert(symlink(target, link_path) == 0);

    errno = 0;
    assert(pppd_lockfile_guard_acquire(link_path) == -1);
    assert(errno == ELOOP);

    assert(unlink(link_path) == 0);
    assert(unlink(target) == 0);
    assert(rmdir(directory) == 0);
}

static void
test_guard_rejects_hardlinks(void)
{
    char directory[] = "/tmp/pppd-lock-guard-hardlink-XXXXXX";
    char target[256];
    char alias[256];
    int fd;

    assert(mkdtemp(directory) != NULL);
    assert(snprintf(target, sizeof(target), "%s/target", directory) > 0);
    assert(snprintf(alias, sizeof(alias), "%s/alias", directory) > 0);
    fd = open(target, O_CREAT | O_RDWR | O_EXCL, 0600);
    assert(fd >= 0);
    assert(close(fd) == 0);
    assert(link(target, alias) == 0);

    errno = 0;
    assert(pppd_lockfile_guard_acquire(target) == -1);
    assert(errno == EPERM);

    assert(unlink(alias) == 0);
    assert(unlink(target) == 0);
    assert(rmdir(directory) == 0);
}

int
main(void)
{
    test_competing_processes_are_serialized();
    test_guard_rejects_symlinks();
    test_guard_rejects_hardlinks();
    puts("PPPD device lockfile serialization policy: PASS");
    return 0;
}
