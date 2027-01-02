#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <signal.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "process_pidfile.h"
#include "process_pidfile_set_policy.h"
#include "process_io_retry_policy.h"

static void expect_valid(const char *record, size_t length,
			 pid_t expected_pid, unsigned long long expected_start)
{
	pid_t pid = 0;
	unsigned long long start_time = 0;
	assert(process_pidfile_parse_record(record, length, &pid, &start_time) == 0);
	assert(pid == expected_pid);
	assert(start_time == expected_start);
}

static void expect_invalid(const char *record, size_t length)
{
	pid_t pid = 0;
	unsigned long long start_time = 0;
	assert(process_pidfile_parse_record(record, length, &pid, &start_time) == -1);
}

static void expect_valid_link(const char *record, size_t length,
			      pid_t expected_pid, unsigned long long expected_start)
{
	pid_t pid = 0;
	unsigned long long start_time = 0;
	assert(process_pidfile_parse_link_record(record, length, &pid, &start_time) == 0);
	assert(pid == expected_pid);
	assert(start_time == expected_start);
}

static void expect_invalid_link(const char *record, size_t length)
{
	pid_t pid = 0;
	unsigned long long start_time = 0;
	assert(process_pidfile_parse_link_record(record, length, &pid, &start_time) == -1);
}

struct scripted_io {
	unsigned int interruptions;
	unsigned int calls;
	int failure;
	ssize_t result;
};

struct scripted_open_io {
	const char *path;
	int flags;
	unsigned int interruptions;
	unsigned int calls;
	int failure;
	int result;
};

static int
scripted_open(const char *path, int flags, void *opaque)
{
	struct scripted_open_io *io = (struct scripted_open_io *)opaque;

	assert(path != NULL && strcmp(path, io->path) == 0);
	assert(flags == io->flags);
	io->calls++;
	if (io->calls <= io->interruptions) {
		errno = EINTR;
		return -1;
	}
	if (io->failure) {
		errno = io->failure;
		return -1;
	}
	return io->result;
}


static ssize_t
scripted_read(int fd, void *buffer, size_t length, void *opaque)
{
	struct scripted_io *io = (struct scripted_io *)opaque;
	assert(fd == 7 && buffer != NULL && length > 0);
	io->calls++;
	if (io->calls <= io->interruptions) {
		errno = EINTR;
		return -1;
	}
	if (io->failure) {
		errno = io->failure;
		return -1;
	}
	return io->result;
}

static ssize_t
scripted_write(int fd, const void *buffer, size_t length, void *opaque)
{
	struct scripted_io *io = (struct scripted_io *)opaque;
	assert(fd == 7 && buffer != NULL && length > 0);
	io->calls++;
	if (io->calls <= io->interruptions) {
		errno = EINTR;
		return -1;
	}
	if (io->failure) {
		errno = io->failure;
		return -1;
	}
	return io->result;
}

static void
test_process_io_open_retry_policy(void)
{
	struct scripted_open_io io;

	memset(&io, 0, sizeof(io));
	io.path = "/run/test.pid";
	io.flags = O_RDONLY | O_NOFOLLOW;
	io.interruptions = PROCESS_IO_MAX_INTERRUPTS;
	io.result = 9;
	assert(process_io_open_with_retry(
		io.path, io.flags, scripted_open, &io) == 9);
	assert(io.calls == PROCESS_IO_MAX_INTERRUPTS + 1U);

	memset(&io, 0, sizeof(io));
	io.path = "/run/test.pid";
	io.flags = O_RDONLY | O_NOFOLLOW;
	io.interruptions = PROCESS_IO_MAX_INTERRUPTS + 1U;
	io.result = 9;
	errno = 0;
	assert(process_io_open_with_retry(
		io.path, io.flags, scripted_open, &io) == -1);
	assert(errno == EINTR);
	assert(io.calls == PROCESS_IO_MAX_INTERRUPTS + 1U);

	memset(&io, 0, sizeof(io));
	io.path = "/run/test.pid";
	io.flags = O_RDONLY;
	io.failure = EIO;
	errno = 0;
	assert(process_io_open_with_retry(
		io.path, io.flags, scripted_open, &io) == -1);
	assert(errno == EIO && io.calls == 1U);

	errno = 0;
	assert(process_io_open_with_retry(
		"/run/test.pid", O_RDONLY, NULL, &io) == -1);
	assert(errno == EINVAL);
}

static void
test_process_io_retry_policy(void)
{
	char byte = 'x';
	struct scripted_io io;

	memset(&io, 0, sizeof(io));
	io.interruptions = PROCESS_IO_MAX_INTERRUPTS;
	io.result = 1;
	assert(process_io_read_with_retry(7, &byte, 1, scripted_read, &io) == 1);
	assert(io.calls == PROCESS_IO_MAX_INTERRUPTS + 1);

	memset(&io, 0, sizeof(io));
	io.interruptions = PROCESS_IO_MAX_INTERRUPTS + 1;
	errno = 0;
	assert(process_io_read_with_retry(7, &byte, 1, scripted_read, &io) == -1);
	assert(errno == EINTR && io.calls == PROCESS_IO_MAX_INTERRUPTS + 1);

	memset(&io, 0, sizeof(io));
	io.interruptions = PROCESS_IO_MAX_INTERRUPTS;
	io.result = 0;
	assert(process_io_read_with_retry(7, &byte, 1, scripted_read, &io) == 0);
	assert(io.calls == PROCESS_IO_MAX_INTERRUPTS + 1);

	memset(&io, 0, sizeof(io));
	io.failure = EIO;
	errno = 0;
	assert(process_io_read_with_retry(7, &byte, 1, scripted_read, &io) == -1);
	assert(errno == EIO && io.calls == 1);

	memset(&io, 0, sizeof(io));
	io.interruptions = PROCESS_IO_MAX_INTERRUPTS;
	io.result = 1;
	assert(process_io_write_with_retry(7, &byte, 1, scripted_write, &io) == 1);
	assert(io.calls == PROCESS_IO_MAX_INTERRUPTS + 1);

	memset(&io, 0, sizeof(io));
	io.interruptions = PROCESS_IO_MAX_INTERRUPTS + 1;
	errno = 0;
	assert(process_io_write_with_retry(7, &byte, 1, scripted_write, &io) == -1);
	assert(errno == EINTR && io.calls == PROCESS_IO_MAX_INTERRUPTS + 1);

	memset(&io, 0, sizeof(io));
	io.failure = EIO;
	errno = 0;
	assert(process_io_write_with_retry(7, &byte, 1, scripted_write, &io) == -1);
	assert(errno == EIO && io.calls == 1);

	errno = 0;
	assert(process_io_read_with_retry(7, &byte, 1, NULL, &io) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(process_io_write_with_retry(7, &byte, 1, NULL, &io) == -1);
	assert(errno == EINVAL);
}

struct signal_dispatch_state {
	unsigned int process_calls;
	unsigned int group_calls;
	pid_t pid;
	int sig;
	int result;
	int failure_errno;
};

static int
fake_process_signal(pid_t pid, int sig, void *opaque)
{
	struct signal_dispatch_state *state = (struct signal_dispatch_state *)opaque;
	state->process_calls++;
	state->pid = pid;
	state->sig = sig;
	errno = state->failure_errno;
	return state->result;
}

static int
fake_group_signal(pid_t pid, int sig, void *opaque)
{
	struct signal_dispatch_state *state = (struct signal_dispatch_state *)opaque;
	state->group_calls++;
	state->pid = pid;
	state->sig = sig;
	errno = state->failure_errno;
	return state->result;
}

static void
test_process_pidfile_signal_dispatch_preserves_target_type(void)
{
	struct signal_dispatch_state state;
	memset(&state, 0, sizeof(state));
	assert(process_pidfile_signal_dispatch((pid_t)1234, SIGTERM, 0,
		fake_process_signal, fake_group_signal, &state) == 0);
	assert(state.process_calls == 1U && state.group_calls == 0U);
	assert(state.pid == (pid_t)1234 && state.sig == SIGTERM);

	memset(&state, 0, sizeof(state));
	assert(process_pidfile_signal_dispatch((pid_t)4321, SIGHUP, 1,
		fake_process_signal, fake_group_signal, &state) == 0);
	assert(state.process_calls == 0U && state.group_calls == 1U);
	assert(state.pid == (pid_t)4321 && state.sig == SIGHUP);

	memset(&state, 0, sizeof(state));
	state.result = -1;
	state.failure_errno = EPERM;
	errno = 0;
	assert(process_pidfile_signal_dispatch((pid_t)4321, SIGQUIT, 1,
		fake_process_signal, fake_group_signal, &state) == -1);
	assert(errno == EPERM && state.group_calls == 1U);

	memset(&state, 0, sizeof(state));
	errno = 0;
	assert(process_pidfile_signal_dispatch((pid_t)1, SIGTERM, 0,
		fake_process_signal, fake_group_signal, &state) == -1);
	assert(errno == EINVAL && state.process_calls == 0U);
	errno = 0;
	assert(process_pidfile_signal_dispatch((pid_t)1234, -1, 1,
		fake_process_signal, fake_group_signal, &state) == -1);
	assert(errno == EINVAL && state.group_calls == 0U);
	errno = 0;
	assert(process_pidfile_signal_dispatch((pid_t)1234, SIGTERM, 1,
		fake_process_signal, NULL, &state) == -1);
	assert(errno == EINVAL && state.group_calls == 0U);
}

static void
test_process_pidfile_reject_trailing_data_policy(void)
{
	errno = EBUSY;
	assert(process_pidfile_reject_trailing_data(0) == 0);
	assert(errno == 0);

	errno = 0;
	assert(process_pidfile_reject_trailing_data(1) == -1);
	assert(errno == EOVERFLOW);

	errno = EIO;
	assert(process_pidfile_reject_trailing_data(-1) == -1);
	assert(errno == EIO);
}

static void
test_process_pidfile_fd_path_identity_policy(void)
{
	struct stat opened, path_status;

	memset(&opened, 0, sizeof(opened));
	memset(&path_status, 0, sizeof(path_status));
	opened.st_mode = S_IFREG | 0644;
	opened.st_uid = 0;
	opened.st_nlink = 1;
	opened.st_dev = 7;
	opened.st_ino = 99;
	path_status = opened;
	errno = EBUSY;
	assert(process_pidfile_fd_path_matches(&opened, &path_status) == 0);
	assert(errno == 0);

	path_status.st_ino++;
	errno = 0;
	assert(process_pidfile_fd_path_matches(&opened, &path_status) == -1);
	assert(errno == ESTALE);
	path_status = opened;

	path_status.st_mode = S_IFLNK | 0777;
	errno = 0;
	assert(process_pidfile_fd_path_matches(&opened, &path_status) == -1);
	assert(errno == ESTALE);
	path_status = opened;

	path_status.st_uid = 1000;
	errno = 0;
	assert(process_pidfile_fd_path_matches(&opened, &path_status) == -1);
	assert(errno == EPERM);
	path_status = opened;

	path_status.st_nlink = 2;
	errno = 0;
	assert(process_pidfile_fd_path_matches(&opened, &path_status) == -1);
	assert(errno == EPERM);
	path_status = opened;

	path_status.st_mode |= 0020;
	errno = 0;
	assert(process_pidfile_fd_path_matches(&opened, &path_status) == -1);
	assert(errno == EPERM);

	errno = 0;
	assert(process_pidfile_fd_path_matches(NULL, &path_status) == -1);
	assert(errno == EINVAL);
}

static void
test_process_pidfile_fd_path_rejects_real_replacement(void)
{
	char path[] = "/tmp/process-pidfile-path-XXXXXX";
	char content[8] = { 0 };
	struct stat opened, path_status;
	int fd, replacement_fd;
	ssize_t count;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(fstat(fd, &opened) == 0);
	assert(lstat(path, &path_status) == 0);
	/* Match the production trust metadata while retaining real inode ids. */
	opened.st_mode = S_IFREG | 0644;
	opened.st_uid = 0;
	opened.st_nlink = 1;
	path_status.st_mode = S_IFREG | 0644;
	path_status.st_uid = 0;
	path_status.st_nlink = 1;
	assert(process_pidfile_fd_path_matches(&opened, &path_status) == 0);

	/* Keep the original descriptor open so the replacement cannot reuse its inode. */
	assert(unlink(path) == 0);
	replacement_fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(replacement_fd >= 0);
	assert(write(replacement_fd, "keep", 4) == 4);
	assert(close(replacement_fd) == 0);
	assert(lstat(path, &path_status) == 0);
	path_status.st_mode = S_IFREG | 0644;
	path_status.st_uid = 0;
	path_status.st_nlink = 1;

	errno = 0;
	assert(process_pidfile_fd_path_matches(&opened, &path_status) == -1);
	assert(errno == ESTALE);

	replacement_fd = open(path, O_RDONLY);
	assert(replacement_fd >= 0);
	count = read(replacement_fd, content, sizeof(content));
	assert(count == 4 && memcmp(content, "keep", 4) == 0);
	assert(close(replacement_fd) == 0);
	assert(close(fd) == 0);
	assert(unlink(path) == 0);
}

static void
test_process_pidfile_stale_snapshot_result(void)
{
	errno = EBUSY;
	assert(process_pidfile_stale_snapshot_result(
		       0, 0, (pid_t)2345, 123ULL,
		       (pid_t)2345, 123ULL) == PROCESS_PRESENCE_ABSENT);
	assert(errno == ESRCH);

	errno = 0;
	assert(process_pidfile_stale_snapshot_result(
		       0, 0, (pid_t)2345, 123ULL,
		       (pid_t)3456, 123ULL) == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EAGAIN);

	errno = 0;
	assert(process_pidfile_stale_snapshot_result(
		       0, 0, (pid_t)2345, 123ULL,
		       (pid_t)2345, 124ULL) == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EAGAIN);

	errno = 0;
	assert(process_pidfile_stale_snapshot_result(
		       -1, ENOENT, (pid_t)2345, 123ULL,
		       0, 0) == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EAGAIN);

	errno = 0;
	assert(process_pidfile_stale_snapshot_result(
		       -1, EACCES, (pid_t)2345, 123ULL,
		       0, 0) == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EACCES);

	errno = 0;
	assert(process_pidfile_stale_snapshot_result(
		       -1, 0, (pid_t)2345, 123ULL,
		       0, 0) == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EIO);
}

static void
test_process_pidfile_path_revalidation(void)
{
	errno = 0;
	assert(process_pidfile_target_matches((pid_t)1234, 99ULL,
					      (pid_t)1234, 99ULL) == 0);
	assert(errno == 0);

	errno = 0;
	assert(process_pidfile_target_matches((pid_t)1234, 99ULL,
					      (pid_t)4321, 99ULL) == -1);
	assert(errno == EAGAIN);

	errno = 0;
	assert(process_pidfile_target_matches((pid_t)1234, 99ULL,
					      (pid_t)1234, 100ULL) == -1);
	assert(errno == EAGAIN);

	errno = 0;
	assert(process_pidfile_target_matches((pid_t)1, 99ULL,
					      (pid_t)1234, 99ULL) == -1);
	assert(errno == EINVAL);

	errno = 0;
	assert(process_pidfile_target_matches((pid_t)1234, 0ULL,
					      (pid_t)1234, 99ULL) == -1);
	assert(errno == EINVAL);
}

static void
test_process_pidfile_signal_reused_generation_returns_eagain(const char *argv0)
{
	char pidfile_path[] = "/tmp/process-pidfile-signal-reused.XXXXXX";
	const char *process_name;
	const char *slash;
	char record[64];
	pid_t pid = 0;
	unsigned long long start_time = 0;
	ssize_t count;
	int fd;

	assert(argv0 != NULL && *argv0 != 0);
	slash = strrchr(argv0, '/');
	process_name = slash ? slash + 1 : argv0;
	assert(*process_name != 0);

	fd = mkstemp(pidfile_path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(pidfile_path) == 0);
	assert(process_pidfile_write(pidfile_path, process_name) == 0);

	fd = open(pidfile_path, O_RDONLY);
	assert(fd >= 0);
	count = read(fd, record, sizeof(record));
	assert(count > 0 && (size_t)count < sizeof(record));
	assert(close(fd) == 0);
	assert(process_pidfile_parse_record(record, (size_t)count,
					     &pid, &start_time) == 0);
	assert(pid == getpid());
	assert(start_time < ULLONG_MAX);

	/*
	 * A same-name process is visible at the recorded PID, but its start time
	 * is different. This is a live replacement, not an ESRCH/no-process case.
	 * Signal zero performs identity validation without delivering a signal.
	 */
	errno = 0;
	assert(process_pidfile_signal_identity(
		pid, start_time + 1ULL, process_name, 0, 0) == -1);
	assert(errno == EAGAIN);
	assert(unlink(pidfile_path) == 0);
}


static void
test_process_pidfile_signal_missing_target_revalidation(void)
{
	assert(process_pidfile_signal_missing_target_errno(
		PROCESS_PRESENCE_ABSENT, 0) == ESRCH);
	assert(process_pidfile_signal_missing_target_errno(
		PROCESS_PRESENCE_RUNNING, 0) == EAGAIN);
	assert(process_pidfile_signal_missing_target_errno(
		PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	assert(process_pidfile_signal_missing_target_errno(
		PROCESS_PRESENCE_UNKNOWN, 0) == EIO);
	assert(process_pidfile_signal_missing_target_errno(
		(enum process_presence)7, 0) == EIO);
}

static void
test_process_pidfile_signal_dispatch_result_errno(void)
{
	assert(process_pidfile_signal_dispatch_result_errno(
		0, ESRCH, PROCESS_PRESENCE_UNKNOWN, EACCES) == 0);
	assert(process_pidfile_signal_dispatch_result_errno(
		-1, EACCES, PROCESS_PRESENCE_RUNNING, 0) == EACCES);
	assert(process_pidfile_signal_dispatch_result_errno(
		-1, ESRCH, PROCESS_PRESENCE_ABSENT, 0) == ESRCH);
	/* A live original process or a replacement authority must remain retryable. */
	assert(process_pidfile_signal_dispatch_result_errno(
		-1, ESRCH, PROCESS_PRESENCE_RUNNING, 0) == EAGAIN);
	assert(process_pidfile_signal_dispatch_result_errno(
		-1, ESRCH, PROCESS_PRESENCE_UNKNOWN, EACCES) == EACCES);
	assert(process_pidfile_signal_dispatch_result_errno(
		-1, ESRCH, PROCESS_PRESENCE_UNKNOWN, 0) == EIO);
	assert(process_pidfile_signal_dispatch_result_errno(
		-1, ESRCH, (enum process_presence)7, 0) == EIO);
	assert(process_pidfile_signal_dispatch_result_errno(
		-1, 0, PROCESS_PRESENCE_ABSENT, 0) == EIO);
}

static void
test_process_pidfile_signal_recheck_errno_policy(void)
{
	assert(process_pidfile_signal_recheck_errno(
		PROCESS_PRESENCE_RUNNING, 0, 1) == EAGAIN);
	assert(process_pidfile_signal_recheck_errno(
		PROCESS_PRESENCE_RUNNING, 0, 0) == ESRCH);
	assert(process_pidfile_signal_recheck_errno(
		PROCESS_PRESENCE_ABSENT, 0, 0) == ESRCH);
	assert(process_pidfile_signal_recheck_errno(
		PROCESS_PRESENCE_UNKNOWN, EACCES, 0) == EACCES);
	assert(process_pidfile_signal_recheck_errno(
		PROCESS_PRESENCE_UNKNOWN, 0, 0) == EIO);
	assert(process_pidfile_signal_recheck_errno(
		PROCESS_PRESENCE_UNKNOWN, ENOENT, 0) == EIO);
	assert(process_pidfile_signal_recheck_errno(
		PROCESS_PRESENCE_UNKNOWN, ESRCH, 0) == EIO);
	assert(process_pidfile_signal_recheck_errno(
		(enum process_presence)7, 0, 0) == EIO);
	assert(process_pidfile_signal_recheck_errno(
		PROCESS_PRESENCE_ABSENT, 0, 1) == EIO);
}


static void
test_process_pidfile_identity_signal_rejects_invalid_generation(void)
{
	errno = 0;
	assert(process_pidfile_signal_identity((pid_t)1, 10ULL, "lpd",
		SIGTERM, 0) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(process_pidfile_signal_identity((pid_t)1234, 0ULL, "lpd",
		SIGTERM, 1) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(process_pidfile_signal_identity((pid_t)1234, 10ULL, "",
		SIGTERM, 0) == -1);
	assert(errno == EINVAL);
	errno = 0;
	assert(process_pidfile_signal_identity((pid_t)1234, 10ULL, "lpd",
		-1, 1) == -1);
	assert(errno == EINVAL);
}

static void
test_process_pidfile_missing_snapshot_revalidation(void)
{
	/* A no-match scan proves ABSENT only while the PID file stays missing. */
	errno = EBUSY;
	assert(process_pidfile_missing_snapshot_result(
		       PROCESS_PRESENCE_ABSENT, 0, -1, ENOENT) ==
	       PROCESS_PRESENCE_ABSENT);
	assert(errno == 0);

	/* A daemon can publish its authority file after procfs was enumerated. */
	errno = 0;
	assert(process_pidfile_missing_snapshot_result(
		       PROCESS_PRESENCE_ABSENT, 0, 0, 0) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EAGAIN);

	/* An unreadable/replaced authority is not equivalent to a missing file. */
	errno = 0;
	assert(process_pidfile_missing_snapshot_result(
		       PROCESS_PRESENCE_ABSENT, 0, -1, EACCES) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EACCES);
	errno = 0;
	assert(process_pidfile_missing_snapshot_result(
		       PROCESS_PRESENCE_ABSENT, 0, -1, 0) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EIO);

	/* A matching process or an incomplete scan remains UNKNOWN. */
	errno = 0;
	assert(process_pidfile_missing_snapshot_result(
		       PROCESS_PRESENCE_RUNNING, 0, -2, 0) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EAGAIN);
	errno = 0;
	assert(process_pidfile_missing_snapshot_result(
		       PROCESS_PRESENCE_UNKNOWN, EACCES, -2, 0) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EACCES);
	errno = 0;
	assert(process_pidfile_missing_snapshot_result(
		       PROCESS_PRESENCE_UNKNOWN, 0, -2, 0) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EIO);
	errno = 0;
	assert(process_pidfile_missing_snapshot_result(
		       (enum process_presence)7, 0, -1, ENOENT) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EIO);
}

static void
test_process_pidfile_missing_file_requires_inventory(const char *argv0)
{
	char missing_path[] = "/tmp/process-pidfile-missing.XXXXXX";
	const char *process_name;
	const char *slash;
	struct process_identity identity;
	enum process_presence state;
	int fd;

	assert(argv0 != NULL && *argv0 != 0);
	slash = strrchr(argv0, '/');
	process_name = slash ? slash + 1 : argv0;
	assert(*process_name != 0);

	fd = mkstemp(missing_path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(missing_path) == 0);

	memset(&identity, 0, sizeof(identity));
	identity.pid = (pid_t)4321;
	identity.start_time = 987654321ULL;
	identity.argv0_hash = 1234567UL;
	identity.argv1_hash = 7654321UL;
	strcpy(identity.comm, "unchanged");
	identity.comm_truncated = 1;

	/*
	 * The regression executable itself is a live matching process. Losing
	 * the PID-file authority must not turn that process into a false STOPPED
	 * result or publish an identity that was not selected by the file.
	 */
	errno = 0;
	state = process_pidfile_read_identity(missing_path, process_name,
					      &identity);
	if (state != PROCESS_PRESENCE_UNKNOWN || errno != EAGAIN)
		fprintf(stderr,
			"missing PID-file inventory: state=%d errno=%d (%s)\n",
			(int)state, errno, strerror(errno));
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EAGAIN);
	assert(identity.pid == (pid_t)4321);
	assert(identity.start_time == 987654321ULL);
	assert(identity.argv0_hash == 1234567UL);
	assert(identity.argv1_hash == 7654321UL);
	assert(strcmp(identity.comm, "unchanged") == 0);
	assert(identity.comm_truncated == 1);

	/* A complete procfs scan with no matching process may prove ABSENT. */
	errno = EINTR;
	state = process_pidfile_read_identity(
		missing_path, "padavan-no-such-service-6f2d91", &identity);
	assert(state == PROCESS_PRESENCE_ABSENT);
	assert(errno == 0);
}


struct pidfile_identity_fake_process {
	pid_t pid;
	char stat_text[256];
	char cmdline[256];
	size_t cmdline_length;
};

struct pidfile_identity_fake_context {
	struct pidfile_identity_fake_process process;
	struct pidfile_identity_fake_process extra_process;
	int directory_index;
	unsigned int inventory_scans;
	int expose_process;
	int expose_process_after_scan;
	int expose_extra_process;
	int expose_extra_process_after_scan;
	char process_name[64];
	int replace_process_after_scan;
	unsigned long long replacement_start_time;
	const char *publish_pidfile_path;
	pid_t publish_pid;
	unsigned long long publish_start_time;
};

static void *
pidfile_identity_fake_dir_open(void *opaque, const char *path)
{
	struct pidfile_identity_fake_context *context =
		(struct pidfile_identity_fake_context *)opaque;
	assert(strcmp(path, "/proc") == 0);
	context->inventory_scans++;
	context->directory_index = 0;
	return context;
}

static int
pidfile_identity_fake_dir_read(void *opaque, void *directory,
			       char *name, size_t capacity)
{
	struct pidfile_identity_fake_context *context =
		(struct pidfile_identity_fake_context *)opaque;
	pid_t listed_pid;
	int entry_index, length;

	assert(directory == context);
	entry_index = context->directory_index++;
	if (entry_index == 0) {
		listed_pid = context->expose_process ?
			context->process.pid : context->process.pid + 1;
	} else if (entry_index == 1 && context->expose_extra_process) {
		listed_pid = context->extra_process.pid;
	} else {
		return 0;
	}
	length = snprintf(name, capacity, "%ld", (long)listed_pid);
	if (length < 0 || (size_t)length >= capacity) {
		errno = ENAMETOOLONG;
		return -1;
	}
	return 1;
}

static int
pidfile_identity_fake_dir_close(void *opaque, void *directory)
{
	struct pidfile_identity_fake_context *context =
		(struct pidfile_identity_fake_context *)opaque;
	char record[64];
	const char *path = context->publish_pidfile_path;
	size_t offset = 0;
	int fd, length, saved_errno;

	assert(opaque == directory);
	if (path) {
		length = snprintf(record, sizeof(record), "%ld %llu\n",
				  (long)context->publish_pid,
				  context->publish_start_time);
		if (length <= 0 || (size_t)length >= sizeof(record)) {
			errno = EOVERFLOW;
			return -1;
		}
		fd = open(path, O_WRONLY | O_CREAT | O_EXCL, 0600);
		if (fd < 0)
			return -1;
		while (offset < (size_t)length) {
			ssize_t count = write(fd, record + offset,
					     (size_t)length - offset);
			if (count < 0 && errno == EINTR)
				continue;
			if (count <= 0) {
				saved_errno = errno > 0 ? errno : EIO;
				(void)close(fd);
				(void)unlink(path);
				errno = saved_errno;
				return -1;
			}
			offset += (size_t)count;
		}
		if (close(fd) != 0) {
			saved_errno = errno > 0 ? errno : EIO;
			(void)unlink(path);
			errno = saved_errno;
			return -1;
		}
		context->publish_pidfile_path = NULL;
		context->expose_process = 1;
	}
	/* Model a daemon entering procfs before it has published its PID file. */
	if (context->expose_process_after_scan) {
		context->expose_process_after_scan = 0;
		context->expose_process = 1;
	}
	if (context->expose_extra_process_after_scan) {
		context->expose_extra_process_after_scan = 0;
		context->expose_extra_process = 1;
	}
	if (context->replace_process_after_scan) {
		length = snprintf(context->process.stat_text,
				  sizeof(context->process.stat_text),
				  "%ld (%s) S 1 123 123 0 0 0 0 0 0 0 10 20 0 0 20 0 1 0 %llu 1024 1",
				  (long)context->process.pid, context->process_name,
				  context->replacement_start_time);
		assert(length > 0 &&
		       (size_t)length < sizeof(context->process.stat_text));
		context->replace_process_after_scan = 0;
	}
	return 0;
}

static int
pidfile_identity_fake_read_file(void *opaque, const char *path,
				char *buffer, size_t capacity, size_t *length)
{
	struct pidfile_identity_fake_context *context =
		(struct pidfile_identity_fake_context *)opaque;
	struct pidfile_identity_fake_process *process;
	char kind[16];
	long pid;
	const char *value;
	size_t value_length;

	if (sscanf(path, "/proc/%ld/%15s", &pid, kind) != 2) {
		errno = EINVAL;
		return -1;
	}
	if ((pid_t)pid == context->process.pid) {
		process = &context->process;
	} else if (context->expose_extra_process &&
		   (pid_t)pid == context->extra_process.pid) {
		process = &context->extra_process;
	} else {
		errno = ENOENT;
		return -1;
	}
	if (strcmp(kind, "stat") == 0) {
		value = process->stat_text;
		value_length = strlen(value);
	} else if (strcmp(kind, "cmdline") == 0) {
		value = process->cmdline;
		value_length = process->cmdline_length;
	} else {
		errno = EINVAL;
		return -1;
	}
	if (value_length >= capacity) {
		errno = EOVERFLOW;
		return -1;
	}
	memcpy(buffer, value, value_length);
	*length = value_length;
	return 0;
}

static void *
pidfile_identity_fake_allocate(void *opaque, size_t size)
{
	(void)opaque;
	return malloc(size);
}

static void *
pidfile_identity_fake_reallocate(void *opaque, void *pointer, size_t size)
{
	(void)opaque;
	return realloc(pointer, size);
}

static void
pidfile_identity_fake_release(void *opaque, void *pointer)
{
	(void)opaque;
	free(pointer);
}

static const struct process_inventory_ops pidfile_identity_fake_ops = {
	pidfile_identity_fake_dir_open,
	pidfile_identity_fake_dir_read,
	pidfile_identity_fake_dir_close,
	pidfile_identity_fake_read_file,
	pidfile_identity_fake_allocate,
	pidfile_identity_fake_reallocate,
	pidfile_identity_fake_release
};

static void
pidfile_identity_fake_process_init(
	struct pidfile_identity_fake_process *process, pid_t pid,
	const char *process_name, const char *argv0,
	unsigned long long start_time)
{
	int length;

	memset(process, 0, sizeof(*process));
	process->pid = pid;
	length = snprintf(process->stat_text, sizeof(process->stat_text),
			  "%ld (%s) S 1 123 123 0 0 0 0 0 0 0 10 20 0 0 20 0 1 0 %llu 1024 1",
			  (long)pid, process_name, start_time);
	assert(length > 0 && (size_t)length < sizeof(process->stat_text));
	length = snprintf(process->cmdline, sizeof(process->cmdline), "%s", argv0);
	assert(length > 0 && (size_t)length + 1 < sizeof(process->cmdline));
	process->cmdline_length = (size_t)length + 1;
}

static void
pidfile_identity_fake_init(struct pidfile_identity_fake_context *context,
			   pid_t pid, const char *process_name,
			   const char *argv0, unsigned long long start_time)
{
	int length;

	memset(context, 0, sizeof(*context));
	context->expose_process = 1;
	length = snprintf(context->process_name, sizeof(context->process_name),
			  "%s", process_name);
	assert(length > 0 && (size_t)length < sizeof(context->process_name));
	pidfile_identity_fake_process_init(&context->process, pid,
					  process_name, argv0, start_time);
}


static void
pidfile_identity_test_rewrite_record(const char *path, pid_t pid,
				     unsigned long long start_time)
{
	char record[64];
	size_t offset = 0;
	int fd, length;

	length = snprintf(record, sizeof(record), "%ld %llu\n",
			  (long)pid, start_time);
	assert(length > 0 && (size_t)length < sizeof(record));
	fd = open(path, O_WRONLY | O_TRUNC);
	assert(fd >= 0);
	while (offset < (size_t)length) {
		ssize_t count = write(fd, record + offset, (size_t)length - offset);
		if (count < 0 && errno == EINTR)
			continue;
		assert(count > 0);
		offset += (size_t)count;
	}
	assert(close(fd) == 0);
}


static void
pidfile_identity_fake_process_set_argv(
	struct pidfile_identity_fake_process *process,
	const char *argv0, const char *argv1, const char *argv2)
{
	const char *arguments[3];
	size_t lengths[3];
	size_t offset = 0;
	int i;

	assert(process != NULL && argv0 != NULL && argv1 != NULL &&
	       argv2 != NULL);
	arguments[0] = argv0;
	arguments[1] = argv1;
	arguments[2] = argv2;
	for (i = 0; i < 3; i++) {
		lengths[i] = strlen(arguments[i]) + 1;
		assert(lengths[i] <= sizeof(process->cmdline) - offset);
		memcpy(process->cmdline + offset, arguments[i], lengths[i]);
		offset += lengths[i];
	}
	process->cmdline_length = offset;
}

static void
test_process_pidfile_argv2_scopes_interface_identity(void)
{
	char pidfile_path[] = "/tmp/process-pidfile-argv2.XXXXXX";
	struct pidfile_identity_fake_context fake;
	struct process_identity identity;
	enum process_presence state;
	char record[64];
	int fd, length;

	fd = mkstemp(pidfile_path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(pidfile_path) == 0);

	pidfile_identity_fake_init(&fake, (pid_t)4321, "udhcpc",
				   "/sbin/udhcpc", 98765ULL);
	pidfile_identity_fake_process_set_argv(
		&fake.process, "/sbin/udhcpc", "-i", "eth3");

	/* A WAN udhcpc must not block LAN teardown when its PID file is absent. */
	errno = EINTR;
	state = process_pidfile_read_identity_argv2_with_ops(
		pidfile_path, "udhcpc", "br0", &identity,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_ABSENT);
	assert(errno == 0);
	assert(fake.inventory_scans == 2);

	/*
	 * A stale LAN PID-file path must not turn a live WAN client into a LAN
	 * owner, even if the file currently names that exact process generation.
	 */
	fd = open(pidfile_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	length = snprintf(record, sizeof(record), "%ld %llu\n",
			  (long)fake.process.pid, 98765ULL);
	assert(length > 0 && (size_t)length < sizeof(record));
	assert(write(fd, record, (size_t)length) == length);
	assert(close(fd) == 0);
	fake.inventory_scans = 0;
	errno = EINTR;
	state = process_pidfile_read_identity_argv2_with_ops(
		pidfile_path, "udhcpc", "br0", &identity,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_ABSENT);
	assert(errno == 0);
	assert(fake.inventory_scans == 2);
	assert(unlink(pidfile_path) == 0);

	/* An orphaned br0 process without the LAN PID file remains UNKNOWN. */
	fake.inventory_scans = 0;
	pidfile_identity_fake_process_set_argv(
		&fake.process, "/sbin/udhcpc", "-i", "br0");
	state = process_pidfile_read_identity_argv2_with_ops(
		pidfile_path, "udhcpc", "br0", &identity,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(errno == EAGAIN);
	assert(fake.inventory_scans == 1);

	/* A published br0 identity remains authorized for lifecycle signalling. */
	fd = open(pidfile_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(close(fd) == 0);
	length = snprintf(record, sizeof(record), "%ld %llu\n",
			  (long)fake.process.pid, 98765ULL);
	assert(length > 0 && (size_t)length < sizeof(record));
	fd = open(pidfile_path, O_WRONLY | O_TRUNC);
	assert(fd >= 0);
	assert(write(fd, record, (size_t)length) == length);
	assert(close(fd) == 0);
	fake.inventory_scans = 0;
	errno = 0;
	state = process_pidfile_read_identity_argv2_with_ops(
		pidfile_path, "udhcpc", "br0", &identity,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_RUNNING);
	assert(errno == 0);
	assert(identity.pid == fake.process.pid);
	assert(identity.start_time == 98765ULL);
	assert(process_identity_argv2_matches(&identity, "br0"));
	assert(unlink(pidfile_path) == 0);
}


static void
test_process_pidfile_identity_set(const char *argv0)
{
	char first_path[] = "/tmp/process-pidfile-set-first.XXXXXX";
	char second_path[] = "/tmp/process-pidfile-set-second.XXXXXX";
	const char *pidfile_paths[2];
	const char *process_name;
	const char *slash;
	struct pidfile_identity_fake_context fake;
	pid_t first_pid = 0, second_pid = 0;
	unsigned long long first_start_time = 0, second_start_time = 0;
	char record[64];
	int first_fd, second_fd, scan_error;
	enum process_presence state;
	ssize_t count;

	assert(argv0 != NULL && *argv0 != 0);
	slash = strrchr(argv0, '/');
	process_name = slash ? slash + 1 : argv0;
	assert(*process_name != 0);

	/* Keep exercising the production writer before testing the set reader. */
	first_fd = mkstemp(first_path);
	assert(first_fd >= 0);
	assert(close(first_fd) == 0);
	assert(unlink(first_path) == 0);
	second_fd = mkstemp(second_path);
	assert(second_fd >= 0);
	assert(close(second_fd) == 0);
	assert(unlink(second_path) == 0);
	assert(process_pidfile_write(first_path, process_name) == 0);
	assert(process_pidfile_write(second_path, process_name) == 0);

	first_fd = open(first_path, O_RDONLY);
	assert(first_fd >= 0);
	count = read(first_fd, record, sizeof(record));
	assert(count > 0 && (size_t)count < sizeof(record));
	assert(close(first_fd) == 0);
	errno = 0;
	if (process_pidfile_parse_record(record, (size_t)count,
					 &first_pid, &first_start_time) != 0) {
		size_t byte_index;

		fprintf(stderr,
			"PID record parse diagnostic: path=%s count=%ld errno=%d bytes=",
			first_path, (long)count, errno);
		for (byte_index = 0; byte_index < (size_t)count; byte_index++)
			fprintf(stderr, "%02x", (unsigned int)(unsigned char)record[byte_index]);
		fputc('\n', stderr);
		assert(0);
	}
	second_fd = open(second_path, O_RDONLY);
	assert(second_fd >= 0);
	count = read(second_fd, record, sizeof(record));
	assert(count > 0 && (size_t)count < sizeof(record));
	assert(close(second_fd) == 0);
	assert(process_pidfile_parse_record(record, (size_t)count,
					    &second_pid, &second_start_time) == 0);
	assert(first_pid == second_pid);
	assert(first_start_time == second_start_time);

	pidfile_identity_fake_init(&fake, first_pid, process_name, argv0,
				   first_start_time);
	/*
	 * The identity under test is this test process itself. A separate
	 * non-init entry is needed to prove that the fake /proc view is not
	 * merely PID 1 plus the scanner's own PID.
	 */
	fake.expose_extra_process = 1;
	pidfile_identity_fake_process_init(&fake.extra_process, first_pid + 1000,
					   "inventory-witness",
					   "/usr/bin/inventory-witness", 9999ULL);
	pidfile_paths[0] = first_path;
	pidfile_paths[1] = second_path;

	/* A complete set of published link identities must report RUNNING. */
	scan_error = -1;
	errno = EINTR;
	state = process_pidfile_read_identity_set_with_ops(
		pidfile_paths, 2, process_name, &scan_error,
		&pidfile_identity_fake_ops, &fake);
	if (state != PROCESS_PRESENCE_RUNNING)
		fprintf(stderr,
			"PID identity set fake-proc diagnostic: pid=%ld name=%s state=%d error=%d errno=%d\n",
			(long)first_pid, process_name, (int)state, scan_error, errno);
	assert(state == PROCESS_PRESENCE_RUNNING);
	assert(scan_error == 0 && errno == 0);

	/*
	 * Losing one link's not-yet-published PID file while the shared process
	 * inventory is live is retryable uncertainty, never a false ABSENT.
	 */
	assert(unlink(second_path) == 0);
	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_set_with_ops(
		pidfile_paths, 2, process_name, &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EAGAIN && errno == EAGAIN);

	/* A malformed member is permanent uncertainty and must dominate RUNNING. */
	pidfile_paths[1] = NULL;
	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_set_with_ops(
		pidfile_paths, 2, process_name, &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EINVAL && errno == EINVAL);

	assert(unlink(first_path) == 0);
}



static void
test_process_pidfile_argv2_identity_set(void)
{
	char first_path[] = "/tmp/process-pidfile-argv2-set-first.XXXXXX";
	char second_path[] = "/tmp/process-pidfile-argv2-set-second.XXXXXX";
	const char *pidfile_paths[2], *expected_argv2[2];
	const char *swapped_argv2[2], *single_path[1], *single_argv2[1];
	const char *duplicate_paths[2], *duplicate_argv2[2];
	struct pidfile_identity_fake_context fake;
	enum process_presence state;
	int first_fd, second_fd, scan_error;

	first_fd = mkstemp(first_path);
	assert(first_fd >= 0 && close(first_fd) == 0);
	second_fd = mkstemp(second_path);
	assert(second_fd >= 0 && close(second_fd) == 0);
	pidfile_identity_test_rewrite_record(
		first_path, (pid_t)4321, 98765ULL);
	pidfile_identity_test_rewrite_record(
		second_path, (pid_t)4322, 98766ULL);

	pidfile_identity_fake_init(
		&fake, (pid_t)4321, "pppd", "/usr/sbin/pppd", 98765ULL);
	fake.expose_extra_process = 1;
	pidfile_identity_fake_process_init(
		&fake.extra_process, (pid_t)4322, "pppd",
		"/usr/sbin/pppd", 98766ULL);
	pidfile_identity_fake_process_set_argv(
		&fake.process, "/usr/sbin/pppd", "file",
		"/tmp/ppp/options.wan0");
	pidfile_identity_fake_process_set_argv(
		&fake.extra_process, "/usr/sbin/pppd", "file",
		"/tmp/ppp/options.wan1");

	pidfile_paths[0] = first_path;
	pidfile_paths[1] = second_path;
	expected_argv2[0] = "/tmp/ppp/options.wan0";
	expected_argv2[1] = "/tmp/ppp/options.wan1";

	/* Two PID files and two private options paths must form a bijection. */
	fake.inventory_scans = 0;
	scan_error = -1;
	errno = EINTR;
	state = process_pidfile_read_identity_argv2_set_with_ops(
		pidfile_paths, expected_argv2, 2, "pppd", &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_RUNNING);
	assert(scan_error == 0 && errno == 0);
	assert(fake.inventory_scans == 1);

	/* Reversing the expected argv[2] values must never report RUNNING. */
	swapped_argv2[0] = expected_argv2[1];
	swapped_argv2[1] = expected_argv2[0];
	fake.inventory_scans = 0;
	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_argv2_set_with_ops(
		pidfile_paths, swapped_argv2, 2, "pppd", &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EAGAIN && errno == EAGAIN);
	assert(fake.inventory_scans == 1);

	/* A same-name PPPD outside the collected link set is unowned. */
	single_path[0] = first_path;
	single_argv2[0] = expected_argv2[0];
	fake.inventory_scans = 0;
	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_argv2_set_with_ops(
		single_path, single_argv2, 1, "pppd", &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EAGAIN && errno == EAGAIN);
	assert(fake.inventory_scans == 1);

	/* Duplicate argv[2] paths are an invalid link mapping. */
	duplicate_paths[0] = first_path;
	duplicate_paths[1] = second_path;
	duplicate_argv2[0] = expected_argv2[0];
	duplicate_argv2[1] = expected_argv2[0];
	fake.inventory_scans = 0;
	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_argv2_set_with_ops(
		duplicate_paths, duplicate_argv2, 2, "pppd", &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EINVAL && errno == EINVAL);
	assert(fake.inventory_scans == 0);

	/* Duplicate PID-file pathnames are rejected before procfs is scanned. */
	duplicate_paths[0] = first_path;
	duplicate_paths[1] = first_path;
	fake.inventory_scans = 0;
	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_argv2_set_with_ops(
		duplicate_paths, expected_argv2, 2, "pppd", &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EINVAL && errno == EINVAL);
	assert(fake.inventory_scans == 0);

	/* Two link PID files may not alias the same live PID generation. */
	pidfile_identity_test_rewrite_record(
		first_path, (pid_t)4322, 98766ULL);
	fake.inventory_scans = 0;
	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_argv2_set_with_ops(
		pidfile_paths, expected_argv2, 2, "pppd", &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EAGAIN && errno == EAGAIN);
	assert(fake.inventory_scans == 0);

	assert(unlink(first_path) == 0);
	assert(unlink(second_path) == 0);
}


static void
test_process_pidfile_pid_reuse_generation_change_is_unknown(const char *argv0)
{
	char pidfile_path[] = "/tmp/process-pidfile-reused-pid.XXXXXX";
	const char *pidfile_paths[1];
	const char *process_name;
	const char *slash;
	struct pidfile_identity_fake_context fake;
	pid_t recorded_pid = 0;
	unsigned long long recorded_start_time = 0;
	char record[64];
	int fd, scan_error;
	enum process_presence state;
	ssize_t count;

	assert(argv0 != NULL && *argv0 != 0);
	slash = strrchr(argv0, '/');
	process_name = slash ? slash + 1 : argv0;
	assert(*process_name != 0);

	fd = mkstemp(pidfile_path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(pidfile_path) == 0);

	/* Capture a real PID-file generation, then model it at a distinct PID. */
	assert(process_pidfile_write(pidfile_path, process_name) == 0);
	fd = open(pidfile_path, O_RDONLY);
	assert(fd >= 0);
	count = read(fd, record, sizeof(record));
	assert(count > 0 && (size_t)count < sizeof(record));
	assert(close(fd) == 0);
	assert(process_pidfile_parse_record(record, (size_t)count,
					 &recorded_pid, &recorded_start_time) == 0);
	assert(recorded_pid == getpid() && recorded_pid < INT_MAX - 200000);
	recorded_pid += 1000;
	pidfile_identity_test_rewrite_record(pidfile_path, recorded_pid,
					     recorded_start_time);

	/*
	 * Model the kernel reusing the recorded PID for a new instance of the
	 * same daemon before the old PID file is replaced. The PID matches but
	 * its start time does not; this must remain retryable, never ABSENT.
	 */
	pidfile_identity_fake_init(&fake, recorded_pid, process_name, argv0,
				   recorded_start_time + 1ULL);
	pidfile_paths[0] = pidfile_path;
	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_set_with_ops(
		pidfile_paths, 1, process_name, &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EAGAIN && errno == EAGAIN);
	assert(unlink(pidfile_path) == 0);
}


static void
test_process_pidfile_pid_reuse_after_snapshot_is_unknown(const char *argv0)
{
	char pidfile_path[] = "/tmp/process-pidfile-after-snapshot-reuse.XXXXXX";
	const char *pidfile_paths[1];
	const char *process_name;
	const char *slash;
	struct pidfile_identity_fake_context fake;
	pid_t recorded_pid = 0;
	unsigned long long recorded_start_time = 0;
	char record[64];
	int fd, scan_error;
	enum process_presence state;
	ssize_t count;

	assert(argv0 != NULL && *argv0 != 0);
	slash = strrchr(argv0, '/');
	process_name = slash ? slash + 1 : argv0;
	assert(*process_name != 0);

	fd = mkstemp(pidfile_path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(pidfile_path) == 0);
	assert(process_pidfile_write(pidfile_path, process_name) == 0);
	fd = open(pidfile_path, O_RDONLY);
	assert(fd >= 0);
	count = read(fd, record, sizeof(record));
	assert(count > 0 && (size_t)count < sizeof(record));
	assert(close(fd) == 0);
	assert(process_pidfile_parse_record(record, (size_t)count,
					     &recorded_pid, &recorded_start_time) == 0);
	assert(recorded_pid == getpid() && recorded_pid < INT_MAX - 200000);
	recorded_pid += 1000;
	pidfile_identity_test_rewrite_record(pidfile_path, recorded_pid,
					     recorded_start_time);

	/*
	 * Hide the replacement for the first complete procfs scan, then expose
	 * it as the same PID/name before the PID-file absence confirmation.
	 * A stale on-disk record must not turn that raced replacement into ABSENT.
	 */
	pidfile_identity_fake_init(&fake, recorded_pid, process_name, argv0,
				   recorded_start_time + 1ULL);
	fake.expose_process = 0;
	fake.expose_process_after_scan = 1;
	pidfile_paths[0] = pidfile_path;
	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_set_with_ops(
		pidfile_paths, 1, process_name, &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EAGAIN && errno == EAGAIN);
	assert(unlink(pidfile_path) == 0);
}


static void
test_process_pidfile_pid_reuse_during_identity_validation_is_unknown(
	const char *argv0)
{
	char pidfile_path[] = "/tmp/process-pidfile-validation-reuse.XXXXXX";
	const char *pidfile_paths[1];
	const char *process_name;
	const char *slash;
	struct pidfile_identity_fake_context fake;
	pid_t recorded_pid = 0;
	unsigned long long recorded_start_time = 0;
	char record[64];
	int fd, scan_error;
	enum process_presence state;
	ssize_t count;

	assert(argv0 != NULL && *argv0 != 0);
	slash = strrchr(argv0, '/');
	process_name = slash ? slash + 1 : argv0;
	assert(*process_name != 0);

	fd = mkstemp(pidfile_path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(pidfile_path) == 0);
	assert(process_pidfile_write(pidfile_path, process_name) == 0);
	fd = open(pidfile_path, O_RDONLY);
	assert(fd >= 0);
	count = read(fd, record, sizeof(record));
	assert(count > 0 && (size_t)count < sizeof(record));
	assert(close(fd) == 0);
	assert(process_pidfile_parse_record(record, (size_t)count,
					     &recorded_pid, &recorded_start_time) == 0);
	assert(recorded_pid == getpid() && recorded_pid < INT_MAX - 200000);
	recorded_pid += 1000;
	pidfile_identity_test_rewrite_record(pidfile_path, recorded_pid,
					     recorded_start_time);

	/*
	 * The first procfs scan captures the recorded generation. Reuse that
	 * PID before process_identity_validate() reads /proc again; a second
	 * same-name scan must see the replacement and return retryable EAGAIN.
	 */
	pidfile_identity_fake_init(&fake, recorded_pid, process_name, argv0,
				   recorded_start_time);
	fake.replace_process_after_scan = 1;
	fake.replacement_start_time = recorded_start_time + 1ULL;
	pidfile_paths[0] = pidfile_path;
	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_set_with_ops(
		pidfile_paths, 1, process_name, &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EAGAIN && errno == EAGAIN);
	assert(unlink(pidfile_path) == 0);
}


static void
test_process_pidfile_batch_recheck_rejects_untracked_generation(
	const char *argv0)
{
	char stale_path[] = "/tmp/process-pidfile-batch-stale.XXXXXX";
	char live_path[] = "/tmp/process-pidfile-batch-live.XXXXXX";
	const char *pidfile_paths[2];
	const char *process_name;
	const char *slash;
	struct pidfile_identity_fake_context fake;
	pid_t live_pid = 0, stale_pid, extra_pid;
	unsigned long long live_start_time = 0;
	char record[64];
	int stale_fd, live_fd, scan_error;
	enum process_presence state;
	ssize_t count;

	assert(argv0 != NULL && *argv0 != 0);
	slash = strrchr(argv0, '/');
	process_name = slash ? slash + 1 : argv0;
	assert(*process_name != 0);

	stale_fd = mkstemp(stale_path);
	live_fd = mkstemp(live_path);
	assert(stale_fd >= 0 && live_fd >= 0);
	assert(close(stale_fd) == 0 && close(live_fd) == 0);
	assert(unlink(stale_path) == 0 && unlink(live_path) == 0);
	assert(process_pidfile_write(stale_path, process_name) == 0);
	assert(process_pidfile_write(live_path, process_name) == 0);

	live_fd = open(live_path, O_RDONLY);
	assert(live_fd >= 0);
	count = read(live_fd, record, sizeof(record));
	assert(count > 0 && (size_t)count < sizeof(record));
	assert(close(live_fd) == 0);
	assert(process_pidfile_parse_record(record, (size_t)count,
					    &live_pid, &live_start_time) == 0);
	assert(live_pid == getpid() && live_pid < INT_MAX - 200000);
	live_pid += (pid_t)1000;
	pidfile_identity_test_rewrite_record(live_path, live_pid, live_start_time);
	stale_pid = live_pid + (pid_t)1000;
	extra_pid = live_pid + (pid_t)2000;
	assert(stale_pid > 1 && stale_pid != live_pid);
	assert(extra_pid > 1 && extra_pid != live_pid &&
	       extra_pid != stale_pid);
	pidfile_identity_test_rewrite_record(
		stale_path, stale_pid, live_start_time + 100ULL);
	pidfile_paths[0] = stale_path;
	pidfile_paths[1] = live_path;

	/*
	 * An unrelated task proves that procfs is complete, while neither
	 * PID-file generation is present under the target process name.
	 */
	pidfile_identity_fake_init(&fake, stale_pid, "inventory-witness",
				   "/usr/bin/inventory-witness",
				   live_start_time + 100ULL);
	scan_error = -1;
	errno = EINTR;
	state = process_pidfile_read_identity_set_with_ops(
		pidfile_paths, 2, process_name, &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_ABSENT);
	assert(scan_error == 0 && errno == 0);
	assert(fake.inventory_scans == 2);

	/*
	 * A same-name PID appearing only in the final scan is not authorized.
	 * Keep the first scan complete with the unrelated inventory witness.
	 */
	pidfile_identity_fake_init(&fake, stale_pid, "inventory-witness",
				   "/usr/bin/inventory-witness",
				   live_start_time + 100ULL);
	pidfile_identity_fake_process_init(&fake.extra_process, extra_pid,
					  process_name, argv0,
					  live_start_time + 200ULL);
	fake.expose_extra_process_after_scan = 1;
	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_set_with_ops(
		pidfile_paths, 2, process_name, &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EAGAIN && errno == EAGAIN);
	assert(fake.inventory_scans == 2);

	assert(unlink(stale_path) == 0);
	assert(unlink(live_path) == 0);
}

static void
test_process_pidfile_batch_recheck_allows_authorized_sibling(const char *argv0)
{
	char live_path[] = "/tmp/process-pidfile-batch-live.XXXXXX";
	char stale_path[] = "/tmp/process-pidfile-batch-stale.XXXXXX";
	const char *pidfile_paths[2];
	const char *process_name;
	const char *slash;
	struct pidfile_identity_fake_context fake;
	pid_t live_pid = 0, stale_pid;
	unsigned long long live_start_time = 0;
	char record[64];
	ssize_t count, written;
	int live_fd, stale_fd, scan_error;
	int record_length;
	enum process_presence state;

	assert(argv0 != NULL && *argv0 != 0);
	slash = strrchr(argv0, '/');
	process_name = slash ? slash + 1 : argv0;
	assert(*process_name != 0);

	live_fd = mkstemp(live_path);
	assert(live_fd >= 0);
	assert(close(live_fd) == 0);
	assert(unlink(live_path) == 0);
	assert(process_pidfile_write(live_path, process_name) == 0);

	live_fd = open(live_path, O_RDONLY);
	assert(live_fd >= 0);
	count = read(live_fd, record, sizeof(record));
	assert(count > 0 && (size_t)count < sizeof(record));
	assert(close(live_fd) == 0);
	assert(process_pidfile_parse_record(record, (size_t)count,
					     &live_pid, &live_start_time) == 0);
	assert(live_pid == getpid() && live_pid < INT_MAX - 101000);
	live_pid += (pid_t)1000;
	pidfile_identity_test_rewrite_record(live_path, live_pid, live_start_time);

	stale_fd = mkstemp(stale_path);
	assert(stale_fd >= 0);
	stale_pid = live_pid + 100000;
	assert(stale_pid > 1 && stale_pid != live_pid);
	record_length = snprintf(record, sizeof(record), "%ld %llu\n",
				 (long)stale_pid, live_start_time + 1ULL);
	assert(record_length > 0 && (size_t)record_length < sizeof(record));
	written = write(stale_fd, record, (size_t)record_length);
	assert(written == record_length);
	assert(close(stale_fd) == 0);

	/*
	 * The final shared procfs snapshot contains the live sibling process.
	 * It is safe to ignore that same-name process only because another
	 * batch entry has already validated its exact PID/start-time identity.
	 */
	pidfile_identity_fake_init(&fake, live_pid, process_name, argv0,
				   live_start_time);
	pidfile_paths[0] = live_path;
	pidfile_paths[1] = stale_path;
	scan_error = -1;
	errno = 0;
	state = process_pidfile_read_identity_set_with_ops(
		pidfile_paths, 2, process_name, &scan_error,
		&pidfile_identity_fake_ops, &fake);
	/* The sibling authorizes the snapshot; the stale PID-file member remains absent. */
	assert(state == PROCESS_PRESENCE_ABSENT);
	assert(scan_error == 0);

	assert(unlink(live_path) == 0);
	assert(unlink(stale_path) == 0);
}


static void
test_process_pidfile_batch_missing_authority_uses_shared_recheck(
	const char *argv0)
{
	char first_path[] = "/tmp/process-pidfile-batch-missing-a.XXXXXX";
	char second_path[] = "/tmp/process-pidfile-batch-missing-b.XXXXXX";
	const char *pidfile_paths[2];
	const char *process_name;
	const char *slash;
	struct pidfile_identity_fake_context fake;
	int first_fd, second_fd, scan_error;
	enum process_presence state;

	assert(argv0 != NULL && *argv0 != 0);
	slash = strrchr(argv0, '/');
	process_name = slash ? slash + 1 : argv0;
	assert(*process_name != 0);

	first_fd = mkstemp(first_path);
	assert(first_fd >= 0);
	second_fd = mkstemp(second_path);
	assert(second_fd >= 0);
	assert(close(first_fd) == 0);
	assert(close(second_fd) == 0);
	assert(unlink(first_path) == 0);
	assert(unlink(second_path) == 0);

	/* A complete no-match scan plus two still-missing authorities is ABSENT. */
	pidfile_identity_fake_init(&fake, (pid_t)4321, process_name, argv0, 1234ULL);
	fake.expose_process = 0;
	pidfile_paths[0] = first_path;
	pidfile_paths[1] = second_path;
	scan_error = -1;
	errno = 0;
	state = process_pidfile_read_identity_set_with_ops(
		pidfile_paths, 2, process_name, &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(state == PROCESS_PRESENCE_ABSENT);
	assert(scan_error == 0 && errno == 0);
	/* Initial scan, missing-file refresh, and exactly one shared final scan. */
	assert(fake.inventory_scans == 3);
}


static void
test_process_pidfile_set_publication_after_snapshot(const char *argv0)
{
	char pidfile_path[] = "/tmp/process-pidfile-set-race.XXXXXX";
	const char *pidfile_paths[1];
	const char *process_name;
	const char *slash;
	struct pidfile_identity_fake_context fake;
	enum process_presence state;
	int fd, scan_error;

	assert(argv0 != NULL && *argv0 != 0);
	slash = strrchr(argv0, '/');
	process_name = slash ? slash + 1 : argv0;
	assert(*process_name != 0);

	fd = mkstemp(pidfile_path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(pidfile_path) == 0);

	/*
	 * Model a daemon that starts and publishes its PID file after the batch
	 * reader captures the missing authority but before the procfs snapshot
	 * is finalized. A separate fake task keeps the no-match scan complete;
	 * the directory-close callback publishes the new PID-file generation.
	 */
	pidfile_identity_fake_init(&fake, (pid_t)4321, process_name,
				   argv0, 987654321ULL);
	fake.expose_process = 0;
	fake.publish_pidfile_path = pidfile_path;
	fake.publish_pid = (pid_t)4321;
	fake.publish_start_time = 987654321ULL;
	pidfile_paths[0] = pidfile_path;

	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_set_with_ops(
		pidfile_paths, 1, process_name, &scan_error,
		&pidfile_identity_fake_ops, &fake);
	assert(fake.expose_process == 1);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EAGAIN && errno == EAGAIN);
	assert(access(pidfile_path, F_OK) == 0);
	assert(unlink(pidfile_path) == 0);
}


static void
test_process_pidfile_set_daemon_appears_before_pidfile_publication(
	const char *argv0)
{
	char pidfile_path[] = "/tmp/process-pidfile-set-startup.XXXXXX";
	const char *pidfile_paths[1];
	const char *process_name;
	const char *slash;
	struct pidfile_identity_fake_context fake;
	enum process_presence state;
	int fd, scan_error, result_errno;

	assert(argv0 != NULL && *argv0 != 0);
	slash = strrchr(argv0, '/');
	process_name = slash ? slash + 1 : argv0;
	assert(*process_name != 0);

	fd = mkstemp(pidfile_path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(unlink(pidfile_path) == 0);

	/*
	 * The first complete procfs snapshot sees no daemon. It starts before
	 * the PID-file recheck but has not published its authority yet. A second
	 * shared snapshot must notice the live process and return retryable
	 * uncertainty instead of falsely reporting the service stopped.
	 */
	pidfile_identity_fake_init(&fake, (pid_t)4321, process_name,
				   argv0, 987654321ULL);
	fake.expose_process = 0;
	fake.expose_process_after_scan = 1;
	pidfile_paths[0] = pidfile_path;

	scan_error = 0;
	errno = 0;
	state = process_pidfile_read_identity_set_with_ops(
		pidfile_paths, 1, process_name, &scan_error,
		&pidfile_identity_fake_ops, &fake);
	result_errno = errno;
	assert(fake.expose_process == 1);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(scan_error == EAGAIN && result_errno == EAGAIN);
	assert(access(pidfile_path, F_OK) != 0 && errno == ENOENT);
}


static void
test_process_pidfile_set_state_policy(void)
{
	struct process_pidfile_set_state state;
	int error = -1;

	process_pidfile_set_state_init(&state);
	assert(process_pidfile_set_state_record(
		&state, PROCESS_PRESENCE_RUNNING, 0) == 0);
	assert(process_pidfile_set_state_record(
		&state, PROCESS_PRESENCE_RUNNING, 0) == 0);
	assert(process_pidfile_set_state_result(&state, &error) ==
	       PROCESS_PRESENCE_RUNNING);
	assert(error == 0 && errno == 0);

	process_pidfile_set_state_init(&state);
	assert(process_pidfile_set_state_record(
		&state, PROCESS_PRESENCE_RUNNING, 0) == 0);
	assert(process_pidfile_set_state_record(
		&state, PROCESS_PRESENCE_ABSENT, 0) == 0);
	assert(process_pidfile_set_state_result(&state, &error) ==
	       PROCESS_PRESENCE_ABSENT);
	assert(error == 0 && errno == 0);

	/* A not-yet-published linkname PID file is retryable during startup. */
	process_pidfile_set_state_init(&state);
	assert(process_pidfile_set_state_record(
		&state, PROCESS_PRESENCE_RUNNING, 0) == 0);
	assert(process_pidfile_set_state_record(
		&state, PROCESS_PRESENCE_UNKNOWN, EAGAIN) == 0);
	assert(process_pidfile_set_state_result(&state, &error) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(error == EAGAIN && errno == EAGAIN);

	/* Permanent uncertainty must dominate a retryable sibling. */
	process_pidfile_set_state_init(&state);
	assert(process_pidfile_set_state_record(
		&state, PROCESS_PRESENCE_UNKNOWN, EAGAIN) == 0);
	assert(process_pidfile_set_state_record(
		&state, PROCESS_PRESENCE_UNKNOWN, EACCES) == 0);
	assert(process_pidfile_set_state_result(&state, &error) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(error == EACCES && errno == EACCES);

	process_pidfile_set_state_init(&state);
	assert(process_pidfile_set_state_record(
		&state, PROCESS_PRESENCE_UNKNOWN, EACCES) == 0);
	assert(process_pidfile_set_state_record(
		&state, PROCESS_PRESENCE_UNKNOWN, EAGAIN) == 0);
	assert(process_pidfile_set_state_result(&state, &error) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(error == EACCES && errno == EACCES);

	process_pidfile_set_state_init(&state);
	assert(process_pidfile_set_state_record(
		&state, PROCESS_PRESENCE_UNKNOWN, 0) == 0);
	assert(process_pidfile_set_state_result(&state, &error) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(error == EIO && errno == EIO);

	process_pidfile_set_state_init(&state);
	assert(process_pidfile_set_state_record(
		&state, (enum process_presence)99, 0) == 0);
	assert(process_pidfile_set_state_result(&state, &error) ==
	       PROCESS_PRESENCE_UNKNOWN);
	assert(error == EIO && errno == EIO);
}

static void
test_process_inventory_reads_one_pid(const char *argv0)
{
	const char *process_name;
	const char *slash;
	struct process_identity identity;
	int identity_error = -1;
	enum process_presence state;

	assert(argv0 != NULL && *argv0 != 0);
	slash = strrchr(argv0, '/');
	process_name = slash ? slash + 1 : argv0;
	assert(*process_name != 0);

	state = process_inventory_read_pid(process_name, getpid(), &identity,
					   &identity_error);
	assert(state == PROCESS_PRESENCE_RUNNING);
	assert(identity_error == 0);
	assert(identity.pid == getpid() && identity.start_time != 0);

	identity_error = 0;
	errno = 0;
	state = process_inventory_read_pid(process_name, (pid_t)1, &identity,
					   &identity_error);
	assert(state == PROCESS_PRESENCE_UNKNOWN);
	assert(identity_error == EINVAL && errno == EINVAL);
}

int main(int argc, char **argv)
{
	assert(argc > 0 && argv != NULL && argv[0] != NULL);
	test_process_inventory_reads_one_pid(argv[0]);
	test_process_pidfile_reject_trailing_data_policy();
	test_process_pidfile_fd_path_identity_policy();
	test_process_pidfile_fd_path_rejects_real_replacement();
	test_process_pidfile_stale_snapshot_result();
	test_process_pidfile_path_revalidation();
	test_process_pidfile_missing_snapshot_revalidation();
	test_process_pidfile_missing_file_requires_inventory(argv[0]);
	test_process_pidfile_argv2_scopes_interface_identity();
	test_process_pidfile_identity_set(argv[0]);
	test_process_pidfile_argv2_identity_set();
	test_process_pidfile_pid_reuse_generation_change_is_unknown(argv[0]);
	test_process_pidfile_pid_reuse_after_snapshot_is_unknown(argv[0]);
	test_process_pidfile_batch_recheck_rejects_untracked_generation(argv[0]);
	test_process_pidfile_batch_recheck_allows_authorized_sibling(argv[0]);
	test_process_pidfile_batch_missing_authority_uses_shared_recheck(argv[0]);
	test_process_pidfile_pid_reuse_during_identity_validation_is_unknown(argv[0]);
	test_process_pidfile_set_publication_after_snapshot(argv[0]);
	test_process_pidfile_set_daemon_appears_before_pidfile_publication(
		argv[0]);
	test_process_pidfile_signal_reused_generation_returns_eagain(argv[0]);
	test_process_pidfile_signal_missing_target_revalidation();
	test_process_pidfile_signal_dispatch_result_errno();
	test_process_pidfile_signal_recheck_errno_policy();
	test_process_pidfile_identity_signal_rejects_invalid_generation();
	test_process_pidfile_signal_dispatch_preserves_target_type();
	test_process_pidfile_set_state_policy();
	test_process_io_open_retry_policy();
	test_process_io_retry_policy();
	expect_valid("2 1", 3, (pid_t)2, 1ULL);
	expect_valid("2 18446744073709551615", 22, (pid_t)2, ULLONG_MAX);
	expect_valid("00042 98765\n", 12, (pid_t)42, 98765ULL);
	expect_invalid("", 0);
	expect_invalid("2", 1);
	expect_invalid("1 2", 3);
	expect_invalid("0 2", 3);
	expect_invalid("2 0", 3);
	expect_invalid(" 2 3", 4);
	expect_invalid("2  3", 4);
	expect_invalid("2 3 ", 4);
	expect_invalid("2 3\nX", 5);
	expect_invalid("+2 3", 4);
	expect_invalid("2 +3", 4);
	expect_invalid("2147483648 3", 12);
	expect_invalid("2 18446744073709551616", 22);
	expect_invalid("1234567890123456789012345678901234567890123456789012345678901234", 64);
	expect_valid_link("321\nppp12\n98765\n", 16, (pid_t)321, 98765ULL);
	expect_valid_link("321\n\n98765\n", 11, (pid_t)321, 98765ULL);
	expect_invalid_link("321\nppp12\n", 10);
	expect_invalid_link("321\neth0\n98765\n", 15);
	expect_invalid_link("321\npppA\n98765\n", 15);
	expect_invalid_link("321\nppp12\n0\n", 12);
	expect_invalid_link("321\nppp12\n98765\nextra\n", 22);
	expect_invalid_link("1\nppp12\n98765\n", 14);
	puts("process PID-file record regression: PASS");
	return 0;
}
