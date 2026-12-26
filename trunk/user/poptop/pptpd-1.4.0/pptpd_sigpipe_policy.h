#ifndef PPTPD_SIGPIPE_POLICY_H
#define PPTPD_SIGPIPE_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>

typedef ssize_t (*pptpd_sigpipe_write_fn)(int, const void *, size_t);
typedef ssize_t (*pptpd_sigpipe_read_fn)(int, void *, size_t);

static inline int
pptpd_sigpipe_read_event(int fd, int *signum,
                         pptpd_sigpipe_read_fn read_fn)
{
    ssize_t bytes;
    int read_errno;

    if (fd < 0 || signum == NULL || read_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    do {
        errno = 0;
        bytes = read_fn(fd, signum, sizeof(*signum));
        read_errno = errno;
    } while (bytes < 0 && read_errno == EINTR);

    if (bytes < 0) {
        errno = read_errno ? read_errno : EIO;
        return -1;
    }
    if (bytes != (ssize_t)sizeof(*signum)) {
        errno = bytes == 0 ? EPIPE : EIO;
        return -1;
    }

    return 0;
}

typedef int (*pptpd_sigpipe_fcntl_fn)(int, int, int);
typedef int (*pptpd_sigpipe_sigaction_fn)(int, const struct sigaction *,
                                          struct sigaction *);

/* Install a signal handler and propagate sigaction(2) errors. */
static inline int
pptpd_sigpipe_assign_handler(int signum, void (*handler)(int),
                             pptpd_sigpipe_sigaction_fn sigaction_fn)
{
    struct sigaction action;

    if (signum <= 0 || handler == NULL || sigaction_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    memset(&action, 0, sizeof(action));
    action.sa_handler = handler;
    if (sigemptyset(&action.sa_mask) < 0)
        return -1;

    return sigaction_fn(signum, &action, NULL);
}

/*
 * Make a signal-pipe descriptor close-on-exec, and optionally nonblocking.
 * Preserve existing descriptor/status flags; stop on the first fcntl error.
 */
static inline int
pptpd_sigpipe_configure_descriptor(int fd, int nonblock_flag,
                                   pptpd_sigpipe_fcntl_fn fcntl_fn)
{
    int flags;

    if (fd < 0 || fcntl_fn == NULL) {
        errno = EINVAL;
        return -1;
    }

    flags = fcntl_fn(fd, F_GETFD, 0);
    if (flags < 0)
        return -1;
    if (fcntl_fn(fd, F_SETFD, flags | FD_CLOEXEC) < 0)
        return -1;

    if (nonblock_flag == 0)
        return 0;

    flags = fcntl_fn(fd, F_GETFL, 0);
    if (flags < 0)
        return -1;
    if (fcntl_fn(fd, F_SETFL, flags | nonblock_flag) < 0)
        return -1;

    return 0;
}

/*
 * Write one atomic signal-number record without leaking changes to errno
 * into the interrupted code. EAGAIN means the nonblocking pipe already has
 * queued wakeup data; the caller separately preserves termination requests.
 */
static inline int
pptpd_sigpipe_write_event(int fd, int signum,
                          pptpd_sigpipe_write_fn write_fn)
{
    int saved_errno = errno;
    int write_errno;
    ssize_t written;

    if (fd < 0 || signum <= 0 || write_fn == NULL) {
        errno = saved_errno;
        return EINVAL;
    }

    do {
        errno = 0;
        written = write_fn(fd, &signum, sizeof(signum));
        write_errno = errno;
    } while (written < 0 && write_errno == EINTR);

    errno = saved_errno;
    if (written == (ssize_t)sizeof(signum))
        return 0;
    if (written < 0 && write_errno != 0)
        return write_errno;
    return EIO;
}

/*
 * Sticky lifecycle events take priority over ordinary queued notifications.
 * Shutdown wins over child reaping; child reaping wins over unrelated events.
 */
static inline int
pptpd_sigpipe_prefer_events(int queued_signum,
                            sig_atomic_t child_pending,
                            sig_atomic_t termination_pending,
                            int child_signum,
                            int termination_signum)
{
    if (termination_pending)
        return termination_signum;
    if (child_pending)
        return child_signum;
    return queued_signum;
}

#endif /* PPTPD_SIGPIPE_POLICY_H */
