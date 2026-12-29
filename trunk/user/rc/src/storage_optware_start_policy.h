#ifndef PADAVAN_STORAGE_OPTWARE_START_POLICY_H
#define PADAVAN_STORAGE_OPTWARE_START_POLICY_H

#include <errno.h>
#include <fcntl.h>

/*
 * Linux releases a descriptor even when close(2) reports EINTR. Invalidate
 * the caller's ownership before the one close attempt: retrying can close an
 * unrelated descriptor that reused the same number.
 */
typedef int (*storage_optware_close_fd_fn)(int fd, void *context);

static inline int
storage_optware_close_fd_once(int *owned_fd,
			      storage_optware_close_fd_fn close_fn,
			      void *context)
{
	int fd;

	if (!owned_fd || !close_fn)
		return EINVAL;
	fd = *owned_fd;
	if (fd < 0)
		return 0;

	*owned_fd = -1;
	errno = 0;
	if (close_fn(fd, context) == 0)
		return 0;
	return errno > 0 ? errno : EIO;
}

/*
 * PID 1 keeps the read end until the worker reports completion. Mark both
 * descriptors close-on-exec so subsequent daemon launches cannot leak the
 * result channel into unrelated long-lived processes.
 */
static inline int
storage_optware_configure_result_pipe(int read_fd, int write_fd)
{
	int flags;

	flags = fcntl(read_fd, F_GETFL, 0);
	if (flags < 0 || fcntl(read_fd, F_SETFL, flags | O_NONBLOCK) != 0)
		return -1;

	flags = fcntl(read_fd, F_GETFD);
	if (flags < 0 || fcntl(read_fd, F_SETFD, flags | FD_CLOEXEC) != 0)
		return -1;

	flags = fcntl(write_fd, F_GETFD);
	if (flags < 0 || fcntl(write_fd, F_SETFD, flags | FD_CLOEXEC) != 0)
		return -1;

	return 0;
}

/*
 * Keep the private Optware worker alive after publishing its result. Neither
 * endpoint may leak through the worker's system() shell/exec chain.
 */
static inline int
storage_optware_configure_control_pipe(int read_fd, int write_fd)
{
	int flags;

	flags = fcntl(read_fd, F_GETFD);
	if (flags < 0 || fcntl(read_fd, F_SETFD, flags | FD_CLOEXEC) != 0)
		return -1;

	flags = fcntl(write_fd, F_GETFD);
	if (flags < 0 || fcntl(write_fd, F_SETFD, flags | FD_CLOEXEC) != 0)
		return -1;

	return 0;
}

enum storage_optware_start_child_result {
	STORAGE_OPTWARE_START_CHILD_UNKNOWN = -2,
	STORAGE_OPTWARE_START_CHILD_FAILURE = -1,
	STORAGE_OPTWARE_START_CHILD_RUNNING = 0,
	STORAGE_OPTWARE_START_CHILD_SUCCESS = 1,
	STORAGE_OPTWARE_START_CHILD_NONE = 2
};

/* Decode the one-byte result channel used by the asynchronous Optware worker. */
static inline int
storage_optware_start_decode_result(int bytes_read, int child_status)
{
	if (bytes_read < 0)
		return STORAGE_OPTWARE_START_CHILD_UNKNOWN;
	if (bytes_read != 1)
		return STORAGE_OPTWARE_START_CHILD_FAILURE;

	return child_status == 0 ? STORAGE_OPTWARE_START_CHILD_SUCCESS :
		STORAGE_OPTWARE_START_CHILD_FAILURE;
}

/*
 * EAGAIN means the worker still owns the write end and has not published a
 * result yet. Other read errors leave completion unknown: callers retain the
 * result channel and retry it rather than launching a replacement worker.
 */
static inline int
storage_optware_start_read_error_result(int read_errno)
{
	if (read_errno == EAGAIN || read_errno == EWOULDBLOCK)
		return STORAGE_OPTWARE_START_CHILD_RUNNING;
	return STORAGE_OPTWARE_START_CHILD_UNKNOWN;
}

/*
 * SIGALRM is shared by PID 1's deferred work. Scheduling a result poll may
 * move an existing deadline earlier, but must not postpone an earlier alarm.
 */
static inline unsigned int
storage_optware_preserve_earlier_alarm(unsigned int previous_remaining,
                                       unsigned int requested_delay)
{
	if (requested_delay == 0U)
		return 0U;
	if (previous_remaining > 0U && previous_remaining < requested_delay)
		return previous_remaining;
	return requested_delay;
}

/*
 * Negative MTD lookup results are errors, not evidence that Optware is absent.
 * Only valid system partitions below index 3 are an intentional no-Optware case.
 */
static inline int
storage_optware_mtd_start_status(int mtd_index, int lookup_errno,
				 int *start_allowed)
{
	if (!start_allowed)
		return EINVAL;
	*start_allowed = 0;
	if (mtd_index < 0)
		return lookup_errno > 0 ? lookup_errno : ENODEV;
	*start_allowed = mtd_index >= 3;
	return 0;
}

#define STORAGE_OPTWARE_RETRY_INITIAL_SECONDS 5U
#define STORAGE_OPTWARE_RETRY_MAX_SECONDS 300U

/* Double the retry interval up to five minutes; zero/invalid starts at 5s. */
static inline unsigned int
storage_optware_retry_next_delay(unsigned int current_delay)
{
	if (current_delay < STORAGE_OPTWARE_RETRY_INITIAL_SECONDS)
		return STORAGE_OPTWARE_RETRY_INITIAL_SECONDS;
	if (current_delay >= STORAGE_OPTWARE_RETRY_MAX_SECONDS / 2U)
		return STORAGE_OPTWARE_RETRY_MAX_SECONDS;
	return current_delay * 2U;
}

enum storage_optware_stop_presence {
	STORAGE_OPTWARE_STOP_UNKNOWN = -1,
	STORAGE_OPTWARE_STOP_ABSENT = 0,
	STORAGE_OPTWARE_STOP_RUNNING = 1
};

/*
 * A process-group probe establishes existence, not ownership. Only a
 * confirmed, still-waitable direct child pins this PGID to our worker.
 */
static inline int
storage_optware_group_signal_allowed(int worker_presence, int group_presence)
{
	return worker_presence == STORAGE_OPTWARE_STOP_RUNNING &&
		group_presence == STORAGE_OPTWARE_STOP_RUNNING;
}

static inline int
storage_optware_stop_policy_result(int worker_presence, int group_presence,
				   int operation_status)
{
	if (operation_status != 0)
		return operation_status;
	if (worker_presence != STORAGE_OPTWARE_STOP_ABSENT ||
	    group_presence != STORAGE_OPTWARE_STOP_ABSENT)
		return -1;
	return 0;
}

/* Convert the stop result into errno before a diagnostic can overwrite it. */
static inline int
storage_optware_stop_result_errno(int result)
{
	if (result > 0)
		return result;
	return result < 0 ? EIO : 0;
}

/* Map worker command construction failures to a stable errno contract. */
static inline int
storage_optware_start_command_errno(int command_len, int command_capacity,
					   int format_errno)
{
	if (command_capacity <= 0)
		return EINVAL;
	if (command_len < 0)
		return format_errno > 0 ? format_errno : EIO;
	if (command_len >= command_capacity)
		return E2BIG;
	return 0;
}

/*
 * A revoked Optware worker may resume only after its private process group
 * has been confirmed absent. Unknown/error stop results stay fail closed.
 */
static inline int
storage_optware_mtd_revoke_resume_allowed(int restart_pending, int stop_status)
{
	return restart_pending != 0 && stop_status == 0;
}

/*
 * MTD firewall revocation completes only after opt-revoke.sh succeeds and
 * PID 1 confirms that the private hook worker group is gone.
 */
static inline int
storage_optware_revoke_hooks_complete(int hook_result, int worker_stop_status)
{
	return hook_result == STORAGE_OPTWARE_START_CHILD_SUCCESS &&
		worker_stop_status == 0;
}

/*
 * UBI detach is complete only when the pre-state is known and the post-state
 * confirms that the RWFS UBI device is absent.
 */
static inline int
storage_optware_ubi_detach_complete(int before, int after)
{
	return (before == STORAGE_OPTWARE_STOP_ABSENT ||
		before == STORAGE_OPTWARE_STOP_RUNNING) &&
		after == STORAGE_OPTWARE_STOP_ABSENT;
}

/*
 * Keep a successful Optware child completion latched until its request
 * marker is confirmed clear. A failed acknowledgement must not cause the
 * next deferred retry to launch the same worker again in this boot.
 */
static inline int
storage_optware_ack_state(int marker_pending, int clear_status,
			 int *ack_pending)
{
	if (!ack_pending)
		return EINVAL;
	if (!marker_pending || clear_status == 0) {
		*ack_pending = 0;
		return 0;
	}
	*ack_pending = 1;
	return clear_status > 0 ? clear_status : EIO;
}

#endif /* PADAVAN_STORAGE_OPTWARE_START_POLICY_H */
