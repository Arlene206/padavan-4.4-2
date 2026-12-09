#ifndef RP_L2TP_SIGNAL_PIPE_POLICY_H
#define RP_L2TP_SIGNAL_PIPE_POLICY_H

#include <errno.h>
#include <signal.h>
#include <stddef.h>
#include <sys/types.h>

typedef ssize_t (*rp_l2tp_signal_write_fn)(int fd, const void *buffer,
                                           size_t length);

/*
 * write() is async-signal-safe, but it may still change errno on failure.
 * Preserve the interrupted code's errno across this signal-pipe wakeup.
 * A full pipe is already readable, so the caller's coalescing flag still
 * suppresses redundant one-byte notifications.
 */
static inline void
rp_l2tp_signal_pipe_wakeup(int fd, volatile sig_atomic_t *pipe_full,
                           int signal_number,
                           rp_l2tp_signal_write_fn write_fn)
{
    int saved_errno = errno;

    if (pipe_full != NULL && !*pipe_full && write_fn != NULL) {
        ssize_t written;
        int write_errno;

        errno = 0;
        written = write_fn(fd, &signal_number, 1);
        write_errno = errno;

        /*
         * A one-byte write is atomic: success means the pipe is readable;
         * EAGAIN means it is already full/readable. EINTR and other failures
         * do not establish either condition, so leave the flag clear and let
         * a subsequent signal retry the wakeup.
         */
        if (written == 1 || (written < 0 && write_errno == EAGAIN))
            *pipe_full = 1;
    }

    errno = saved_errno;
}

#endif /* RP_L2TP_SIGNAL_PIPE_POLICY_H */
