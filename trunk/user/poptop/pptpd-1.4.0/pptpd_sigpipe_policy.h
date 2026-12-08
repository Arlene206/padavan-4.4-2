#ifndef PPTPD_SIGPIPE_POLICY_H
#define PPTPD_SIGPIPE_POLICY_H

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <sys/types.h>

typedef ssize_t (*pptpd_sigpipe_write_fn)(int, const void *, size_t);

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

/* A sticky termination request takes precedence over an older queued event. */
static inline int
pptpd_sigpipe_prefer_termination(int queued_signum,
                                 sig_atomic_t termination_pending,
                                 int termination_signum)
{
    return termination_pending ? termination_signum : queued_signum;
}

#endif /* PPTPD_SIGPIPE_POLICY_H */
