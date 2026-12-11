#define _GNU_SOURCE
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

static unsigned int injected_open_eintr;
static unsigned int injected_openat_eintr;
static int injected_openat_error;
static unsigned int injected_fstat_eintr;
static unsigned int injected_fchmod_eintr;
static unsigned int injected_unlinkat_eintr;
static unsigned int injected_flock_eintr;
static unsigned int injected_flock_calls;
static unsigned int injected_open_calls;
static unsigned int injected_openat_calls;
static unsigned int injected_fstat_calls;
static unsigned int injected_fchmod_calls;
static unsigned int injected_unlinkat_calls;
static int injected_fchmod_error;

static int injected_queue_open(const char *path, int flags);
static int injected_queue_openat(int dir_fd, const char *name,
				 int flags, mode_t mode);
static int injected_queue_fstat(int fd, struct stat *st);
static int injected_queue_fchmod(int fd, mode_t mode);
static int injected_queue_unlinkat(int dir_fd, const char *name, int flags);
static int injected_queue_flock(int fd, int operation);

#define RC_NOTIFY_QUEUE_OPEN injected_queue_open
#define RC_NOTIFY_QUEUE_OPENAT injected_queue_openat
#define RC_NOTIFY_QUEUE_FSTAT injected_queue_fstat
#define RC_NOTIFY_QUEUE_FCHMOD injected_queue_fchmod
#define RC_NOTIFY_QUEUE_UNLINKAT injected_queue_unlinkat
#define RC_NOTIFY_QUEUE_FLOCK injected_queue_flock
#include "rc_notify_queue.h"
#undef RC_NOTIFY_QUEUE_OPEN
#undef RC_NOTIFY_QUEUE_OPENAT
#undef RC_NOTIFY_QUEUE_FSTAT
#undef RC_NOTIFY_QUEUE_FCHMOD
#undef RC_NOTIFY_QUEUE_UNLINKAT
#undef RC_NOTIFY_QUEUE_FLOCK

static void
reset_injected_queue_io(void)
{
	injected_open_eintr = 0;
	injected_openat_eintr = 0;
	injected_openat_error = 0;
	injected_fstat_eintr = 0;
	injected_fchmod_eintr = 0;
	injected_unlinkat_eintr = 0;
	injected_flock_eintr = 0;
	injected_flock_calls = 0;
	injected_open_calls = 0;
	injected_openat_calls = 0;
	injected_fstat_calls = 0;
	injected_fchmod_calls = 0;
	injected_unlinkat_calls = 0;
	injected_fchmod_error = 0;
}

static int
injected_queue_open(const char *path, int flags)
{
	++injected_open_calls;
	assert((flags & O_CLOEXEC) != 0);
	if (injected_open_eintr > 0) {
		--injected_open_eintr;
		errno = EINTR;
		return -1;
	}
	return open(path, flags);
}

static int
injected_queue_openat(int dir_fd, const char *name, int flags, mode_t mode)
{
	++injected_openat_calls;
	assert((flags & O_CLOEXEC) != 0);
	if (injected_openat_eintr > 0) {
		--injected_openat_eintr;
		errno = EINTR;
		return -1;
	}
	if (injected_openat_error != 0) {
		int saved_errno = injected_openat_error;
		injected_openat_error = 0;
		errno = saved_errno;
		return -1;
	}
	return openat(dir_fd, name, flags, mode);
}

static int
injected_queue_fstat(int fd, struct stat *st)
{
	++injected_fstat_calls;
	if (injected_fstat_eintr > 0) {
		--injected_fstat_eintr;
		errno = EINTR;
		return -1;
	}
	return fstat(fd, st);
}

static int
injected_queue_fchmod(int fd, mode_t mode)
{
	++injected_fchmod_calls;
	if (injected_fchmod_eintr > 0) {
		--injected_fchmod_eintr;
		errno = EINTR;
		return -1;
	}
	if (injected_fchmod_error != 0) {
		int saved_errno = injected_fchmod_error;
		injected_fchmod_error = 0;
		errno = saved_errno;
		return -1;
	}
	return fchmod(fd, mode);
}

static int
injected_queue_unlinkat(int dir_fd, const char *name, int flags)
{
	++injected_unlinkat_calls;
	if (injected_unlinkat_eintr > 0) {
		--injected_unlinkat_eintr;
		errno = EINTR;
		return -1;
	}
	return unlinkat(dir_fd, name, flags);
}

static int
injected_queue_flock(int fd, int operation)
{
	++injected_flock_calls;
	if (injected_flock_eintr > 0) {
		--injected_flock_eintr;
		errno = EINTR;
		return -1;
	}
	return flock(fd, operation);
}

static void
write_text(const char *path, const char *value)
{
	FILE *fp = fopen(path, "w");
	assert(fp != NULL);
	assert(fputs(value, fp) >= 0);
	assert(fclose(fp) == 0);
}

static void
check_text(const char *path, const char *expected)
{
	char buf[64];
	FILE *fp = fopen(path, "r");
	assert(fp != NULL);
	assert(fgets(buf, sizeof(buf), fp) != NULL);
	assert(fclose(fp) == 0);
	assert(strcmp(buf, expected) == 0);
}

static void
test_serialized_queue_lock(int dir_fd, const char *queue, uid_t owner)
{
	char lock_path[1024];
	char alternate_path[1024];
	struct stat st;
	int lock_fd;
	int second_fd;
	int length;

	assert(!rc_notify_event_name_is_safe(RC_NOTIFY_QUEUE_LOCK_NAME));
	length = snprintf(lock_path, sizeof(lock_path), "%s/%s",
			  queue, RC_NOTIFY_QUEUE_LOCK_NAME);
	assert(length > 0 && length < (int)sizeof(lock_path));
	length = snprintf(alternate_path, sizeof(alternate_path), "%s/lock-link",
			  queue);
	assert(length > 0 && length < (int)sizeof(alternate_path));

	reset_injected_queue_io();
	injected_flock_eintr = 2;
	lock_fd = rc_notify_queue_lock_acquire(dir_fd, owner);
	assert(lock_fd >= 0);
	assert(injected_flock_calls == 3);
	assert(fstat(lock_fd, &st) == 0);
	assert(S_ISREG(st.st_mode) && st.st_uid == owner);
	assert(st.st_nlink == 1 && (st.st_mode & 0777) == 0600);

	/* A distinct open file description cannot enter while the lock is held. */
	second_fd = openat(dir_fd, RC_NOTIFY_QUEUE_LOCK_NAME, O_RDWR | O_CLOEXEC);
	assert(second_fd >= 0);
	errno = 0;
	assert(flock(second_fd, LOCK_EX | LOCK_NB) < 0);
	assert(errno == EWOULDBLOCK || errno == EAGAIN);
	assert(rc_notify_queue_lock_release(lock_fd) == 0);
	assert(flock(second_fd, LOCK_EX | LOCK_NB) == 0);
	assert(flock(second_fd, LOCK_UN) == 0);
	assert(close(second_fd) == 0);
	assert(close(lock_fd) == 0);

	reset_injected_queue_io();
	lock_fd = rc_notify_queue_lock_acquire(dir_fd, owner);
	assert(lock_fd >= 0 && injected_flock_calls == 1);
	assert(rc_notify_queue_lock_release(lock_fd) == 0);
	assert(close(lock_fd) == 0);

	reset_injected_queue_io();
	injected_flock_eintr = RC_NOTIFY_QUEUE_MAX_EINTR_RETRIES + 1;
	errno = 0;
	lock_fd = rc_notify_queue_lock_acquire(dir_fd, owner);
	assert(lock_fd < 0 && errno == EINTR);
	assert(injected_flock_calls == RC_NOTIFY_QUEUE_MAX_EINTR_RETRIES + 1);

	reset_injected_queue_io();
	lock_fd = rc_notify_queue_lock_acquire(dir_fd, owner);
	assert(lock_fd >= 0);
	assert(rc_notify_queue_lock_release(lock_fd) == 0);
	assert(close(lock_fd) == 0);

	assert(unlink(lock_path) == 0);
	assert(symlink(alternate_path, lock_path) == 0);
	errno = 0;
	assert(rc_notify_queue_lock_acquire(dir_fd, owner) < 0);
	assert(errno == ELOOP);
	assert(unlink(lock_path) == 0);

	write_text(lock_path, "hard-linked lock\n");
	assert(chmod(lock_path, 0600) == 0);
	assert(link(lock_path, alternate_path) == 0);
	errno = 0;
	assert(rc_notify_queue_lock_acquire(dir_fd, owner) < 0);
	assert(errno == EPERM);
	assert(unlink(alternate_path) == 0);
	assert(unlink(lock_path) == 0);
}

static void
test_serialized_dequeue_preserves_concurrent_enqueue(int queue_fd,
						     int incomplete_fd,
						     uid_t owner)
{
	static const char event_name[] = "restart_dequeue_race";
	int consumer_lock_fd, ready_pipe[2], producer_lock_fd;
	pid_t producer;
	char ready;
	int child_status;

	/* Establish the event that PID 1 is about to consume. */
	assert(rc_notify_queue_touch_at(incomplete_fd, event_name, owner) == 1);
	assert(rc_notify_queue_touch_at(queue_fd, event_name, owner) == 1);
	consumer_lock_fd = rc_notify_queue_lock_acquire(incomplete_fd, owner);
	assert(consumer_lock_fd >= 0);
	assert(rc_notify_queue_marker_is_safe_at(queue_fd, event_name, owner) == 0);

	assert(pipe(ready_pipe) == 0);
	producer = fork();
	assert(producer >= 0);
	if (producer == 0) {
		close(ready_pipe[0]);
		/* Do not inherit the consumer's lock descriptor into the producer. */
		close(consumer_lock_fd);
		ready = 'Q';
		if (write(ready_pipe[1], &ready, 1) != 1)
			_exit(20);

		/*
		 * The consumer holds the queue lock across marker validation and
		 * unlink. This enqueue must therefore wait until the old marker has
		 * been consumed, then publish a fresh marker for the new request.
		 */
		producer_lock_fd = rc_notify_queue_lock_acquire(incomplete_fd, owner);
		if (producer_lock_fd < 0)
			_exit(21);
		if (rc_notify_queue_touch_at(incomplete_fd, event_name, owner) < 0)
			_exit(22);
		if (rc_notify_queue_touch_at(queue_fd, event_name, owner) < 0)
			_exit(23);
		if (rc_notify_queue_lock_release(producer_lock_fd) != 0)
			_exit(24);
		if (close(producer_lock_fd) != 0)
			_exit(25);
		_exit(0);
	}

	close(ready_pipe[1]);
	assert(read(ready_pipe[0], &ready, 1) == 1 && ready == 'Q');

	/* Dequeue under the same lock used by producers. */
	assert(rc_notify_queue_unlinkat_retry(queue_fd, event_name, 0) == 0);
	assert(rc_notify_queue_lock_release(consumer_lock_fd) == 0);
	assert(close(consumer_lock_fd) == 0);

	assert(waitpid(producer, &child_status, 0) == producer);
	assert(WIFEXITED(child_status) && WEXITSTATUS(child_status) == 0);
	assert(rc_notify_queue_marker_is_safe_at(queue_fd, event_name, owner) == 0);
	assert(rc_notify_queue_marker_is_safe_at(incomplete_fd, event_name, owner) == 0);

	assert(rc_notify_queue_unlinkat_retry(queue_fd, event_name, 0) == 0);
	assert(rc_notify_queue_unlinkat_retry(incomplete_fd, event_name, 0) == 0);
	assert(close(ready_pipe[0]) == 0);
}

static void
test_bounded_eintr_syscalls(int dir_fd, const char *queue, uid_t owner)
{
	char marker[1024];
	struct stat st;
	int retry_fd;
	int marker_unsafe;
	int ret;
	int length;

	/* Directory open and fstat tolerate a short signal-interruption burst. */
	reset_injected_queue_io();
	injected_open_eintr = 2;
	injected_fstat_eintr = 2;
	retry_fd = rc_notify_queue_open_dir(queue, owner);
	assert(retry_fd >= 0);
	assert(injected_open_calls == 3);
	assert(injected_fstat_calls == 3);
	assert(close(retry_fd) == 0);

	/* openat, fchmod and fstat each retry independently, then publish safely. */
	reset_injected_queue_io();
	injected_openat_eintr = 3;
	injected_fchmod_eintr = 2;
	injected_fstat_eintr = 1;
	ret = rc_notify_queue_touch_at(dir_fd, "retry_marker", owner);
	assert(ret == 1);
	assert(injected_openat_calls == 4);
	assert(injected_fchmod_calls == 3);
	assert(injected_fstat_calls == 2);
	assert(rc_notify_queue_marker_is_safe_at(dir_fd, "retry_marker", owner) == 0);
	length = snprintf(marker, sizeof(marker), "%s/%s", queue, "retry_marker");
	assert(length > 0 && length < (int)sizeof(marker));

	/*
	 * A transient marker-probe failure must not turn an existing marker into
	 * a known-unsafe entry or authorize its deletion.
	 */
	reset_injected_queue_io();
	injected_fstat_eintr = RC_NOTIFY_QUEUE_MAX_EINTR_RETRIES + 1;
	errno = 0;
	marker_unsafe = 1;
	assert(rc_notify_queue_marker_is_safe_at_ex(
		dir_fd, "retry_marker", owner, &marker_unsafe) < 0);
	assert(errno == EINTR);
	assert(marker_unsafe == 0);
	assert(injected_fstat_calls == RC_NOTIFY_QUEUE_MAX_EINTR_RETRIES + 1);
	length = snprintf(marker, sizeof(marker), "%s/%s", queue, "retry_marker");
	assert(length > 0 && length < (int)sizeof(marker));
	assert(lstat(marker, &st) == 0 && S_ISREG(st.st_mode));

	/* EPERM from openat is an access failure, not proof of an unsafe leaf. */
	reset_injected_queue_io();
	injected_openat_error = EPERM;
	marker_unsafe = 1;
	errno = 0;
	assert(rc_notify_queue_marker_is_safe_at_ex(
		dir_fd, "retry_marker", owner, &marker_unsafe) < 0);
	assert(errno == EPERM);
	assert(marker_unsafe == 0);
	reset_injected_queue_io();
	assert(rc_notify_queue_marker_is_safe_at_ex(
		dir_fd, "retry_marker", owner, &marker_unsafe) == 0);
	assert(unlink(marker) == 0);

	/* A permanently interrupted openat is bounded and fails with EINTR. */
	reset_injected_queue_io();
	injected_openat_eintr = RC_NOTIFY_QUEUE_MAX_EINTR_RETRIES + 1;
	errno = 0;
	ret = rc_notify_queue_touch_at(dir_fd, "openat_retry_exhausted", owner);
	assert(ret < 0 && errno == EINTR);
	assert(injected_openat_calls == RC_NOTIFY_QUEUE_MAX_EINTR_RETRIES + 1);

	/* The directory open retry budget is also bounded. */
	reset_injected_queue_io();
	injected_open_eintr = RC_NOTIFY_QUEUE_MAX_EINTR_RETRIES + 1;
	errno = 0;
	retry_fd = rc_notify_queue_open_dir(queue, owner);
	assert(retry_fd < 0 && errno == EINTR);
	assert(injected_open_calls == RC_NOTIFY_QUEUE_MAX_EINTR_RETRIES + 1);
	assert(injected_fstat_calls == 0);

	/* Cleanup retries EINTR without overwriting the primary fchmod failure. */
	reset_injected_queue_io();
	injected_fchmod_error = EPERM;
	injected_unlinkat_eintr = 2;
	errno = 0;
	ret = rc_notify_queue_touch_at(dir_fd, "unlink_retry", owner);
	assert(ret < 0 && errno == EPERM);
	assert(injected_fchmod_calls == 1);
	assert(injected_unlinkat_calls == 3);
	length = snprintf(marker, sizeof(marker), "%s/%s", queue, "unlink_retry");
	assert(length > 0 && length < (int)sizeof(marker));
	errno = 0;
	assert(lstat(marker, &st) < 0 && errno == ENOENT);
}

int
main(void)
{
	char root[] = "/tmp/rc-notify-test.XXXXXX";
	char queue[512], incomplete[512], unsafe[512], victim[512], hardlink[512], linkdir[512];
	char marker[1024], long_name[130];
	struct stat st;
	uid_t owner = geteuid();
	int dir_fd, bad_fd, marker_unsafe, ret;

	assert(rc_notify_event_name_is_safe("restart_firewall"));
	assert(rc_notify_event_name_is_safe("restart.reboot-1"));
	assert(!rc_notify_event_name_is_safe(NULL));
	assert(!rc_notify_event_name_is_safe(""));
	assert(!rc_notify_event_name_is_safe("."));
	assert(!rc_notify_event_name_is_safe(".."));
	assert(!rc_notify_event_name_is_safe("../victim"));
	assert(!rc_notify_event_name_is_safe("restart/reboot"));
	assert(!rc_notify_event_name_is_safe("restart\nreboot"));
	memset(long_name, 'x', sizeof(long_name) - 1);
	long_name[sizeof(long_name) - 1] = '\0';
	assert(!rc_notify_event_name_is_safe(long_name));

	assert(mkdtemp(root) != NULL);
	snprintf(queue, sizeof(queue), "%s/queue", root);
	snprintf(incomplete, sizeof(incomplete), "%s/incomplete", root);
	snprintf(unsafe, sizeof(unsafe), "%s/unsafe", root);
	snprintf(victim, sizeof(victim), "%s/victim", root);
	snprintf(hardlink, sizeof(hardlink), "%s/hardlink", root);
	snprintf(linkdir, sizeof(linkdir), "%s/linkdir", root);
	assert(mkdir(queue, 0700) == 0);
	assert(chmod(queue, 0700) == 0);
	assert(mkdir(incomplete, 0700) == 0);
	assert(chmod(incomplete, 0700) == 0);
	dir_fd = rc_notify_queue_open_dir(queue, owner);
	assert(dir_fd >= 0);
	{
		int incomplete_fd = rc_notify_queue_open_dir(incomplete, owner);
		assert(incomplete_fd >= 0);
		test_serialized_queue_lock(incomplete_fd, incomplete, owner);
		test_serialized_dequeue_preserves_concurrent_enqueue(dir_fd, incomplete_fd, owner);
		assert(unlinkat(incomplete_fd, RC_NOTIFY_QUEUE_LOCK_NAME, 0) == 0);
		assert(close(incomplete_fd) == 0);
	}
	test_serialized_queue_lock(dir_fd, queue, owner);
	test_bounded_eintr_syscalls(dir_fd, queue, owner);

	ret = rc_notify_queue_touch_at(dir_fd, "restart_firewall", owner);
	assert(ret == 1);
	assert(rc_notify_queue_touch_at(dir_fd, "restart_firewall", owner) == 0);
	assert(rc_notify_queue_marker_is_safe_at(dir_fd, "restart_firewall", owner) == 0);
	snprintf(marker, sizeof(marker), "%s/restart_firewall", queue);
	assert(lstat(marker, &st) == 0 && S_ISREG(st.st_mode));
	assert(st.st_uid == owner && st.st_nlink == 1);
	assert((st.st_mode & 0777) == 0600);
	assert(unlink(marker) == 0);

	write_text(victim, "do-not-truncate\n");
	assert(symlink(victim, marker) == 0);
	marker_unsafe = 0;
	assert(rc_notify_queue_marker_is_safe_at_ex(
		dir_fd, "restart_firewall", owner, &marker_unsafe) < 0);
	assert(errno == ELOOP && marker_unsafe == 1);
	assert(rc_notify_queue_touch_at(dir_fd, "restart_firewall", owner) < 0);
	check_text(victim, "do-not-truncate\n");
	assert(unlink(marker) == 0);

	write_text(marker, "wrong-mode\n");
	assert(chmod(marker, 0644) == 0);
	marker_unsafe = 0;
	assert(rc_notify_queue_marker_is_safe_at_ex(
		dir_fd, "restart_firewall", owner, &marker_unsafe) < 0);
	assert(errno == EPERM && marker_unsafe == 1);
	assert(rc_notify_queue_touch_at(dir_fd, "restart_firewall", owner) < 0);
	assert(unlink(marker) == 0);

	write_text(marker, "hard-linked\n");
	assert(link(marker, hardlink) == 0);
	assert(rc_notify_queue_touch_at(dir_fd, "restart_firewall", owner) < 0);
	assert(unlink(hardlink) == 0);
	assert(unlink(marker) == 0);

	assert(mkfifo(marker, 0600) == 0);
	assert(rc_notify_queue_touch_at(dir_fd, "restart_firewall", owner) < 0);
	assert(unlink(marker) == 0);

	assert(mkdir(linkdir, 0700) == 0);
	assert(symlink(linkdir, unsafe) == 0);
	assert(rc_notify_queue_open_dir(unsafe, owner) < 0);
	assert(unlink(unsafe) == 0);

	assert(mkdir(unsafe, 0777) == 0);
	assert(chmod(unsafe, 0777) == 0);
	bad_fd = rc_notify_queue_open_dir(unsafe, owner);
	assert(bad_fd < 0);
	assert(rmdir(unsafe) == 0);

	assert(close(dir_fd) == 0);
	assert(rmdir(incomplete) == 0);
	assert(rmdir(queue) == 0);
	assert(unlink(victim) == 0);
	assert(rmdir(linkdir) == 0);
	assert(rmdir(root) == 0);
	puts("RC notification queue policy: PASS");
	return 0;
}
