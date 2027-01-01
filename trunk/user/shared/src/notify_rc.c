/*
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 */
#include <stdio.h>
#include <errno.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
#include "notify_rc.h"
#include "rc_notify_queue.h"

#ifndef RC_NOTIFY_SLEEP
#define RC_NOTIFY_SLEEP sleep
#endif
#define RC_NOTIFY_SLEEP_MAX_EINTR_RETRIES 8U

#ifndef RC_NOTIFY_OWNER
#define RC_NOTIFY_OWNER ((uid_t)0)
#endif


static int
notify_rc_sleep_retry(unsigned int seconds)
{
	unsigned int remaining = seconds;
	unsigned int retries = 0;

	while (remaining > 0) {
		remaining = RC_NOTIFY_SLEEP(remaining);
		if (remaining == 0)
			return 0;
		if (retries >= RC_NOTIFY_SLEEP_MAX_EINTR_RETRIES) {
			errno = EINTR;
			return -1;
		}
		++retries;
	}
	return 0;
}

static int
notify_rc_internal(const char *event_name, int wait_sec)
{
	int notify_dir_fd = -1;
	int incomplete_dir_fd = -1;
	int queue_lock_fd = -1;
	int incomplete_created = 0;
	int ret, i, saved_errno;
	int marker_error, marker_status, marker_unsafe;
	uid_t owner = RC_NOTIFY_OWNER;

	if (!rc_notify_event_name_is_safe(event_name)) {
		fprintf(stderr, "notify_rc: invalid event name\n");
		errno = EINVAL;
		return -1;
	}
	notify_dir_fd = rc_notify_queue_open_dir(DIR_RC_NOTIFY, owner);
	if (notify_dir_fd < 0)
		goto fail;
	incomplete_dir_fd = rc_notify_queue_open_dir(DIR_RC_INCOMPLETE, owner);
	if (incomplete_dir_fd < 0)
		goto fail;
	queue_lock_fd = rc_notify_queue_lock_acquire(incomplete_dir_fd, owner);
	if (queue_lock_fd < 0)
		goto fail;
	ret = rc_notify_queue_touch_at(incomplete_dir_fd, event_name, owner);
	if (ret < 0)
		goto fail;
	incomplete_created = (ret == 1);
	if (rc_notify_queue_touch_at(notify_dir_fd, event_name, owner) < 0)
		goto fail;

	if (rc_notify_queue_lock_release(queue_lock_fd) != 0)
		fprintf(stderr, "notify_rc: queue commit lock release failed (errno=%d)\n", errno);
	close(queue_lock_fd);
	queue_lock_fd = -1;
	close(notify_dir_fd);
	notify_dir_fd = -1;
	if (kill(1, SIGUSR1) != 0)
		fprintf(stderr, "notify_rc: failed to signal init (errno=%d)\n", errno);

	if (wait_sec > 0) {
		for (i = 0; i < wait_sec; ++i) {
			marker_status = rc_notify_queue_marker_is_safe_at_ex(
				incomplete_dir_fd, event_name, owner, &marker_unsafe);
			if (marker_status != 0) {
				marker_error = errno > 0 ? errno : EIO;
				if (marker_error == ENOENT || marker_unsafe)
					break;
				fprintf(stderr,
					"notify_rc: cannot inspect completion marker (errno=%d)\n",
					marker_error);
			}
			if (notify_rc_sleep_retry(1) != 0) {
				fprintf(stderr,
					"notify_rc: wait interrupted repeatedly (errno=%d)\n",
					errno);
				break;
			}
		}
	}
	close(incomplete_dir_fd);
	return 0;

fail:
	saved_errno = errno ? errno : EIO;
	if (incomplete_created && incomplete_dir_fd >= 0 &&
	    rc_notify_queue_unlinkat_retry(incomplete_dir_fd, event_name, 0) != 0 &&
	    errno != ENOENT)
		fprintf(stderr,
			"notify_rc: incomplete marker rollback failed (errno=%d)\n",
			errno);
	if (queue_lock_fd >= 0) {
		(void)rc_notify_queue_lock_release(queue_lock_fd);
		close(queue_lock_fd);
	}
	if (notify_dir_fd >= 0)
		close(notify_dir_fd);
	if (incomplete_dir_fd >= 0)
		close(incomplete_dir_fd);
	errno = saved_errno;
	fprintf(stderr, "notify_rc: refused unsafe notification queue operation (errno=%d)\n",
		 saved_errno);
	errno = saved_errno;
	return -1;
}

int notify_rc_status(const char *event_name)
{
	/* The event is accepted once both secure queue markers exist. A failed
	 * wakeup is logged above but does not invalidate an already queued event. */
	return notify_rc_internal(event_name, 0);
}

void notify_rc(const char *event_name)
{
	(void)notify_rc_internal(event_name, 0);
}

void notify_rc_and_wait(const char *event_name, int wait_sec)
{
	(void)notify_rc_internal(event_name, wait_sec);
}
