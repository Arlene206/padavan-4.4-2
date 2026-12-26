#ifndef BOOTCHARTD_START_POLICY_H
#define BOOTCHARTD_START_POLICY_H

#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>

/* EINTR must not bypass the logger child's signal-handler readiness barrier. */
static inline int
bootchartd_waitpid_should_retry(pid_t wait_result, int wait_error)
{
	return wait_result < 0 && wait_error == EINTR;
}

/* The logger deliberately stops itself only after installing its handlers. */
static inline int
bootchartd_logger_ready_result(pid_t wait_result, pid_t logger_pid,
                               int wait_status, int wait_error)
{
	if (logger_pid <= 0) {
		errno = EINVAL;
		return -1;
	}
	if (wait_result < 0) {
		errno = wait_error ? wait_error : EIO;
		return -1;
	}
	if (wait_result != logger_pid || !WIFSTOPPED(wait_status) ||
	    WSTOPSIG(wait_status) != SIGSTOP) {
		errno = EPROTO;
		return -1;
	}
	errno = 0;
	return 0;
}


/*
 * On early boot, /proc may not exist or may not be mounted yet. Treat the
 * expected missing-path cases as an empty sample, but report other failures.
 */
static inline int
bootchartd_proc_directory_open_result(int opened, int open_error)
{
	if (opened) {
		errno = 0;
		return 1;
	}
	if (open_error == ENOENT || open_error == ENOTDIR) {
		errno = open_error;
		return 0;
	}
	errno = open_error ? open_error : EIO;
	return -1;
}


/* The command logger must not close until waitpid confirms this child ended. */
static inline int
bootchartd_child_wait_result(pid_t wait_result, pid_t child_pid,
                             int wait_error)
{
	if (child_pid <= 0) {
		errno = EINVAL;
		return -1;
	}
	if (wait_result < 0) {
		errno = wait_error ? wait_error : EIO;
		return -1;
	}
	if (wait_result != child_pid) {
		errno = EPROTO;
		return -1;
	}
	errno = 0;
	return 0;
}


/* The logger must retain raw samples when tar fails or cannot be executed. */
static inline int
bootchartd_archive_status_ok(int command_status)
{
	return command_status == 0;
}

#endif /* BOOTCHARTD_START_POLICY_H */
