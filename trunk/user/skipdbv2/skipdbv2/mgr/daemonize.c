#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <ev.h>

#ifndef __MINGW32__
#include <sys/socket.h>
#include <sys/wait.h>
#include "daemonize_ready_policy.h"
#include "skipd_pidfile_policy.h"

static int daemon_handshake_fd = -1;

static void
skipd_daemon_child_fail(int fd, int error_number)
{
    if (error_number <= 0)
        error_number = EIO;
    (void)skipd_daemon_send_message(fd, -1, error_number, send);
    close(fd);
    _exit(EXIT_FAILURE);
}

static int
skipd_same_pidfile(const char *path, const struct stat *identity)
{
    struct stat current;

    if (path == NULL || identity == NULL || lstat(path, &current) != 0)
        return 0;
    return S_ISREG(current.st_mode) && current.st_nlink == 1 &&
        current.st_uid == geteuid() &&
        current.st_dev == identity->st_dev &&
        current.st_ino == identity->st_ino;
}

static void
skipd_remove_pidfile_if_same(const char *path,
                             const struct stat *identity)
{
    if (skipd_same_pidfile(path, identity))
        (void)unlink(path);
}

static int
skipd_write_pidfile(const char *path, pid_t child,
                    struct stat *opened_identity)
{
    int fd = -1;
    int saved_error = 0;
    char pid_text[32];
    int pid_length;
    size_t written = 0;
    struct stat path_identity;

    if (path == NULL || *path == '\0' || child <= 0 ||
        opened_identity == NULL) {
        errno = EINVAL;
        return -1;
    }
#ifdef O_NOFOLLOW
    fd = open(path, O_WRONLY | O_CREAT | O_NOFOLLOW | O_NONBLOCK
#ifdef O_CLOEXEC
        | O_CLOEXEC
#endif
        , 0600);
#else
    errno = ENOTSUP;
    return -1;
#endif
    if (fd < 0)
        return -1;

    if (fstat(fd, opened_identity) != 0) {
        saved_error = errno ? errno : EIO;
        goto fail;
    }
    if (!S_ISREG(opened_identity->st_mode) ||
        opened_identity->st_nlink != 1 ||
        opened_identity->st_uid != geteuid()) {
        saved_error = EPERM;
        goto fail;
    }
    if (lstat(path, &path_identity) != 0) {
        saved_error = errno ? errno : EIO;
        goto fail;
    }
    if (!S_ISREG(path_identity.st_mode) ||
        path_identity.st_nlink != 1 ||
        path_identity.st_uid != geteuid() ||
        path_identity.st_dev != opened_identity->st_dev ||
        path_identity.st_ino != opened_identity->st_ino) {
        saved_error = EPERM;
        goto fail;
    }
    if (fchmod(fd, 0600) != 0 || ftruncate(fd, 0) != 0) {
        saved_error = errno ? errno : EIO;
        goto fail;
    }

    pid_length = snprintf(pid_text, sizeof(pid_text), "%ld\n",
                          (long)child);
    if (pid_length <= 0 || (size_t)pid_length >= sizeof(pid_text)) {
        saved_error = EOVERFLOW;
        goto fail;
    }
    while (written < (size_t)pid_length) {
        ssize_t count = write(fd, pid_text + written,
                              (size_t)pid_length - written);
        if (count < 0) {
            if (errno == EINTR)
                continue;
            saved_error = errno ? errno : EIO;
            goto fail;
        }
        if (count == 0) {
            saved_error = EIO;
            goto fail;
        }
        written += (size_t)count;
    }

    if (fsync(fd) != 0) {
        saved_error = errno ? errno : EIO;
        goto fail;
    }
    if (fstat(fd, opened_identity) != 0) {
        saved_error = errno ? errno : EIO;
        goto fail;
    }
    if (!skipd_same_pidfile(path, opened_identity)) {
        saved_error = EPERM;
        goto fail;
    }
    if (close(fd) != 0) {
        fd = -1;
        saved_error = errno ? errno : EIO;
        skipd_remove_pidfile_if_same(path, opened_identity);
        errno = saved_error;
        return -1;
    }
    return 0;

fail:
    if (fd >= 0)
        (void)close(fd);
    if (opened_identity->st_ino != 0)
        skipd_remove_pidfile_if_same(path, opened_identity);
    errno = saved_error ? saved_error : EIO;
    return -1;
}

static void
skipd_wait_for_child(pid_t child)
{
    int status;
    pid_t waited;

    if (child <= 0)
        return;
    do {
        waited = waitpid(child, &status, 0);
    } while (waited < 0 && errno == EINTR);
}

static void
skipd_kill_and_reap_child(pid_t child)
{
    int kill_result;

    if (child <= 0)
        return;
    do {
        kill_result = kill(child, SIGKILL);
    } while (kill_result != 0 && errno == EINTR);
    if (kill_result != 0 && errno != ESRCH)
        return;
    skipd_wait_for_child(child);
}

static int
skipd_set_cloexec(int fd)
{
    int flags = fcntl(fd, F_GETFD);

    if (flags < 0)
        return -1;
    return fcntl(fd, F_SETFD, flags | FD_CLOEXEC);
}
#endif

int
skipd_daemonize(char *path)
{
#ifdef __MINGW32__
    (void)path;
    return 0;
#else
    int handshake[2] = { -1, -1 };
    pid_t child;
    int message_status = -1;
    int message_error = 0;
    int saved_error;
    struct stat pidfile_identity;

    memset(&pidfile_identity, 0, sizeof(pidfile_identity));
    if (socketpair(AF_UNIX, SOCK_STREAM, 0, handshake) != 0)
        return -1;
    if (skipd_set_cloexec(handshake[0]) != 0 ||
        skipd_set_cloexec(handshake[1]) != 0) {
        saved_error = errno ? errno : EIO;
        close(handshake[0]);
        close(handshake[1]);
        errno = saved_error;
        return -1;
    }

    child = fork();
    if (child < 0) {
        saved_error = errno ? errno : EIO;
        close(handshake[0]);
        close(handshake[1]);
        errno = saved_error;
        return -1;
    }

    if (child == 0) {
        pid_t session_id;

        close(handshake[0]);
        daemon_handshake_fd = handshake[1];

        if (signal(SIGCHLD, SIG_DFL) == SIG_ERR ||
            signal(SIGTSTP, SIG_IGN) == SIG_ERR ||
            signal(SIGTTOU, SIG_IGN) == SIG_ERR ||
            signal(SIGTTIN, SIG_IGN) == SIG_ERR ||
            signal(SIGHUP, SIG_IGN) == SIG_ERR)
            skipd_daemon_child_fail(daemon_handshake_fd,
                                    errno ? errno : EIO);

        umask(0);
        session_id = setsid();
        if (session_id < 0)
            skipd_daemon_child_fail(daemon_handshake_fd,
                                    errno ? errno : EIO);
        if (chdir("/") != 0)
            skipd_daemon_child_fail(daemon_handshake_fd,
                                    errno ? errno : EIO);

        if (freopen("/dev/null", "r", stdin) == NULL)
            skipd_daemon_child_fail(daemon_handshake_fd,
                                    errno ? errno : EIO);
        if (freopen("/dev/null", "w", stdout) == NULL)
            skipd_daemon_child_fail(daemon_handshake_fd,
                                    errno ? errno : EIO);
        if (freopen("/dev/null", "w", stderr) == NULL)
            skipd_daemon_child_fail(daemon_handshake_fd,
                                    errno ? errno : EIO);

        return 0;
    }

    close(handshake[1]);
    if (skipd_daemon_receive_message(handshake[0], &message_status,
                                     &message_error, recv) != 0 ||
        message_status != 0) {
        saved_error = message_status == -1 && message_error > 0
            ? message_error : (errno ? errno : EPROTO);
        close(handshake[0]);
        skipd_kill_and_reap_child(child);
        errno = saved_error;
        return -1;
    }

    if (skipd_write_pidfile(path, child, &pidfile_identity) != 0) {
        saved_error = errno ? errno : EIO;
        (void)skipd_daemon_send_message(handshake[0], -1,
                                        saved_error, send);
        close(handshake[0]);
        skipd_wait_for_child(child);
        errno = saved_error;
        return -1;
    }

    if (skipd_daemon_send_message(handshake[0], 0, 0, send) != 0) {
        saved_error = errno ? errno : EIO;
        skipd_remove_pidfile_if_same(path, &pidfile_identity);
        close(handshake[0]);
        skipd_wait_for_child(child);
        errno = saved_error;
        return -1;
    }

    close(handshake[0]);
    exit(EXIT_SUCCESS);
#endif
}

int
skipd_daemonize_ready(const char *path)
{
#ifdef __MINGW32__
    (void)path;
    return 0;
#else
    int message_status = -1;
    int message_error = 0;
    int fd = daemon_handshake_fd;

    if (fd < 0) {
        errno = EINVAL;
        return -1;
    }
    daemon_handshake_fd = -1;

    if (skipd_daemon_send_message(fd, 0, 0, send) != 0) {
        int saved_error = errno ? errno : EIO;
        close(fd);
        errno = saved_error;
        return -1;
    }
    if (skipd_daemon_receive_message(fd, &message_status,
                                     &message_error, recv) != 0) {
        int saved_error = errno ? errno : EPROTO;
        close(fd);
        /*
         * EOF after publication means the launcher disappeared before its
         * final acknowledgement. Retire only a PID file still naming us.
         */
        (void)skipd_pidfile_remove_if_owned(path, getpid());
        errno = saved_error;
        return -1;
    }
    if (message_status != 0) {
        /* The launcher explicitly rejected startup before publication. */
        int saved_error = message_error > 0 ? message_error : EPROTO;
        close(fd);
        errno = saved_error;
        return -1;
    }
    close(fd);
    return 0;
#endif
}
