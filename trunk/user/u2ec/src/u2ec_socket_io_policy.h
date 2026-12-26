#ifndef U2EC_SOCKET_IO_POLICY_H
#define U2EC_SOCKET_IO_POLICY_H

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stddef.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <sys/types.h>
#include <unistd.h>

#define U2EC_IO_MAX_EINTR_RETRIES 8U

static inline int
u2ec_io_retry_on_eintr(unsigned int *interruptions)
{
    if (!interruptions) {
        errno = EINVAL;
        return 0;
    }
    if (*interruptions >= U2EC_IO_MAX_EINTR_RETRIES)
        return 0;
    ++*interruptions;
    return 1;
}

static inline void
u2ec_io_retry_progress(unsigned int *interruptions)
{
    if (interruptions)
        *interruptions = 0;
}

/*
 * Open only the daemon's intended FIFO. O_NOFOLLOW prevents a symlink swap
 * from redirecting the descriptor; fstat verifies the object actually opened
 * is a FIFO before it can enter select() or fd_set.
 */
static inline int
u2ec_open_fifo_nonblocking(const char *path)
{
    struct stat status;
    int fd, saved_errno;

    if (!path || path[0] == '\0') {
        errno = EINVAL;
        return -1;
    }

    fd = open(path, O_RDWR | O_NONBLOCK | O_NOFOLLOW);
    if (fd < 0)
        return -1;

    if (fstat(fd, &status) < 0)
        goto fail;
    if (!S_ISFIFO(status.st_mode)) {
        errno = EINVAL;
        goto fail;
    }

    return fd;

fail:
    saved_errno = errno ? errno : EIO;
    (void)close(fd);
    errno = saved_errno;
    return -1;
}

/*
 * Send one scheduler event through the service-owned FIFO. O_NOFOLLOW and
 * fstat bind the notification to a real FIFO rather than a replaced path.
 */
typedef ssize_t (*u2ec_fifo_write_call_fn)(int, const void *, size_t);

static inline int
u2ec_write_fifo_event_with(const char *path, char event,
                           u2ec_fifo_write_call_fn write_call)
{
    struct stat status;
    unsigned int interruptions = 0;
    int fd, saved_errno;
    ssize_t result;

    if (!path || path[0] == '\0' || event == '\0' || !write_call) {
        errno = EINVAL;
        return -1;
    }
    fd = open(path, O_WRONLY | O_NONBLOCK | O_NOFOLLOW);
    if (fd < 0)
        return -1;
    if (fstat(fd, &status) < 0)
        goto fail;
    if (!S_ISFIFO(status.st_mode)) {
        errno = EINVAL;
        goto fail;
    }
    do {
        result = write_call(fd, &event, 1U);
    } while (result < 0 && errno == EINTR &&
             u2ec_io_retry_on_eintr(&interruptions));
    if (result != 1) {
        if (result >= 0)
            errno = EIO;
        goto fail;
    }
    if (close(fd) < 0)
        return -1;
    return 0;

fail:
    saved_errno = errno ? errno : EIO;
    (void)close(fd);
    errno = saved_errno;
    return -1;
}

static inline int
u2ec_write_fifo_event(const char *path, char event)
{
    return u2ec_write_fifo_event_with(path, event, write);
}

#define U2EC_CONFIG_COMMAND_UNKNOWN    0
#define U2EC_CONFIG_COMMAND_GETNAME    1
#define U2EC_CONFIG_COMMAND_GETCONFIG  2

/* Bound each fixed-size discovery command field against slow byte trickles. */
#define U2EC_DISCOVERY_COMMAND_TIMEOUT_SECONDS 1U

/* Close a socket whose initialization failed without losing the cause. */
static inline int
u2ec_close_failed_socket(int fd)
{
    int saved_errno = errno;

    if (fd >= 0)
        (void)close(fd);
    errno = saved_errno;
    return -1;
}

/*
 * The discovery protocol uses fixed command tokens (7 and 9 bytes), not
 * NUL-terminated strings. Do not accept an incomplete TCP read as a command.
 */
static inline int
u2ec_config_command_kind(const char *message, size_t length)
{
    if (!message)
        return U2EC_CONFIG_COMMAND_UNKNOWN;
    if (length == 7U && memcmp(message, "GETNAME", 7U) == 0)
        return U2EC_CONFIG_COMMAND_GETNAME;
    if (length == 9U && memcmp(message, "GETCONFIG", 9U) == 0)
        return U2EC_CONFIG_COMMAND_GETCONFIG;
    return U2EC_CONFIG_COMMAND_UNKNOWN;
}

/*
 * The daemon mirrors descriptors in fd_set and fd_in_use. Both have finite
 * capacities; check both before indexing or passing a descriptor to FD_SET.
 */
static inline int
u2ec_fd_is_usable(int fd, size_t tracked_capacity)
{
    return fd >= 0 && fd < FD_SETSIZE && (size_t)fd < tracked_capacity;
}

/*
 * select() may modify the supplied fd_sets even when interrupted. Always
 * rebuild the working set from the immutable master set before retrying.
 * Returning the actual select result (rather than its EINTR comparison)
 * also preserves non-EINTR errors for the caller.
 */
typedef int (*u2ec_select_call_fn)(int, fd_set *, fd_set *, fd_set *,
                                   struct timeval *);

static inline int
u2ec_select_readable_retry_with(int nfds, const fd_set *master,
                                fd_set *readfds,
                                u2ec_select_call_fn select_call)
{
    unsigned int interruptions = 0;
    int result;

    if (nfds < 0 || nfds > FD_SETSIZE || !master || !readfds ||
        !select_call) {
        errno = EINVAL;
        return -1;
    }

    do {
        *readfds = *master;
        result = select_call(nfds, readfds, NULL, NULL, NULL);
    } while (result < 0 && errno == EINTR &&
             u2ec_io_retry_on_eintr(&interruptions));

    return result;
}

static inline int
u2ec_select_readable_retry(int nfds, const fd_set *master, fd_set *readfds)
{
    return u2ec_select_readable_retry_with(nfds, master, readfds, select);
}

/*
 * pselect atomically applies wait_mask while waiting. When the requested
 * signal sets interrupt_pending, return EINTR to the event loop so it can
 * perform the work in ordinary thread context; unrelated EINTRs are retried.
 */
typedef int (*u2ec_pselect_call_fn)(int, fd_set *, fd_set *, fd_set *,
                                    const struct timespec *, const sigset_t *);

static inline int
u2ec_pselect_readable_retry_with(int nfds, const fd_set *master,
                                 fd_set *readfds, const sigset_t *wait_mask,
                                 const volatile sig_atomic_t *interrupt_pending,
                                 u2ec_pselect_call_fn pselect_call)
{
    unsigned int interruptions = 0;
    int result;

    if (nfds < 0 || nfds > FD_SETSIZE || !master || !readfds ||
        !wait_mask || !interrupt_pending || !pselect_call) {
        errno = EINVAL;
        return -1;
    }

    do {
        *readfds = *master;
        result = pselect_call(nfds, readfds, NULL, NULL, NULL, wait_mask);
    } while (result < 0 && errno == EINTR && !*interrupt_pending &&
             u2ec_io_retry_on_eintr(&interruptions));

    return result;
}

static inline int
u2ec_pselect_readable_retry(int nfds, const fd_set *master, fd_set *readfds,
                            const sigset_t *wait_mask,
                            const volatile sig_atomic_t *interrupt_pending)
{
    return u2ec_pselect_readable_retry_with(nfds, master, readfds, wait_mask,
                                            interrupt_pending, pselect);
}


/* Use monotonic absolute deadlines for all bounded U2EC TCP transactions. */
static inline int
u2ec_timespec_is_valid(const struct timespec *value)
{
    return value != NULL && value->tv_sec >= 0 &&
           value->tv_nsec >= 0 && value->tv_nsec < 1000000000L;
}

static inline int
u2ec_timespec_deadline_after_seconds(const struct timespec *started,
                                     unsigned long seconds,
                                     struct timespec *deadline)
{
    if (!u2ec_timespec_is_valid(started) || !deadline) {
        errno = EINVAL;
        return -1;
    }
    if (seconds > (unsigned long)LONG_MAX ||
        (unsigned long)started->tv_sec >
            (unsigned long)LONG_MAX - seconds) {
        errno = EOVERFLOW;
        return -1;
    }

    deadline->tv_sec = started->tv_sec + (time_t)seconds;
    deadline->tv_nsec = started->tv_nsec;
    return 0;
}

/*
 * Convert a monotonic deadline delta to select()'s timeval, rounding up to
 * avoid expiring a transaction early due to timeval's microsecond precision.
 */
static inline int
u2ec_timespec_remaining(const struct timespec *deadline,
                        const struct timespec *now,
                        struct timeval *remaining)
{
    time_t seconds;
    long nanoseconds;
    unsigned long microseconds;

    if (!u2ec_timespec_is_valid(deadline) ||
        !u2ec_timespec_is_valid(now) || !remaining) {
        errno = EINVAL;
        return -1;
    }
    if (now->tv_sec > deadline->tv_sec ||
        (now->tv_sec == deadline->tv_sec &&
         now->tv_nsec >= deadline->tv_nsec)) {
        errno = ETIMEDOUT;
        return 0;
    }

    seconds = deadline->tv_sec - now->tv_sec;
    nanoseconds = deadline->tv_nsec - now->tv_nsec;
    if (nanoseconds < 0) {
        seconds--;
        nanoseconds += 1000000000L;
    }

    microseconds = (unsigned long)(nanoseconds + 999L) / 1000UL;
    if (microseconds >= 1000000UL) {
        seconds++;
        microseconds = 0UL;
    }
    remaining->tv_sec = seconds;
    remaining->tv_usec = (suseconds_t)microseconds;
    return 1;
}

/*
 * Complete a TCP write without allowing a disconnected client to deliver
 * SIGPIPE to the whole printer daemon. The U2EC TCP sockets are blocking;
 * retry interruptions and treat zero progress as a broken stream.
 */
#define U2EC_CLIENT_SEND_TIMEOUT_SECONDS 10U

static inline ssize_t
u2ec_send_all_no_sigpipe_timeout(int fd, const void *buffer, size_t length,
                                 unsigned int timeout_seconds)
{
    const unsigned char *bytes = (const unsigned char *)buffer;
    size_t sent = 0;
    struct timespec deadline, now;
    struct timeval remaining, wait_time;
    fd_set writefds;
    int remaining_status, ready;
    ssize_t result;

    if (length == 0U)
        return 0;
    if (fd < 0 || fd >= FD_SETSIZE || !buffer || timeout_seconds == 0U) {
        errno = EINVAL;
        return -1;
    }
    if (clock_gettime(CLOCK_MONOTONIC, &now) < 0)
        return -1;
    if (u2ec_timespec_deadline_after_seconds(
            &now, (unsigned long)timeout_seconds, &deadline) < 0)
        return -1;

    while (sent < length) {
        if (clock_gettime(CLOCK_MONOTONIC, &now) < 0)
            return -1;
        remaining_status = u2ec_timespec_remaining(
            &deadline, &now, &remaining);
        if (remaining_status <= 0)
            return -1;

        FD_ZERO(&writefds);
        FD_SET(fd, &writefds);
        wait_time = remaining;
        ready = select(fd + 1, NULL, &writefds, NULL, &wait_time);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (ready == 0) {
            errno = ETIMEDOUT;
            return -1;
        }

        result = send(fd, bytes + sent, length - sent,
                      MSG_NOSIGNAL | MSG_DONTWAIT);
        if (result > 0) {
            sent += (size_t)result;
        } else if (result == 0) {
            errno = EPIPE;
            return -1;
        } else if (errno == EINTR || errno == EAGAIN ||
                   errno == EWOULDBLOCK) {
            continue;
        } else {
            return -1;
        }
    }

    return (ssize_t)sent;
}

static inline ssize_t
u2ec_send_all_no_sigpipe(int fd, const void *buffer, size_t length)
{
    return u2ec_send_all_no_sigpipe_timeout(
        fd, buffer, length, U2EC_CLIENT_SEND_TIMEOUT_SECONDS);
}

/*
 * UDP datagrams are messages, not streams: accept only the exact discovery
 * token. MSG_TRUNC makes Linux return the original datagram length even when
 * the supplied buffer is shorter, so a "GETIP..." prefix cannot be mistaken
 * for a complete GETIP request. Retry only bounded EINTR interruptions.
 */
typedef ssize_t (*u2ec_recvfrom_call_fn)(
    int, void *, size_t, int, struct sockaddr *, socklen_t *);

static inline ssize_t
u2ec_recvfrom_exact_with(int fd, void *buffer, size_t length,
                         struct sockaddr *address, socklen_t *address_length,
                         u2ec_recvfrom_call_fn recvfrom_call)
{
    unsigned int interruptions = 0;
    socklen_t address_capacity = 0;

    if (fd < 0 || !buffer || length == 0U || !recvfrom_call ||
        ((address == NULL) != (address_length == NULL))) {
        errno = EINVAL;
        return -1;
    }

    if (address_length)
        address_capacity = *address_length;

    for (;;) {
        ssize_t result;

        if (address_length)
            *address_length = address_capacity;
        result = recvfrom_call(fd, buffer, length, MSG_TRUNC,
                               address, address_length);
        if (result >= 0) {
            if ((size_t)result != length) {
                errno = EMSGSIZE;
                return -1;
            }
            return result;
        }
        if (errno == EINTR &&
            u2ec_io_retry_on_eintr(&interruptions))
            continue;
        return -1;
    }
}

static inline ssize_t
u2ec_recvfrom_exact(int fd, void *buffer, size_t length,
                    struct sockaddr *address, socklen_t *address_length)
{
    return u2ec_recvfrom_exact_with(
        fd, buffer, length, address, address_length, recvfrom);
}

/*
 * Send one complete UDP datagram. Unlike a stream, a datagram must be sent
 * atomically; retry only EINTR and never treat a short positive result as a
 * successful discovery response.
 */
typedef ssize_t (*u2ec_sendto_call_fn)(
    int, const void *, size_t, int, const struct sockaddr *, socklen_t);

static inline ssize_t
u2ec_sendto_exact_with(int fd, const void *buffer, size_t length,
                       const struct sockaddr *address,
                       socklen_t address_length,
                       u2ec_sendto_call_fn sendto_call)
{
    unsigned int interruptions = 0;

    if (fd < 0 || !buffer || length == 0U || !sendto_call) {
        errno = EINVAL;
        return -1;
    }

    for (;;) {
        ssize_t result = sendto_call(fd, buffer, length, 0,
                                     address, address_length);

        if (result == (ssize_t)length)
            return result;
        if (result >= 0) {
            errno = EIO;
            return -1;
        }
        if (errno == EINTR &&
            u2ec_io_retry_on_eintr(&interruptions))
            continue;
        return -1;
    }
}

static inline ssize_t
u2ec_sendto_exact(int fd, const void *buffer, size_t length,
                 const struct sockaddr *address, socklen_t address_length)
{
    return u2ec_sendto_exact_with(
        fd, buffer, length, address, address_length, sendto);
}

/* Read one complete TCP frame field; EOF in the middle is a broken frame. */
typedef ssize_t (*u2ec_recv_call_fn)(int, void *, size_t, int);

static inline ssize_t
u2ec_recv_all_with(int fd, void *buffer, size_t length,
                   u2ec_recv_call_fn recv_call)
{
    unsigned char *bytes = (unsigned char *)buffer;
    unsigned int interruptions = 0;
    size_t received = 0;

    if (length == 0U)
        return 0;
    if (fd < 0 || !buffer || !recv_call) {
        errno = EINVAL;
        return -1;
    }

    while (received < length) {
        ssize_t result = recv_call(fd, bytes + received,
                                   length - received, 0);

        if (result > 0) {
            received += (size_t)result;
            u2ec_io_retry_progress(&interruptions);
        } else if (result == 0) {
            errno = ECONNRESET;
            return -1;
        } else if (errno == EINTR &&
                   u2ec_io_retry_on_eintr(&interruptions)) {
            continue;
        } else {
            return -1;
        }
    }

    return (ssize_t)received;
}

static inline ssize_t
u2ec_recv_all(int fd, void *buffer, size_t length)
{
    return u2ec_recv_all_with(fd, buffer, length, recv);
}

/*
 * Bound a complete TCP field, not just each individual recv() call. A peer
 * that trickles bytes must not keep the single U2EC event loop blocked forever.
 */
#define U2EC_CLIENT_FRAME_TIMEOUT_SECONDS 10U

static inline ssize_t
u2ec_recv_all_timeout(int fd, void *buffer, size_t length,
                      unsigned int timeout_seconds)
{
    unsigned char *bytes = (unsigned char *)buffer;
    size_t received = 0;
    struct timespec deadline, now;
    struct timeval remaining, wait_time;
    fd_set readfds;
    int remaining_status, ready;
    ssize_t result;

    if (length == 0U)
        return 0;
    if (fd < 0 || fd >= FD_SETSIZE || !buffer || timeout_seconds == 0U) {
        errno = EINVAL;
        return -1;
    }
    if (clock_gettime(CLOCK_MONOTONIC, &now) < 0)
        return -1;
    if (u2ec_timespec_deadline_after_seconds(
            &now, (unsigned long)timeout_seconds, &deadline) < 0)
        return -1;

    while (received < length) {
        if (clock_gettime(CLOCK_MONOTONIC, &now) < 0)
            return -1;
        remaining_status = u2ec_timespec_remaining(
            &deadline, &now, &remaining);
        if (remaining_status <= 0)
            return -1;

        FD_ZERO(&readfds);
        FD_SET(fd, &readfds);
        wait_time = remaining;
        ready = select(fd + 1, &readfds, NULL, NULL, &wait_time);
        if (ready < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (ready == 0) {
            errno = ETIMEDOUT;
            return -1;
        }

        result = recv(fd, bytes + received, length - received, MSG_DONTWAIT);
        if (result > 0) {
            received += (size_t)result;
        } else if (result == 0) {
            errno = ECONNRESET;
            return -1;
        } else if (errno == EINTR || errno == EAGAIN ||
                   errno == EWOULDBLOCK) {
            continue;
        } else {
            return -1;
        }
    }

    return (ssize_t)received;
}
/*
 * A FIFO with no writer reports readable EOF when opened read-only. U2EC
 * keeps an RDWR descriptor to suppress that idle wakeup; still treat EOF and
 * nonblocking races as "no event", never as an initialized control byte.
 */
typedef ssize_t (*u2ec_fifo_read_call_fn)(int, void *, size_t);

static inline int
u2ec_read_fifo_event_with(int fd, char *event,
                          u2ec_fifo_read_call_fn read_call)
{
    unsigned int interruptions = 0;
    ssize_t result;

    if (fd < 0 || !event || !read_call) {
        errno = EINVAL;
        return -1;
    }

    do {
        result = read_call(fd, event, 1U);
    } while (result < 0 && errno == EINTR &&
             u2ec_io_retry_on_eintr(&interruptions));

    if (result == 1)
        return 1;
    if (result == 0 || errno == EAGAIN || errno == EWOULDBLOCK)
        return 0;
    return -1;
}

static inline int
u2ec_read_fifo_event(int fd, char *event)
{
    return u2ec_read_fifo_event_with(fd, event, read);
}

/*
 * Normalize file_lock() failures. Some legacy failure paths, including the
 * same-process re-entry guard, return -1 without assigning errno.
 */
static inline int
u2ec_lock_acquisition_is_valid(int lock_fd, int lock_errno)
{
    if (lock_fd >= 0)
        return 1;

    errno = lock_errno != 0 ? lock_errno : EIO;
    return 0;
}

/*
 * Release an owned lock descriptor at most once. Invalidate the caller's
 * handle before close so later control-flow paths cannot release a reused fd.
 */
typedef void (*u2ec_lock_release_fn)(int);

static inline void
u2ec_release_lock_once(int *lock_fd, u2ec_lock_release_fn release)
{
    int owned_fd;

    if (!lock_fd || *lock_fd < 0 || !release)
        return;

    owned_fd = *lock_fd;
    *lock_fd = -1;
    release(owned_fd);
}

/* SizeBuffer is a signed, peer-controlled byte count for a fixed buffer. */
static inline int
u2ec_frame_size_is_valid(long frame_size, size_t minimum,
                           size_t capacity)
{
    return frame_size >= 0 && minimum <= capacity &&
           (size_t)frame_size >= minimum &&
           (size_t)frame_size <= capacity;
}

/*
 * Validate a USB URB's advertised payload before deriving a pointer or
 * passing a transfer length to libusb. All lengths are peer-controlled.
 */
static inline int
u2ec_urb_buffer_bounds_are_valid(long buffer_size,
                                 unsigned long urb_length,
                                 unsigned long minimum_urb_length,
                                 unsigned long transfer_length,
                                 size_t capacity)
{
    if (buffer_size < 0 || minimum_urb_length == 0UL ||
        (unsigned long)buffer_size > (unsigned long)capacity ||
        urb_length < minimum_urb_length ||
        urb_length > (unsigned long)buffer_size)
        return 0;

    return transfer_length <= (unsigned long)buffer_size - urb_length;
}

/*
 * Ensure that the peer's IRP BufferSize is backed by bytes in the actual TCP
 * frame, not merely by the zero-filled capacity of the daemon's staging area.
 * frame_size includes the fixed IRP prefix before Buffer.
 */
static inline int
u2ec_irp_frame_buffer_bounds_valid(long frame_size, long buffer_size,
                                   size_t buffer_offset,
                                   size_t buffer_capacity)
{
    size_t received_payload;

    if (frame_size < 0 || buffer_size < 0 ||
        buffer_offset > (size_t)frame_size)
        return 0;

    received_payload = (size_t)frame_size - buffer_offset;
    return received_payload <= buffer_capacity &&
           (size_t)buffer_size <= received_payload;
}

/* Validate an index before using it against an externally sized USB array. */
static inline int
u2ec_usb_index_is_valid(unsigned long index, unsigned long count)
{
    return count > 0UL && index < count;
}

/*
 * Pipe handles encode one-based configuration/interface/alternate indices
 * and an endpoint number biased by two. Check sentinels before subtraction.
 */
static inline int
u2ec_pipe_handle_decode(unsigned long pipe_handle,
                        unsigned long *config_index,
                        unsigned long *interface_index,
                        unsigned long *alternate_index,
                        unsigned long *endpoint_index)
{
    unsigned long config = (pipe_handle >> 12) & 0x0fUL;
    unsigned long interface = (pipe_handle >> 8) & 0x0fUL;
    unsigned long alternate = (pipe_handle >> 4) & 0x0fUL;
    unsigned long endpoint = pipe_handle & 0x0fUL;

    if (!config_index || !interface_index || !alternate_index ||
        !endpoint_index || config == 0UL || interface == 0UL ||
        alternate == 0UL || endpoint < 2UL) {
        errno = EINVAL;
        return 0;
    }
    *config_index = config - 1UL;
    *interface_index = interface - 1UL;
    *alternate_index = alternate - 1UL;
    *endpoint_index = endpoint - 2UL;
    return 1;
}


/*
 * Validate a variable-length USBD_INTERFACE_INFORMATION record before
 * reading or writing its pipe array and before advancing to the next record.
 */
static inline int
u2ec_urb_interface_record_bounds_valid(size_t record_length,
                                       size_t remaining_length,
                                       unsigned long pipe_count,
                                       size_t pipe_offset,
                                       size_t pipe_size)
{
    if (pipe_size == 0U || record_length < pipe_offset ||
        record_length > remaining_length)
        return 0;

    return pipe_count <= (record_length - pipe_offset) / pipe_size;
}

#endif /* U2EC_SOCKET_IO_POLICY_H */
