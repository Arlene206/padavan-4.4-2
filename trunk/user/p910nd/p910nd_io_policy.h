#ifndef P910ND_IO_POLICY_H
#define P910ND_IO_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <limits.h>
#include <time.h>
#include <sys/types.h>

/* The transfer counters are diagnostic but must not overflow signed int on
 * multi-gigabyte print jobs. Saturation keeps them monotonic even at the
 * unsigned long long limit. */
typedef unsigned long long p910nd_byte_count_t;

/*
 * EOF is complete only after queued output has drained. An output error is
 * the sole exception: the caller must discard pending bytes to unblock.
 */
static inline int
p910nd_buffer_finish_after_eof(int eof_read, size_t pending_bytes,
                               int output_error)
{
	return eof_read && (pending_bytes == 0 || output_error);
}

/* Stop polling a source after a hard stream error; EAGAIN is not an error. */
static inline int
p910nd_buffer_wants_read(int input_fd, int buffer_error, int eof_read,
                         size_t buffered_bytes, size_t capacity)
{
	return input_fd >= 0 && !buffer_error && !eof_read &&
	       buffered_bytes < capacity;
}


static inline p910nd_byte_count_t
p910nd_byte_count_add(p910nd_byte_count_t total, size_t amount)
{
	if (amount > ULLONG_MAX - total)
		return ULLONG_MAX;
	return total + (p910nd_byte_count_t)amount;
}


/* Cap consecutive signal interruptions; the caller decides whether to close. */
#define P910ND_IO_MAX_EINTR_RETRIES 8U

static inline int
p910nd_io_retry_on_eintr(int error_code, unsigned int *retry_count)
{
	if (!retry_count)
		return 0;
	if (error_code != EINTR) {
		*retry_count = 0;
		return 0;
	}
	if (*retry_count >= P910ND_IO_MAX_EINTR_RETRIES)
		return 0;
	(*retry_count)++;
	return 1;
}

static inline void
p910nd_io_retry_progress(unsigned int *retry_count)
{
	if (retry_count)
		*retry_count = 0;
}

/* Retry interrupted stream operations at most eight consecutive times. */
static inline ssize_t
p910nd_read_retry_eintr(int fd, void *buffer, size_t length,
                        ssize_t (*read_fn)(int, void *, size_t))
{
	unsigned int retry_count = 0;
	ssize_t result;

	for (;;) {
		result = read_fn(fd, buffer, length);
		if (result >= 0)
			return result;
		if (!p910nd_io_retry_on_eintr(errno, &retry_count))
			return result;
	}
}

static inline ssize_t
p910nd_write_retry_eintr(int fd, const void *buffer, size_t length,
                         ssize_t (*write_fn)(int, const void *, size_t))
{
	unsigned int retry_count = 0;
	ssize_t result;

	for (;;) {
		result = write_fn(fd, buffer, length);
		if (result >= 0)
			return result;
		if (!p910nd_io_retry_on_eintr(errno, &retry_count))
			return result;
	}
}

static inline int
p910nd_io_would_block(int error)
{
	return error == EAGAIN || error == EWOULDBLOCK;
}

/* The bidirectional printer read remains open on zero/EAGAIN; pace it. */
static inline int
p910nd_printer_read_needs_pacing(ssize_t result)
{
	return result >= 0;
}


/* A positive request followed by a zero-byte write cannot make progress. */
static inline int
p910nd_write_no_progress(ssize_t result, size_t requested)
{
	return requested > 0 && result == 0;
}

/* FD_SET is only defined for descriptor values in [0, FD_SETSIZE). */
static inline int
p910nd_fd_is_selectable(int fd, int fd_setsize)
{
	return fd >= 0 && fd_setsize > 0 && fd < fd_setsize;
}

/* Validate monotonic timestamps before comparing or advancing deadlines. */
static inline int
p910nd_timespec_is_valid(const struct timespec *value)
{
	return value != NULL && value->tv_sec >= 0 &&
	       value->tv_nsec >= 0 && value->tv_nsec < 1000000000L;
}

/* Return 1 when now has reached/passed deadline, 0 before it, -1 if invalid. */
static inline int
p910nd_timespec_deadline_reached(const struct timespec *now,
                                 const struct timespec *deadline)
{
	if (!p910nd_timespec_is_valid(now) ||
	    !p910nd_timespec_is_valid(deadline)) {
		errno = EINVAL;
		return -1;
	}

	return now->tv_sec > deadline->tv_sec ||
	       (now->tv_sec == deadline->tv_sec &&
	        now->tv_nsec >= deadline->tv_nsec);
}

/* Compare elapsed monotonic time at nanosecond precision. */
static inline int
p910nd_timespec_elapsed(const struct timespec *now,
                        const struct timespec *started,
                        unsigned long timeout_seconds)
{
	unsigned long elapsed_seconds;

	if (!p910nd_timespec_is_valid(now) ||
	    !p910nd_timespec_is_valid(started)) {
		errno = EINVAL;
		return -1;
	}
	if (now->tv_sec < started->tv_sec ||
	    (now->tv_sec == started->tv_sec &&
	     now->tv_nsec < started->tv_nsec))
		return 0;

	elapsed_seconds = (unsigned long)(now->tv_sec - started->tv_sec);
	if (elapsed_seconds > timeout_seconds)
		return 1;
	if (elapsed_seconds < timeout_seconds)
		return 0;
	return now->tv_nsec >= started->tv_nsec;
}

/* Add a relative millisecond duration, preserving subsecond carry. */
static inline int
p910nd_timespec_add_milliseconds(const struct timespec *started,
                                 unsigned long milliseconds,
                                 struct timespec *deadline)
{
	unsigned long seconds, remainder, max_seconds;
	long nanoseconds;

	if (!p910nd_timespec_is_valid(started) || !deadline) {
		errno = EINVAL;
		return -1;
	}

	seconds = milliseconds / 1000UL;
	remainder = milliseconds % 1000UL;
	nanoseconds = started->tv_nsec + (long)(remainder * 1000000UL);
	if (nanoseconds >= 1000000000L) {
		nanoseconds -= 1000000000L;
		seconds++;
	}

	max_seconds = (unsigned long)LONG_MAX;
	if (seconds > max_seconds ||
	    (unsigned long)started->tv_sec > max_seconds - seconds) {
		errno = EOVERFLOW;
		return -1;
	}

	deadline->tv_sec = started->tv_sec + (time_t)seconds;
	deadline->tv_nsec = nanoseconds;
	return 0;
}

#endif
