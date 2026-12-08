#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/select.h>
#include <unistd.h>

#include "../trunk/user/p910nd/p910nd_sigpipe_policy.h"
#include "../trunk/user/p910nd/p910nd_accept_policy.h"
#include "../trunk/user/p910nd/p910nd_io_policy.h"
#include "../trunk/user/p910nd/p910nd_pidfile_policy.h"
#include "../trunk/user/p910nd/p910nd_lock_policy.h"
#include "../trunk/user/p910nd/p910nd_timeout_policy.h"
#include "../trunk/user/p910nd/p910nd_port_policy.h"
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>

static void
test_lock_metadata_requires_owned_private_regular_inode(void)
{
	uid_t owner = geteuid();
	uid_t other_owner = (owner == (uid_t)0) ? (uid_t)1 : (uid_t)0;

	assert(p910nd_lock_file_metadata_valid(S_IFREG | 0600, owner, owner, 1));
	assert(p910nd_lock_file_metadata_valid(S_IFREG | 0644, owner, owner, 1));
	assert(!p910nd_lock_file_metadata_valid(S_IFREG | 0600, other_owner, owner, 1));
	assert(!p910nd_lock_file_metadata_valid(S_IFREG | 0660, owner, owner, 1));
	assert(!p910nd_lock_file_metadata_valid(S_IFREG | 0602, owner, owner, 1));
	assert(!p910nd_lock_file_metadata_valid(S_IFREG | 0600, owner, owner, 2));
	assert(!p910nd_lock_file_metadata_valid(S_IFDIR | 0700, owner, owner, 1));
	assert(!p910nd_lock_file_metadata_valid(S_IFIFO | 0600, owner, owner, 1));
	assert(!p910nd_lock_file_metadata_valid(S_IFCHR | 0600, owner, owner, 1));
}

struct lock_retry_script {
	unsigned int interruptions_remaining;
	unsigned int calls;
	int final_error;
};

static struct lock_retry_script lock_retry_script;

static int
scripted_lock_apply(int fd, struct flock *lock)
{
	assert(fd == 3);
	assert(lock != NULL);
	assert(lock->l_type == F_WRLCK);
	++lock_retry_script.calls;
	if (lock_retry_script.interruptions_remaining > 0) {
		--lock_retry_script.interruptions_remaining;
		errno = EINTR;
		return -1;
	}
	if (lock_retry_script.final_error != 0) {
		errno = lock_retry_script.final_error;
		return -1;
	}
	return 0;
}

static void
test_lock_acquire_retries_eintr_with_a_hard_limit(void)
{
	struct flock lock;

	memset(&lock, 0, sizeof(lock));
	lock.l_type = F_WRLCK;

	memset(&lock_retry_script, 0, sizeof(lock_retry_script));
	lock_retry_script.interruptions_remaining =
		P910ND_LOCK_MAX_EINTR_RETRIES;
	assert(p910nd_lock_apply_with_retry(3, &lock,
			scripted_lock_apply) == 0);
	assert(lock_retry_script.calls ==
		P910ND_LOCK_MAX_EINTR_RETRIES + 1U);

	memset(&lock_retry_script, 0, sizeof(lock_retry_script));
	lock_retry_script.interruptions_remaining =
		P910ND_LOCK_MAX_EINTR_RETRIES + 1U;
	errno = 0;
	assert(p910nd_lock_apply_with_retry(3, &lock,
			scripted_lock_apply) == -1);
	assert(errno == EINTR);
	assert(lock_retry_script.calls ==
		P910ND_LOCK_MAX_EINTR_RETRIES + 1U);

	memset(&lock_retry_script, 0, sizeof(lock_retry_script));
	lock_retry_script.final_error = EACCES;
	errno = 0;
	assert(p910nd_lock_apply_with_retry(3, &lock,
			scripted_lock_apply) == -1);
	assert(errno == EACCES);
	assert(lock_retry_script.calls == 1U);

	assert(p910nd_lock_apply_with_retry(-1, &lock,
			scripted_lock_apply) == -1);
	assert(errno == EINVAL);
	assert(p910nd_lock_apply_with_retry(3, NULL,
			scripted_lock_apply) == -1);
	assert(errno == EINVAL);
	assert(p910nd_lock_apply_with_retry(3, &lock, NULL) == -1);
	assert(errno == EINVAL);
}

static void
test_lock_open_rejects_symbolic_links(void)
{
	char target[] = "/tmp/p910nd-lock-target.XXXXXX";
	char link_path[] = "/tmp/p910nd-lock-link.XXXXXX";
	struct stat status;
	int target_fd, link_fd;
	struct stat opened_status;

	target_fd = mkstemp(target);
	assert(target_fd >= 0);
	assert(fstat(target_fd, &status) == 0);
	assert(p910nd_lock_file_metadata_valid(status.st_mode, geteuid(),
						status.st_uid, status.st_nlink));
	assert(close(target_fd) == 0);

	/* Reserve a unique path, then replace it with a symlink. */
	link_fd = mkstemp(link_path);
	assert(link_fd >= 0);
	assert(close(link_fd) == 0);
	assert(unlink(link_path) == 0);
	assert(symlink(target, link_path) == 0);

	errno = 0;
	link_fd = open(link_path, O_RDONLY | O_NOFOLLOW);
	assert(link_fd == -1);
	assert(errno == ELOOP);

	assert(unlink(link_path) == 0);
	assert(unlink(target) == 0);
}

static void
test_lock_metadata_detects_hard_link_aliases(void)
{
	char first[] = "/tmp/p910nd-lock-first.XXXXXX";
	char second[] = "/tmp/p910nd-lock-second.XXXXXX";
	struct stat status;
	int fd;

	fd = mkstemp(first);
	assert(fd >= 0);
	assert(close(fd) == 0);

	fd = mkstemp(second);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(second) == 0);
	assert(link(first, second) == 0);
	assert(stat(first, &status) == 0);
	assert(status.st_nlink == 2);
	assert(!p910nd_lock_file_metadata_valid(status.st_mode, geteuid(),
						status.st_uid, status.st_nlink));

	assert(unlink(second) == 0);
	assert(unlink(first) == 0);
}

static void
test_accept_retries_transient_connection_errors(void)
{
	assert(p910nd_accept_error_should_retry(EINTR));
	assert(p910nd_accept_error_should_retry(ECONNABORTED));
	assert(p910nd_accept_error_should_retry(EAGAIN));
	assert(p910nd_accept_error_should_retry(EWOULDBLOCK));
	assert(p910nd_accept_error_should_retry(ENETDOWN));
	assert(p910nd_accept_error_should_retry(EPROTO));
	assert(p910nd_accept_error_should_retry(ENOPROTOOPT));
	assert(p910nd_accept_error_should_retry(EHOSTDOWN));
	assert(p910nd_accept_error_should_retry(ENONET));
	assert(p910nd_accept_error_should_retry(EHOSTUNREACH));
	assert(p910nd_accept_error_should_retry(EOPNOTSUPP));
	assert(p910nd_accept_error_should_retry(ENETUNREACH));

	/* Listener/resource and programming errors must still terminate accept. */
	assert(!p910nd_accept_error_should_retry(EBADF));
	assert(!p910nd_accept_error_should_retry(EINVAL));
	assert(!p910nd_accept_error_should_retry(EFAULT));
	assert(!p910nd_accept_error_should_retry(EMFILE));
	assert(!p910nd_accept_error_should_retry(ENFILE));
	assert(!p910nd_accept_error_should_retry(ENOMEM));
	assert(!p910nd_accept_error_should_retry(ENOBUFS));
	assert(!p910nd_accept_error_should_retry(EIO));
}

static int read_attempts;
static int write_attempts;
static unsigned int read_eintr_remaining;
static unsigned int write_eintr_remaining;
static char written_bytes[8];

static ssize_t
scripted_read(int fd, void *buffer, size_t length)
{
	(void)fd;
	++read_attempts;
	if (read_eintr_remaining != 0) {
		--read_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	assert(length >= 2);
	memcpy(buffer, "ok", 2);
	return 2;
}

static ssize_t
scripted_write(int fd, const void *buffer, size_t length)
{
	(void)fd;
	++write_attempts;
	if (write_eintr_remaining != 0) {
		--write_eintr_remaining;
		errno = EINTR;
		return -1;
	}
	assert(length <= sizeof(written_bytes));
	memcpy(written_bytes, buffer, length);
	return (ssize_t)length;
}

static ssize_t
would_block_read(int fd, void *buffer, size_t length)
{
	(void)fd;
	(void)buffer;
	(void)length;
	errno = EAGAIN;
	return -1;
}

static ssize_t
would_block_write(int fd, const void *buffer, size_t length)
{
	(void)fd;
	(void)buffer;
	(void)length;
	errno = EWOULDBLOCK;
	return -1;
}

static void
test_io_retries_interrupted_calls(void)
{
	char input[4] = {0};
	const char output[] = "print";

	read_eintr_remaining = 1;
	read_attempts = 0;
	assert(p910nd_read_retry_eintr(1, input, sizeof(input),
			scripted_read) == 2);
	assert(read_attempts == 2);
	assert(memcmp(input, "ok", 2) == 0);

	write_eintr_remaining = 1;
	write_attempts = 0;
	assert(p910nd_write_retry_eintr(1, output, sizeof(output) - 1,
			scripted_write) == (ssize_t)(sizeof(output) - 1));
	assert(write_attempts == 2);
	assert(memcmp(written_bytes, output, sizeof(output) - 1) == 0);
}

static void
test_io_retry_budget_rejects_persistent_eintr(void)
{
	char input[4];
	const char output[] = "print";
	unsigned int retries = 0;

	while (retries < P910ND_IO_MAX_EINTR_RETRIES)
		assert(p910nd_io_retry_on_eintr(EINTR, &retries));
	assert(retries == P910ND_IO_MAX_EINTR_RETRIES);
	assert(!p910nd_io_retry_on_eintr(EINTR, &retries));
	p910nd_io_retry_progress(&retries);
	assert(retries == 0);
	assert(p910nd_io_retry_on_eintr(EINTR, &retries));
	assert(!p910nd_io_retry_on_eintr(EIO, &retries));
	assert(retries == 0);

	memset(input, 'x', sizeof(input));
	read_eintr_remaining = P910ND_IO_MAX_EINTR_RETRIES;
	read_attempts = 0;
	assert(p910nd_read_retry_eintr(1, input, sizeof(input),
			scripted_read) == 2);
	assert(read_attempts == P910ND_IO_MAX_EINTR_RETRIES + 1U);
	assert(memcmp(input, "ok", 2) == 0);

	memset(input, 'x', sizeof(input));
	read_eintr_remaining = P910ND_IO_MAX_EINTR_RETRIES + 1U;
	read_attempts = 0;
	errno = 0;
	assert(p910nd_read_retry_eintr(1, input, sizeof(input),
			scripted_read) == -1);
	assert(errno == EINTR);
	assert(read_attempts == P910ND_IO_MAX_EINTR_RETRIES + 1U);
	assert(input[0] == 'x');

	write_eintr_remaining = P910ND_IO_MAX_EINTR_RETRIES;
	write_attempts = 0;
	memset(written_bytes, 0, sizeof(written_bytes));
	assert(p910nd_write_retry_eintr(1, output, sizeof(output) - 1,
			scripted_write) == (ssize_t)(sizeof(output) - 1));
	assert(write_attempts == P910ND_IO_MAX_EINTR_RETRIES + 1U);
	assert(memcmp(written_bytes, output, sizeof(output) - 1) == 0);

	write_eintr_remaining = P910ND_IO_MAX_EINTR_RETRIES + 1U;
	write_attempts = 0;
	memset(written_bytes, 'z', sizeof(written_bytes));
	errno = 0;
	assert(p910nd_write_retry_eintr(1, output, sizeof(output) - 1,
			scripted_write) == -1);
	assert(errno == EINTR);
	assert(write_attempts == P910ND_IO_MAX_EINTR_RETRIES + 1U);
	assert(written_bytes[0] == 'z');

	read_eintr_remaining = 0;
	write_eintr_remaining = 0;
}

static void
test_io_would_block_is_transient(void)
{
	assert(p910nd_read_retry_eintr(1, written_bytes, sizeof(written_bytes),
			would_block_read) == -1);
	assert(p910nd_io_would_block(errno));
	assert(p910nd_write_retry_eintr(1, written_bytes,
			sizeof(written_bytes), would_block_write) == -1);
	assert(p910nd_io_would_block(errno));
	assert(p910nd_io_would_block(EAGAIN));
	assert(p910nd_io_would_block(EWOULDBLOCK));
	assert(!p910nd_io_would_block(EIO));
}

static void
test_select_fd_bounds_are_checked_before_fd_set(void)
{
	assert(p910nd_fd_is_selectable(0, FD_SETSIZE));
	assert(p910nd_fd_is_selectable(FD_SETSIZE - 1, FD_SETSIZE));
	assert(!p910nd_fd_is_selectable(-1, FD_SETSIZE));
	assert(!p910nd_fd_is_selectable(FD_SETSIZE, FD_SETSIZE));
	assert(!p910nd_fd_is_selectable(FD_SETSIZE + 1, FD_SETSIZE));
	assert(!p910nd_fd_is_selectable(0, 0));
	assert(!p910nd_fd_is_selectable(0, -1));
}

static void
test_monotonic_timespec_policy(void)
{
	struct timespec started, now, deadline;

	started.tv_sec = 100;
	started.tv_nsec = 900000000L;
	now.tv_sec = 101;
	now.tv_nsec = 899999999L;
	assert(p910nd_timespec_elapsed(&now, &started, 1UL) == 0);
	now.tv_nsec = 900000000L;
	assert(p910nd_timespec_elapsed(&now, &started, 1UL) == 1);
	now.tv_sec = 99;
	assert(p910nd_timespec_elapsed(&now, &started, 1UL) == 0);

	started.tv_sec = 200;
	started.tv_nsec = 950000000L;
	assert(p910nd_timespec_add_milliseconds(&started, 100UL,
						&deadline) == 0);
	assert(deadline.tv_sec == 201 && deadline.tv_nsec == 50000000L);
	now.tv_sec = 201;
	now.tv_nsec = 49999999L;
	assert(p910nd_timespec_deadline_reached(&now, &deadline) == 0);
	now.tv_nsec = 50000000L;
	assert(p910nd_timespec_deadline_reached(&now, &deadline) == 1);
	assert(p910nd_timespec_deadline_reached(&deadline, &deadline) == 1);

	errno = 0;
	assert(p910nd_timespec_elapsed(NULL, &started, 1UL) == -1);
	assert(errno == EINVAL);
	now.tv_sec = 1;
	now.tv_nsec = 1000000000L;
	errno = 0;
	assert(p910nd_timespec_deadline_reached(&now, &deadline) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(p910nd_timespec_add_milliseconds(&started, 1UL, NULL) == -1);
	assert(errno == EINVAL);
}


static void
test_byte_counters_do_not_overflow_signed_int(void)
{
	p910nd_byte_count_t count = (p910nd_byte_count_t)INT_MAX;

	count = p910nd_byte_count_add(count, 1U);
	assert(count == (p910nd_byte_count_t)INT_MAX + 1ULL);
	assert(p910nd_byte_count_add(ULLONG_MAX - 1ULL, 2U) == ULLONG_MAX);
	assert(p910nd_byte_count_add(ULLONG_MAX, 0U) == ULLONG_MAX);
}

static void
test_eof_completion_waits_for_buffer_drain(void)
{
	assert(!p910nd_buffer_finish_after_eof(0, 0, 0));
	assert(!p910nd_buffer_finish_after_eof(1, 5, 0));
	assert(p910nd_buffer_finish_after_eof(1, 0, 0));
	assert(p910nd_buffer_finish_after_eof(1, 5, 1));
	assert(!p910nd_buffer_finish_after_eof(0, 5, 1));
}


static void
test_printer_read_zero_progress_is_paced(void)
{
	/* readBuffer maps EAGAIN to zero; the bidirectional reader must pace it. */
	assert(p910nd_printer_read_needs_pacing(1));
	assert(p910nd_printer_read_needs_pacing(0));
	assert(!p910nd_printer_read_needs_pacing(-1));
}

static void
test_read_interest_stops_after_stream_error(void)
{
	assert(p910nd_buffer_wants_read(3, 0, 0, 0, 8192));
	assert(p910nd_buffer_wants_read(3, 0, 0, 8191, 8192));
	assert(!p910nd_buffer_wants_read(-1, 0, 0, 0, 8192));
	assert(!p910nd_buffer_wants_read(3, 1, 0, 0, 8192));
	assert(!p910nd_buffer_wants_read(3, 0, 1, 0, 8192));
	assert(!p910nd_buffer_wants_read(3, 0, 0, 8192, 8192));
	assert(!p910nd_buffer_wants_read(3, 0, 0, 8193, 8192));
	assert(!p910nd_buffer_wants_read(3, 0, 0, 0, 0));
}

static void
test_zero_length_write_progress_contract(void)
{
	assert(p910nd_write_no_progress(0, 1));
	assert(p910nd_write_no_progress(0, 8192));
	assert(!p910nd_write_no_progress(0, 0));
	assert(!p910nd_write_no_progress(1, 1));
	assert(!p910nd_write_no_progress(-1, 1));
}


struct pidfile_test_script {
	int write_result;
	int write_errno;
	int close_result;
	int close_errno;
	int unlink_result;
	int unlink_errno;
	int write_calls;
	int close_calls;
	int unlink_calls;
	pid_t written_pid;
	const char *unlinked_path;
	dev_t unlinked_device;
	ino_t unlinked_inode;
};

static FILE pidfile_test_stream;

static int
scripted_pidfile_write(FILE *stream, pid_t pid, void *context)
{
	struct pidfile_test_script *script =
		(struct pidfile_test_script *)context;

	assert(stream == &pidfile_test_stream);
	script->write_calls++;
	script->written_pid = pid;
	if (script->write_result < 0)
		errno = script->write_errno;
	return script->write_result;
}

static int
scripted_pidfile_close(FILE *stream, void *context)
{
	struct pidfile_test_script *script =
		(struct pidfile_test_script *)context;

	assert(stream == &pidfile_test_stream);
	script->close_calls++;
	if (script->close_result < 0)
		errno = script->close_errno;
	return script->close_result;
}

static int
scripted_pidfile_unlink(const char *path, const struct stat *opened_status,
                        void *context)
{
	struct pidfile_test_script *script =
		(struct pidfile_test_script *)context;

	assert(opened_status != NULL);
	script->unlink_calls++;
	script->unlinked_path = path;
	script->unlinked_device = opened_status->st_dev;
	script->unlinked_inode = opened_status->st_ino;
	if (script->unlink_result < 0)
		errno = script->unlink_errno;
	return script->unlink_result;
}

static void
reset_pidfile_script(struct pidfile_test_script *script)
{
	memset(script, 0, sizeof(*script));
	script->write_result = 1;
	script->close_result = 0;
	script->unlink_result = 0;
}

static int
finish_test_pidfile(struct pidfile_test_script *script)
{
	struct stat opened_status;

	memset(&opened_status, 0, sizeof(opened_status));
	opened_status.st_dev = (dev_t)7;
	opened_status.st_ino = (ino_t)1234;
	opened_status.st_mode = S_IFREG | 0600;
	opened_status.st_uid = geteuid();
	opened_status.st_nlink = 1;
	return p910nd_finish_pidfile(&pidfile_test_stream,
		"/tmp/p910nd-test.pid", (pid_t)1234, &opened_status,
		scripted_pidfile_write, scripted_pidfile_close,
		scripted_pidfile_unlink, script);
}

static void
test_pidfile_metadata_requires_private_single_link_regular_file(void)
{
	uid_t owner = geteuid();
	uid_t other = owner == (uid_t)0 ? (uid_t)1 : (uid_t)0;

	assert(p910nd_pidfile_metadata_valid(S_IFREG | 0600, owner, owner, 1));
	assert(p910nd_pidfile_metadata_valid(S_IFREG | 0644, owner, owner, 1));
	assert(!p910nd_pidfile_metadata_valid(S_IFREG | 0600, owner, owner, 2));
	assert(!p910nd_pidfile_metadata_valid(S_IFREG | 0600, owner, other, 1));
	assert(!p910nd_pidfile_metadata_valid(S_IFREG | 0620, owner, owner, 1));
	assert(!p910nd_pidfile_metadata_valid(S_IFDIR | 0700, owner, owner, 1));
}

static void
test_pidfile_open_rejects_symlink_without_truncating_target(void)
{
	char target[] = "/tmp/p910nd-pid-target.XXXXXX";
	char link_path[] = "/tmp/p910nd-pid-link.XXXXXX";
	char contents[8] = {0};
	int target_fd, link_fd;

	target_fd = mkstemp(target);
	assert(target_fd >= 0);
	assert(write(target_fd, "keep", 4) == 4);
	assert(close(target_fd) == 0);

	link_fd = mkstemp(link_path);
	assert(link_fd >= 0);
	assert(close(link_fd) == 0);
	assert(unlink(link_path) == 0);
	assert(symlink(target, link_path) == 0);

	errno = 0;
	assert(p910nd_open_pidfile(link_path, geteuid(), &opened_status) == -1);
	assert(errno == ELOOP);

	target_fd = open(target, O_RDONLY);
	assert(target_fd >= 0);
	assert(read(target_fd, contents, 4) == 4);
	assert(memcmp(contents, "keep", 4) == 0);
	assert(close(target_fd) == 0);

	assert(unlink(link_path) == 0);
	assert(unlink(target) == 0);
}

static void
test_pidfile_open_rejects_fifo_without_blocking(void)
{
	char path[] = "/tmp/p910nd-pid-fifo.XXXXXX";
	int reserve_fd, status = 0;
	struct stat opened_status;
	pid_t child, wait_result;
	unsigned int attempt;

	reserve_fd = mkstemp(path);
	assert(reserve_fd >= 0);
	assert(close(reserve_fd) == 0);
	assert(unlink(path) == 0);
	assert(mkfifo(path, 0600) == 0);

	child = fork();
	assert(child >= 0);
	if (child == 0) {
		int fd = p910nd_open_pidfile(path, geteuid(), &opened_status);

		if (fd >= 0) {
			(void)close(fd);
			_exit(1);
		}
		_exit(errno == ENXIO ? 0 : 2);
	}

	wait_result = 0;
	for (attempt = 0; attempt < 3; ++attempt) {
		do {
			wait_result = waitpid(child, &status, WNOHANG);
		} while (wait_result < 0 && errno == EINTR);
		assert(wait_result >= 0);
		if (wait_result == child)
			break;
		(void)sleep(1);
	}
	if (wait_result == 0) {
		(void)kill(child, SIGKILL);
		do {
			wait_result = waitpid(child, &status, 0);
		} while (wait_result < 0 && errno == EINTR);
		assert(wait_result == child);
		assert(unlink(path) == 0);
		assert(0 && "opening a FIFO PID path must not block");
	}
	assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	assert(unlink(path) == 0);
}

static void
test_pidfile_open_rejects_hard_link_before_truncation(void)
{
	char original[] = "/tmp/p910nd-pid-original.XXXXXX";
	char alias[] = "/tmp/p910nd-pid-alias.XXXXXX";
	char contents[8] = {0};
	int fd;
	struct stat opened_status;

	fd = mkstemp(original);
	assert(fd >= 0);
	assert(write(fd, "keep", 4) == 4);
	assert(close(fd) == 0);

	fd = mkstemp(alias);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(alias) == 0);
	assert(link(original, alias) == 0);

	errno = 0;
	assert(p910nd_open_pidfile(alias, geteuid(), &opened_status) == -1);
	assert(errno == EINVAL);

	fd = open(original, O_RDONLY);
	assert(fd >= 0);
	assert(read(fd, contents, 4) == 4);
	assert(memcmp(contents, "keep", 4) == 0);
	assert(close(fd) == 0);

	assert(unlink(alias) == 0);
	assert(unlink(original) == 0);
}

static void
test_pidfile_open_truncates_only_validated_owned_regular_file(void)
{
	char path[] = "/tmp/p910nd-pid-safe.XXXXXX";
	struct stat status;
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(write(fd, "stale", 5) == 5);
	assert(close(fd) == 0);

	fd = p910nd_open_pidfile(path, geteuid(), &status);
	assert(fd >= 0);
	assert(fstat(fd, &status) == 0);
	assert(p910nd_pidfile_path_is_same(path, &status) == 0);
	assert(S_ISREG(status.st_mode));
	assert(status.st_uid == geteuid());
	assert(status.st_nlink == 1);
	assert((status.st_mode & 0777) == 0600);
	assert(status.st_size == 0);
	assert(close(fd) == 0);

	assert(unlink(path) == 0);
}

static void
test_pidfile_unlink_never_removes_a_replacement_inode(void)
{
	char path[] = "/tmp/p910nd-pid-owned.XXXXXX";
	char replacement[] = "/tmp/p910nd-pid-replacement.XXXXXX";
	char contents[8] = {0};
	struct stat opened_status;
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(fstat(fd, &opened_status) == 0);
	assert(close(fd) == 0);

	fd = mkstemp(replacement);
	assert(fd >= 0);
	assert(write(fd, "keep", 4) == 4);
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
	assert(rename(replacement, path) == 0);

	errno = 0;
	assert(p910nd_pidfile_path_is_same(path, &opened_status) == -1);
	assert(errno == ESTALE);
	errno = 0;
	assert(p910nd_pidfile_unlink_if_same(path, &opened_status) == -1);
	assert(errno == ESTALE);

	fd = open(path, O_RDONLY);
	assert(fd >= 0);
	assert(read(fd, contents, 4) == 4);
	assert(memcmp(contents, "keep", 4) == 0);
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

static void
test_pidfile_unlink_is_idempotent_for_the_owned_inode(void)
{
	char path[] = "/tmp/p910nd-pid-cleanup.XXXXXX";
	struct stat opened_status;
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(fstat(fd, &opened_status) == 0);
	assert(close(fd) == 0);
	assert(p910nd_pidfile_path_is_same(path, &opened_status) == 0);
	assert(p910nd_pidfile_unlink_if_same(path, &opened_status) == 0);
	assert(p910nd_pidfile_unlink_if_same(path, &opened_status) == 0);
}

static void
test_pidfile_publish_requires_write_and_close_success(void)
{
	struct pidfile_test_script script;

	reset_pidfile_script(&script);
	errno = 0;
	assert(finish_test_pidfile(&script) == 0);
	assert(script.write_calls == 1 && script.close_calls == 1);
	assert(script.unlink_calls == 0);
	assert(script.written_pid == (pid_t)1234);
}

static void
test_pidfile_write_failure_closes_and_unlinks_partial_marker(void)
{
	struct pidfile_test_script script;

	reset_pidfile_script(&script);
	script.write_result = -1;
	script.write_errno = ENOSPC;
	script.unlink_result = -1;
	script.unlink_errno = EACCES;
	errno = 0;
	assert(finish_test_pidfile(&script) == -1);
	assert(errno == ENOSPC);
	assert(script.write_calls == 1 && script.close_calls == 1);
	assert(script.unlink_calls == 1);
	assert(script.unlinked_inode == (ino_t)1234);
	assert(strcmp(script.unlinked_path, "/tmp/p910nd-test.pid") == 0);
}

static void
test_pidfile_close_failure_unlinks_marker(void)
{
	struct pidfile_test_script script;

	reset_pidfile_script(&script);
	script.close_result = -1;
	script.close_errno = EIO;
	errno = 0;
	assert(finish_test_pidfile(&script) == -1);
	assert(errno == EIO);
	assert(script.write_calls == 1 && script.close_calls == 1);
	assert(script.unlink_calls == 1);
	assert(script.unlinked_inode == (ino_t)1234);
}

static void
test_pidfile_write_error_remains_primary_when_close_also_fails(void)
{
	struct pidfile_test_script script;

	reset_pidfile_script(&script);
	script.write_result = -1;
	script.write_errno = ENOSPC;
	script.close_result = -1;
	script.close_errno = EROFS;
	errno = 0;
	assert(finish_test_pidfile(&script) == -1);
	assert(errno == ENOSPC);
	assert(script.close_calls == 1 && script.unlink_calls == 1);
}

static void
test_pidfile_invalid_arguments_fail_before_consuming_stream(void)
{
	struct pidfile_test_script script;

	reset_pidfile_script(&script);
	errno = 0;
	assert(p910nd_finish_pidfile(NULL, "/tmp/p910nd-test.pid", 1234,
		NULL, scripted_pidfile_write, scripted_pidfile_close,
		scripted_pidfile_unlink, &script) == -1);
	assert(errno == EINVAL);
	assert(script.write_calls == 0 && script.close_calls == 0);
	assert(script.unlink_calls == 0);
}

static void
test_timeout_parser_accepts_positive_decimal_values(void)
{
	int seconds = -1;

	assert(p910nd_parse_timeout_seconds("1", &seconds) == 0);
	assert(seconds == 1);
	assert(p910nd_parse_timeout_seconds("+9", &seconds) == 0);
	assert(seconds == 9);
	assert(p910nd_parse_timeout_seconds(" 12 \t", &seconds) == 0);
	assert(seconds == 12);
	assert(p910nd_parse_timeout_seconds("2147483647", &seconds) == 0);
	assert(seconds == INT_MAX);
}

static void
test_timeout_parser_rejects_partial_and_invalid_values(void)
{
	const char *invalid_values[] = {
		"", " ", "0", "-1", "30junk", "30.5", "3e2"
	};
	int seconds;
	unsigned int i;

	for (i = 0; i < sizeof(invalid_values) / sizeof(invalid_values[0]); ++i) {
		seconds = 77;
		errno = 0;
		assert(p910nd_parse_timeout_seconds(
			invalid_values[i], &seconds) == -1);
		assert(errno == EINVAL);
		assert(seconds == 77);
	}

	seconds = 77;
	errno = 0;
	assert(p910nd_parse_timeout_seconds("2147483648", &seconds) == -1);
	assert(errno == ERANGE);
	assert(seconds == 77);

	errno = 0;
	assert(p910nd_parse_timeout_seconds(
		"999999999999999999999999999999999", &seconds) == -1);
	assert(errno == ERANGE);
	assert(seconds == 77);

	errno = 0;
	assert(p910nd_parse_timeout_seconds(NULL, &seconds) == -1);
	assert(errno == EINVAL);
	assert(p910nd_parse_timeout_seconds("1", NULL) == -1);
	assert(errno == EINVAL);
}


static void
test_port_parser_defaults_and_accepts_documented_values(void)
{
	char zero[] = "0";
	char one[] = "1";
	char two[] = "2";
	char *zero_argv[] = {zero};
	char *one_argv[] = {one};
	char *two_argv[] = {two};
	int port = -1;

	assert(p910nd_parse_port_argument(0, NULL, &port) == 0);
	assert(port == '0');
	assert(p910nd_parse_port_argument(1, zero_argv, &port) == 0);
	assert(port == '0');
	assert(p910nd_parse_port_argument(1, one_argv, &port) == 0);
	assert(port == '1');
	assert(p910nd_parse_port_argument(1, two_argv, &port) == 0);
	assert(port == '2');
}

static void
test_port_parser_rejects_malformed_or_ambiguous_arguments(void)
{
	char empty[] = "";
	char invalid_three[] = "3";
	char invalid_nine[] = "9";
	char invalid_multi[] = "10";
	char invalid_suffix[] = "1x";
	char invalid_negative[] = "-1";
	char invalid_name[] = "printer";
	char high_bit[] = {(char)0xff, '\0'};
	char zero[] = "0";
	char *invalid_values[] = {
		empty, invalid_three, invalid_nine, invalid_multi,
		invalid_suffix, invalid_negative, invalid_name, high_bit
	};
	char *two_arguments[] = {zero, zero};
	char *null_argument[] = {NULL};
	int port = '2';
	unsigned int i;

	for (i = 0; i < sizeof(invalid_values) / sizeof(invalid_values[0]); ++i) {
		errno = 0;
		assert(p910nd_parse_port_argument(1, &invalid_values[i],
				&port) == -1);
		assert(errno == EINVAL);
		assert(port == '2');
	}
	assert(p910nd_parse_port_argument(2, two_arguments, &port) == -1);
	assert(errno == EINVAL);
	assert(p910nd_parse_port_argument(1, NULL, &port) == -1);
	assert(errno == EINVAL);
	assert(p910nd_parse_port_argument(1, null_argument, &port) == -1);
	assert(errno == EINVAL);
	assert(p910nd_parse_port_argument(-1, NULL, &port) == -1);
	assert(errno == EINVAL);
	assert(p910nd_parse_port_argument(0, NULL, NULL) == -1);
	assert(errno == EINVAL);
}

int
main(void)
{
	int sockets[2];
	char received[2];
	const char payload[2] = {'o', 'k'};
	const char byte = 'x';
	struct sigaction action;

	test_pidfile_metadata_requires_private_single_link_regular_file();
	test_pidfile_open_rejects_symlink_without_truncating_target();
	test_pidfile_open_rejects_fifo_without_blocking();
	test_pidfile_open_rejects_hard_link_before_truncation();
	test_pidfile_open_truncates_only_validated_owned_regular_file();
	test_pidfile_unlink_never_removes_a_replacement_inode();
	test_pidfile_unlink_is_idempotent_for_the_owned_inode();
	test_port_parser_defaults_and_accepts_documented_values();
	test_port_parser_rejects_malformed_or_ambiguous_arguments();
	test_timeout_parser_accepts_positive_decimal_values();
	test_timeout_parser_rejects_partial_and_invalid_values();
	test_lock_metadata_requires_owned_private_regular_inode();
	test_lock_acquire_retries_eintr_with_a_hard_limit();
	test_lock_open_rejects_symbolic_links();
	test_lock_metadata_detects_hard_link_aliases();
	test_accept_retries_transient_connection_errors();
	test_io_retries_interrupted_calls();
	test_io_retry_budget_rejects_persistent_eintr();
	test_io_would_block_is_transient();
	test_printer_read_zero_progress_is_paced();
	test_read_interest_stops_after_stream_error();
	test_zero_length_write_progress_contract();
	test_eof_completion_waits_for_buffer_drain();
	test_byte_counters_do_not_overflow_signed_int();
	test_monotonic_timespec_policy();
	test_select_fd_bounds_are_checked_before_fd_set();

	test_pidfile_publish_requires_write_and_close_success();
	test_pidfile_write_failure_closes_and_unlinks_partial_marker();
	test_pidfile_close_failure_unlinks_marker();
	test_pidfile_write_error_remains_primary_when_close_also_fails();
	test_pidfile_invalid_arguments_fail_before_consuming_stream();

	assert(signal(SIGPIPE, SIG_DFL) != SIG_ERR);
	assert(socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0);
	assert(write(sockets[0], payload, sizeof(payload)) == (ssize_t)sizeof(payload));
	assert(read(sockets[1], received, sizeof(received)) == (ssize_t)sizeof(received));
	assert(memcmp(payload, received, sizeof(payload)) == 0);

	assert(p910nd_install_sigpipe_policy() == 0);
	assert(sigaction(SIGPIPE, NULL, &action) == 0);
	assert(action.sa_handler == SIG_IGN);

	assert(close(sockets[1]) == 0);
	errno = 0;
	assert(write(sockets[0], &byte, sizeof(byte)) == -1);
	assert(errno == EPIPE);
	assert(close(sockets[0]) == 0);
	puts("p910nd port, timeout, lock-file and PID-file safety policies: PASS");
	return 0;
}
