#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
static ssize_t vpn_client_control_fifo_test_write(
	int fd, const void *buffer, size_t length);
static int vpn_client_control_fifo_test_nanosleep(
	const struct timespec *requested, struct timespec *remaining);
#define write vpn_client_control_fifo_test_write
#define nanosleep vpn_client_control_fifo_test_nanosleep
static int vpn_client_control_fifo_test_sigtimedwait(
	const sigset_t *set, siginfo_t *info, const struct timespec *timeout);
#define sigtimedwait vpn_client_control_fifo_test_sigtimedwait
#include "vpn_client_control_fifo.h"
#undef sigtimedwait
#undef nanosleep
#undef write
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAIL %s:%d: %s errno=%d\n",__FILE__,__LINE__,#x,errno); return -1; } } while (0)

static unsigned int write_eintr_remaining;
static unsigned int write_call_count;
static unsigned int nanosleep_eintr_remaining;
static unsigned int nanosleep_call_count;
static unsigned int sigtimedwait_eintr_remaining;
static unsigned int sigtimedwait_call_count;

static ssize_t
vpn_client_control_fifo_test_write(int fd, const void *buffer, size_t length)
{
	write_call_count++;
	if (write_eintr_remaining > 0U) {
		write_eintr_remaining--;
		errno = EINTR;
		return -1;
	}
	return write(fd, buffer, length);
}

static int
vpn_client_control_fifo_test_sigtimedwait(
	const sigset_t *set, siginfo_t *info, const struct timespec *timeout)
{
	sigtimedwait_call_count++;
	if (sigtimedwait_eintr_remaining > 0U) {
		sigtimedwait_eintr_remaining--;
		errno = EINTR;
		return -1;
	}
	return sigtimedwait(set, info, timeout);
}

static int
vpn_client_control_fifo_test_nanosleep(
	const struct timespec *requested, struct timespec *remaining)
{
	nanosleep_call_count++;
	if (nanosleep_eintr_remaining > 0U) {
		nanosleep_eintr_remaining--;
		if (remaining)
			*remaining = *requested;
		errno = EINTR;
		return -1;
	}
	return nanosleep(requested, remaining);
}


static int
path_join(char *out, size_t size, const char *dir, const char *name)
{
	int n = snprintf(out, size, "%s/%s", dir, name);
	return n >= 0 && (size_t)n < size ? 0 : -1;
}

static int
test_orphaned_fifo_open_is_nonblocking(const char *fifo)
{
	pid_t child;
	int status;
	child = fork();
	CHECK(child >= 0);
	if (child == 0) {
		int fd;
		alarm(2);
		fd = vpn_client_control_fifo_open_writer(fifo);
		if (fd >= 0) { close(fd); _exit(1); }
		_exit(errno == ENXIO ? 0 : 2);
	}
	CHECK(waitpid(child, &status, 0) == child);
	CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	CHECK(vpn_client_control_fifo_open_writer_wait(fifo, 3U, 1000U) < 0);
	CHECK(errno == ENXIO);
	return 0;
}


static int
test_acknowledged_response(const char *fifo, const char *dir, int send_response)
{
	pid_t child;
	int status, request_sent;
	char response_template[256], response[128];
	char command[] = "a VPNC pppoptfile=/tmp/ppp/options.vpnc;autodial=no";
	CHECK(path_join(response_template, sizeof(response_template),
			dir, "reply.XXXXXX") == 0);
	child = fork();
	CHECK(child >= 0);
	if (child == 0) {
		char request[PIPE_BUF + 1U];
		char *path_end;
		size_t used = 0;
		ssize_t count;
		int read_fd;
		FILE *reply;

		alarm(3);
		read_fd = open(fifo, O_RDONLY);
		if (read_fd < 0)
			_exit(2);
		while (used < sizeof(request) - 1U) {
			count = read(read_fd, request + used,
				     sizeof(request) - 1U - used);
			if (count < 0 && errno == EINTR)
				continue;
			if (count <= 0)
				break;
			used += (size_t)count;
		}
		close(read_fd);
		request[used] = '\0';
		if (request[0] != '@')
			_exit(3);
		path_end = strchr(request, ' ');
		if (!path_end || strcmp(path_end + 1, command) != 0)
			_exit(4);
		*path_end = '\0';
		if (send_response) {
			reply = fopen(request + 1, "w");
			if (!reply)
				_exit(5);
			fputs("00 OK\n", reply);
			if (fclose(reply) != 0)
				_exit(6);
		}
		_exit(0);
	}
	if (send_response) {
		CHECK(vpn_client_control_fifo_request_file_response(
			fifo, response_template, command, response, sizeof(response),
			30U, 10000U, 30U, 1000U, &request_sent) == 0);
		CHECK(request_sent == 1);
		CHECK(strcmp(response, "00 OK\n") == 0);
	} else {
		CHECK(vpn_client_control_fifo_request_file_response(
			fifo, response_template, command, response, sizeof(response),
			30U, 10000U, 2U, 1000U, &request_sent) < 0);
		CHECK(errno == ETIMEDOUT);
		CHECK(request_sent == 1);
	}
	CHECK(access(response_template, F_OK) < 0 && errno == ENOENT);
	CHECK(waitpid(child, &status, 0) == child);
	CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	return 0;
}

static int
test_request_not_sent_before_fifo_open(const char *dir)
{
	char response_template[256], response[64];
	int request_sent = 1;

	CHECK(path_join(response_template, sizeof(response_template),
			dir, "not-sent-XXXXXX") == 0);
	CHECK(vpn_client_control_fifo_request_file_response(
		"/missing/control/fifo", response_template, "c VPNC",
		response, sizeof(response), 1U, 0U, 1U, 0U,
		&request_sent) < 0);
	CHECK(errno == ENOENT);
	CHECK(request_sent == 0);
	CHECK(access(response_template, F_OK) < 0 && errno == ENOENT);
	return 0;
}


static int
test_untrusted_response_parent_is_rejected(const char *fifo, const char *dir)
{
	char response_template[256];
	char response[64];
	int request_sent = 1;

	CHECK(path_join(response_template, sizeof(response_template),
			dir, "untrusted-XXXXXX") == 0);
	CHECK(chmod(dir, 0777) == 0);
	errno = 0;
	CHECK(vpn_client_control_fifo_request_file_response(
		fifo, response_template, "c VPNC", response, sizeof(response),
		1U, 0U, 1U, 0U, &request_sent) < 0);
	CHECK(errno == EPERM);
	CHECK(request_sent == 0);
	CHECK(access(response_template, F_OK) < 0 && errno == ENOENT);
	CHECK(chmod(dir, 0700) == 0);
	return 0;
}

static int
test_delayed_reader_startup(const char *fifo)
{
	pid_t child;
	int fd, status;
	char buf[16];
	ssize_t n;
	child = fork();
	CHECK(child >= 0);
	if (child == 0) {
		int rd;
		usleep(50000);
		rd = open(fifo, O_RDONLY);
		if (rd < 0) _exit(2);
		n = read(rd, buf, sizeof(buf));
		close(rd);
		_exit(n == 6 && memcmp(buf, "c VPNC", 6) == 0 ? 0 : 3);
	}
	fd = vpn_client_control_fifo_open_writer_wait(fifo, 30U, 10000U);
	CHECK(fd >= 0);
	CHECK(vpn_client_control_fifo_write_fd(fd, "c VPNC", 6U) == 0);
	CHECK(close(fd) == 0);
	CHECK(waitpid(child, &status, 0) == child);
	CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	return 0;
}

static int
test_fifo_metadata_policy(const char *fifo)
{
	struct stat st, candidate;
	int reader_fd, writer_fd;

	CHECK(stat(fifo, &st) == 0);
	CHECK(vpn_client_control_fifo_stat_status(&st, geteuid()) == 0);

	candidate = st;
	candidate.st_uid = (uid_t)(st.st_uid + 1U);
	CHECK(vpn_client_control_fifo_stat_status(&candidate, geteuid()) == EPERM);

	candidate = st;
	candidate.st_mode = (candidate.st_mode & S_IFMT) | 0660;
	CHECK(vpn_client_control_fifo_stat_status(&candidate, geteuid()) == EPERM);

	candidate = st;
	candidate.st_nlink = 2;
	CHECK(vpn_client_control_fifo_stat_status(&candidate, geteuid()) == EPERM);

	candidate = st;
	candidate.st_mode = S_IFREG | 0600;
	CHECK(vpn_client_control_fifo_stat_status(&candidate, geteuid()) == EINVAL);
	CHECK(vpn_client_control_fifo_stat_status(NULL, geteuid()) == EINVAL);

	/* Exercise the actual open/fstat path against a permissive replacement. */
	reader_fd = open(fifo, O_RDONLY | O_NONBLOCK);
	CHECK(reader_fd >= 0);
	CHECK(chmod(fifo, 0660) == 0);
	errno = 0;
	writer_fd = vpn_client_control_fifo_open_writer(fifo);
	CHECK(writer_fd < 0 && errno == EPERM);
	CHECK(chmod(fifo, 0600) == 0);
	CHECK(close(reader_fd) == 0);
	return 0;
}

static int
test_fifo_type_and_symlink(const char *fifo, const char *link,
			   const char *regular)
{
	int fd;
	CHECK(symlink(fifo, link) == 0);
	fd = vpn_client_control_fifo_open_writer(link);
	CHECK(fd < 0 && errno == ELOOP);
	fd = open(regular, O_WRONLY | O_CREAT | O_TRUNC, 0600);
	CHECK(fd >= 0 && close(fd) == 0);
	fd = vpn_client_control_fifo_open_writer(regular);
	CHECK(fd < 0 && errno == EINVAL);
	CHECK(vpn_client_control_fifo_open_writer(NULL) < 0 && errno == EINVAL);
	return 0;
}

static int
test_retryable_errors(void)
{
	CHECK(vpn_client_control_fifo_open_retryable_error(ENOENT));
	CHECK(vpn_client_control_fifo_open_retryable_error(ENXIO));
	CHECK(vpn_client_control_fifo_open_retryable_error(EINTR));
	CHECK(!vpn_client_control_fifo_open_retryable_error(EACCES));
	CHECK(!vpn_client_control_fifo_open_retryable_error(ELOOP));
	CHECK(!vpn_client_control_fifo_open_retryable_error(EPIPE));
	CHECK(vpn_client_control_fifo_open_writer_wait("/missing/control/fifo",
						       2U, 1000U) < 0);
	CHECK(errno == ENOENT);
	CHECK(vpn_client_control_fifo_open_writer_wait("/tmp", 0U, 0U) < 0);
	CHECK(errno == EINVAL);
	return 0;
}

static int
test_bounded_sleep_eintr_retries(void)
{
	nanosleep_eintr_remaining = 2U;
	nanosleep_call_count = 0;
	CHECK(vpn_client_control_fifo_open_writer_wait(
		"/missing/control/fifo", 2U, 0U) < 0);
	CHECK(errno == ENOENT);
	CHECK(nanosleep_call_count == 3U);

	nanosleep_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
	nanosleep_call_count = 0;
	errno = 0;
	CHECK(vpn_client_control_fifo_open_writer_wait(
		"/missing/control/fifo", 2U, 0U) < 0);
	CHECK(errno == EINTR);
	CHECK(nanosleep_call_count == RC_IO_MAX_EINTR_RETRIES + 1U);
	return 0;
}

static int
test_epipe_does_not_kill_process(void)
{
	struct sigaction old_action, action;
	sigset_t pending;
	int p[2], result;
	memset(&action, 0, sizeof(action));
	action.sa_handler = SIG_DFL;
	CHECK(sigemptyset(&action.sa_mask) == 0);
	CHECK(sigaction(SIGPIPE, &action, &old_action) == 0);
	CHECK(pipe(p) == 0 && close(p[0]) == 0);
	sigtimedwait_eintr_remaining = 2U;
	sigtimedwait_call_count = 0;
	result = vpn_client_control_fifo_write_fd(p[1], "d VPNC", 6U);
	CHECK(sigtimedwait_call_count == 3U);
	CHECK(result < 0 && errno == EPIPE);
	CHECK(sigpending(&pending) == 0 && sigismember(&pending, SIGPIPE) == 0);
	CHECK(close(p[1]) == 0);
	CHECK(sigaction(SIGPIPE, &old_action, NULL) == 0);
	return 0;
}

static int
test_preexisting_sigpipe_is_preserved(void)
{
	sigset_t set, old_set, pending;
	struct timespec zero;
	int p[2], result, saved_errno;
	CHECK(sigemptyset(&set) == 0 && sigaddset(&set, SIGPIPE) == 0);
	CHECK(sigprocmask(SIG_BLOCK, &set, &old_set) == 0);
	CHECK(raise(SIGPIPE) == 0);
	CHECK(sigpending(&pending) == 0 && sigismember(&pending, SIGPIPE) == 1);
	CHECK(pipe(p) == 0 && close(p[0]) == 0);
	result = vpn_client_control_fifo_write_fd(p[1], "d VPNC", 6U);
	saved_errno = errno;
	CHECK(result < 0 && saved_errno == EPIPE);
	CHECK(sigpending(&pending) == 0 && sigismember(&pending, SIGPIPE) == 1);
	zero.tv_sec = 0; zero.tv_nsec = 0;
	CHECK(sigtimedwait(&set, NULL, &zero) == SIGPIPE);
	CHECK(close(p[1]) == 0);
	CHECK(sigprocmask(SIG_SETMASK, &old_set, NULL) == 0);
	return 0;
}

static int
test_atomic_fifo_write_and_bounds(const char *fifo)
{
	int rd, wr;
	char buf[16], large[PIPE_BUF + 1];
	ssize_t n;
	rd = open(fifo, O_RDONLY | O_NONBLOCK);
	CHECK(rd >= 0);
	wr = vpn_client_control_fifo_open_writer_wait(fifo, 2U, 1000U);
	CHECK(wr >= 0);
	write_eintr_remaining = 3U;
	write_call_count = 0;
	CHECK(vpn_client_control_fifo_write_fd(wr, "d VPNC", 6U) == 0);
	CHECK(write_call_count == 4U);
	n = read(rd, buf, sizeof(buf));
	CHECK(n == 6 && memcmp(buf, "d VPNC", 6) == 0);
	write_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
	write_call_count = 0;
	errno = 0;
	CHECK(vpn_client_control_fifo_write_fd(wr, "x", 1U) < 0);
	CHECK(errno == EINTR);
	CHECK(write_call_count == RC_IO_MAX_EINTR_RETRIES + 1U);
	errno = 0;
	CHECK(read(rd, buf, sizeof(buf)) < 0);
	CHECK(errno == EAGAIN || errno == EWOULDBLOCK);
	CHECK(close(wr) == 0 && close(rd) == 0);
	CHECK(vpn_client_control_fifo_write_fd(-1, "x", 1U) < 0 && errno == EINVAL);
	CHECK(vpn_client_control_fifo_write_fd(1, NULL, 1U) < 0 && errno == EINVAL);
	CHECK(vpn_client_control_fifo_write_fd(1, "x", 0U) < 0 && errno == EINVAL);
	CHECK(vpn_client_control_fifo_write_fd(1, large, sizeof(large)) < 0 &&
	      errno == EMSGSIZE);
	return 0;
}

static int
test_sigpipe_drain_exhaustion_keeps_pending_signal_blocked(void)
{
	sigset_t original_mask, current_mask, pipe_set, pending;
	struct timespec zero;
	int p[2], result, saved_errno;
	CHECK(sigprocmask(SIG_SETMASK, NULL, &original_mask) == 0);
	CHECK(sigemptyset(&pipe_set) == 0 && sigaddset(&pipe_set, SIGPIPE) == 0);
	CHECK(pipe(p) == 0 && close(p[0]) == 0);
	sigtimedwait_eintr_remaining = RC_IO_MAX_EINTR_RETRIES + 1U;
	sigtimedwait_call_count = 0;
	errno = 0;
	result = vpn_client_control_fifo_write_fd(p[1], "x", 1U);
	saved_errno = errno;
	CHECK(result < 0 && saved_errno == EPIPE);
	CHECK(sigtimedwait_call_count == RC_IO_MAX_EINTR_RETRIES + 1U);
	CHECK(sigpending(&pending) == 0 && sigismember(&pending, SIGPIPE) == 1);
	CHECK(sigprocmask(SIG_SETMASK, NULL, &current_mask) == 0);
	CHECK(sigismember(&current_mask, SIGPIPE) == 1);

	/* Consume the deliberately retained signal before restoring test state. */
	zero.tv_sec = 0;
	zero.tv_nsec = 0;
	CHECK(sigtimedwait(&pipe_set, NULL, &zero) == SIGPIPE);
	CHECK(sigprocmask(SIG_SETMASK, &original_mask, NULL) == 0);
	CHECK(close(p[1]) == 0);
	return 0;
}

int
main(void)
{
	char dir[] = "/tmp/vpn-control.XXXXXX";
	char fifo[256], link[256], regular[256];
	CHECK(mkdtemp(dir) != NULL);
	CHECK(path_join(fifo,sizeof(fifo),dir,"control") == 0);
	CHECK(path_join(link,sizeof(link),dir,"link") == 0);
	CHECK(path_join(regular,sizeof(regular),dir,"regular") == 0);
	CHECK(mkfifo(fifo,0600) == 0);
	CHECK(test_fifo_metadata_policy(fifo) == 0);
	CHECK(test_orphaned_fifo_open_is_nonblocking(fifo) == 0);
	CHECK(test_delayed_reader_startup(fifo) == 0);
	CHECK(test_acknowledged_response(fifo, dir, 1) == 0);
	CHECK(test_untrusted_response_parent_is_rejected(fifo, dir) == 0);
	CHECK(test_acknowledged_response(fifo, dir, 0) == 0);
	CHECK(test_request_not_sent_before_fifo_open(dir) == 0);
	CHECK(test_atomic_fifo_write_and_bounds(fifo) == 0);
	CHECK(test_fifo_type_and_symlink(fifo,link,regular) == 0);
	CHECK(test_retryable_errors() == 0);
	CHECK(test_bounded_sleep_eintr_retries() == 0);
	CHECK(test_epipe_does_not_kill_process() == 0);
	CHECK(test_preexisting_sigpipe_is_preserved() == 0);
	CHECK(test_sigpipe_drain_exhaustion_keeps_pending_signal_blocked() == 0);
	CHECK(unlink(link) == 0 && unlink(regular) == 0 && unlink(fifo) == 0);
	CHECK(rmdir(dir) == 0);
	puts("VPN client control FIFO bounded-open, SIGPIPE and acknowledged-response regression: PASS");
	return 0;
}
