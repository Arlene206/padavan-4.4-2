#ifndef PROCPS_PIDLIST_POLICY_H
#define PROCPS_PIDLIST_POLICY_H

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <sys/types.h>

typedef void *(*procps_pidlist_realloc_fn)(void *items, size_t bytes);

/*
 * Match xrealloc_vector's four-entry growth scheme without losing the old
 * allocation on failure. The caller keeps its original pointer until the
 * returned pointer is known to be valid.
 */
static inline void *
procps_pidlist_vector_grow_with(void *items, size_t index,
                                size_t item_size, size_t chunk_size,
                                procps_pidlist_realloc_fn realloc_fn)
{
	const size_t max_size = (size_t)-1;
	size_t new_count;
	int saved_errno;
	void *grown;

	if (item_size == 0 || chunk_size == 0 || realloc_fn == NULL) {
		errno = EINVAL;
		return NULL;
	}
	if (index % chunk_size != 0) {
		if (!items)
			errno = EINVAL;
		return items;
	}
	if (chunk_size >= max_size ||
	    index > max_size - chunk_size - 1) {
		errno = EOVERFLOW;
		return NULL;
	}
	new_count = index + chunk_size + 1;
	if (new_count > max_size / item_size) {
		errno = EOVERFLOW;
		return NULL;
	}

	saved_errno = errno;
	errno = 0;
	grown = realloc_fn(items, new_count * item_size);
	if (!grown) {
		if (errno == 0)
			errno = ENOMEM;
		return NULL;
	}
	errno = saved_errno;
	memset((char *)grown + index * item_size, 0,
	       (chunk_size + 1) * item_size);
	return grown;
}

enum procps_pid_generation_decision {
	PROCPS_PID_GENERATION_ERROR = -1,
	PROCPS_PID_GENERATION_SKIP = 0,
	PROCPS_PID_GENERATION_SIGNAL = 1
};

static inline enum procps_pid_generation_decision
procps_pid_generation_decide(int status, int error)
{
	if (status > 0) {
		errno = 0;
		return PROCPS_PID_GENERATION_SIGNAL;
	}
	if (status == 0 ||
	    (status == -1 &&
	     (error == EAGAIN || error == ENOENT || error == ESRCH))) {
		errno = 0;
		return PROCPS_PID_GENERATION_SKIP;
	}
	errno = error ? error : EIO;
	return PROCPS_PID_GENERATION_ERROR;
}

/* A clean empty /proc scan cannot prove absence without an external task. */
static inline int
procps_killall_inventory_is_complete(int scan_error, int non_init_pid_seen,
				     int matched_self)
{
	if (scan_error != 0) {
		errno = scan_error;
		return 0;
	}
	if (!non_init_pid_seen && !matched_self) {
		errno = EIO;
		return 0;
	}
	errno = 0;
	return 1;
}

/* Preserve killall's self-match success when external candidates race away. */
static inline int
procps_killall_name_result(int signaled, int errors, int matched_self)
{
	if (errors > 0)
		return errors;
	return (signaled || matched_self) ? 0 : 1;
}


/* Require an observed non-init PID before an empty match set means ABSENT. */
/* PID 1 and the scanner itself do not prove that other tasks are visible. */
static inline int
procps_pidlist_inventory_counts_pid(pid_t candidate_pid, pid_t current_pid)
{
	return candidate_pid > 1 && candidate_pid != current_pid;
}

static inline int
procps_pidlist_inventory_is_complete(int scan_error, int non_init_pid_seen)
{
	return scan_error == 0 && non_init_pid_seen != 0;
}

enum procps_pidlist_result {
	PROCPS_PIDLIST_SCAN_ERROR = -1,
	PROCPS_PIDLIST_EMPTY = 0,
	PROCPS_PIDLIST_FOUND = 1
};

/* A NULL list means the procfs scan was incomplete, not that no process matched. */
static inline enum procps_pidlist_result
procps_pidlist_result(const pid_t *pid_list)
{
	if (!pid_list)
		return PROCPS_PIDLIST_SCAN_ERROR;
	return pid_list[0] == 0 ? PROCPS_PIDLIST_EMPTY : PROCPS_PIDLIST_FOUND;
}

#endif /* PROCPS_PIDLIST_POLICY_H */
