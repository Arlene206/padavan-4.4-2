#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#include "../nvram_transaction_lock.h"

static int
read_byte_timeout(int fd, char *value, unsigned int milliseconds)
{
	fd_set readfds;
	struct timeval timeout;
	int result;

	FD_ZERO(&readfds);
	FD_SET(fd, &readfds);
	timeout.tv_sec = milliseconds / 1000;
	timeout.tv_usec = (milliseconds % 1000) * 1000;
	result = select(fd + 1, &readfds, NULL, NULL, &timeout);
	if (result <= 0)
		return result;
	return (read(fd, value, 1) == 1) ? 1 : -1;
}

struct fake_flock_context {
	unsigned int interruptions_remaining;
	unsigned int calls;
	int succeed_after_interruptions;
};

static int
fake_flock(int fd, int operation, void *opaque)
{
	struct fake_flock_context *context =
		(struct fake_flock_context *)opaque;

	(void)fd;
	(void)operation;
	context->calls++;
	if (context->interruptions_remaining > 0) {
		context->interruptions_remaining--;
		errno = EINTR;
		return -1;
	}
	if (context->succeed_after_interruptions)
		return 0;
	errno = EWOULDBLOCK;
	return -1;
}

static int
lock_flock_interrupt_retry_test(void)
{
	struct fake_flock_context context;
	int result;

	memset(&context, 0, sizeof(context));
	context.interruptions_remaining = 3;
	context.succeed_after_interruptions = 1;
	result = nvram_transaction_lock_flock_with(7, LOCK_EX | LOCK_NB,
						    fake_flock, &context);
	if (result != 0 || context.calls != 4)
		return 0;

	memset(&context, 0, sizeof(context));
	context.interruptions_remaining = 2;
	context.succeed_after_interruptions = 1;
	result = nvram_transaction_lock_flock_with(7, LOCK_UN,
						    fake_flock, &context);
	if (result != 0 || context.calls != 3)
		return 0;

	memset(&context, 0, sizeof(context));
	context.interruptions_remaining =
		NVRAM_TRANSACTION_LOCK_MAX_INTERRUPTS + 1U;
	errno = 0;
	result = nvram_transaction_lock_flock_with(7, LOCK_EX | LOCK_NB,
						    fake_flock, &context);
	return result < 0 && errno == EINTR &&
		context.calls == NVRAM_TRANSACTION_LOCK_MAX_INTERRUPTS + 1U;
}

static volatile sig_atomic_t lock_wait_signal_count;

static void
lock_wait_signal_handler(int signal_number)
{
	(void)signal_number;
	++lock_wait_signal_count;
}

static void
pause_milliseconds(unsigned int milliseconds)
{
	struct timeval timeout;

	timeout.tv_sec = milliseconds / 1000;
	timeout.tv_usec = (milliseconds % 1000) * 1000;
	(void)select(0, NULL, NULL, NULL, &timeout);
}

/* A persistent signal storm must not make lock waiting unbounded. */
static int
lock_wait_interrupt_budget_test(void)
{
	struct sigaction action, previous_action;
	struct itimerval timer, previous_timer, disabled_timer;
	int result, saved_errno;

	memset(&action, 0, sizeof(action));
	action.sa_handler = lock_wait_signal_handler;
	sigemptyset(&action.sa_mask);
	if (sigaction(SIGALRM, &action, &previous_action) != 0)
		return 0;
	lock_wait_signal_count = 0;
	memset(&timer, 0, sizeof(timer));
	timer.it_value.tv_usec = 20000;
	timer.it_interval.tv_usec = 20000;
	if (setitimer(ITIMER_REAL, &timer, &previous_timer) != 0) {
		(void)sigaction(SIGALRM, &previous_action, NULL);
		return 0;
	}

	errno = 0;
	result = nvram_transaction_lock_wait_interval(1);
	saved_errno = errno;
	memset(&disabled_timer, 0, sizeof(disabled_timer));
	(void)setitimer(ITIMER_REAL, &disabled_timer, NULL);
	(void)sigaction(SIGALRM, &previous_action, NULL);
	(void)setitimer(ITIMER_REAL, &previous_timer, NULL);

	return result < 0 && saved_errno == EINTR &&
		lock_wait_signal_count >= (sig_atomic_t)
			(NVRAM_TRANSACTION_LOCK_MAX_INTERRUPTS + 1U);
}

/* Signals must not consume the bounded wait budget before the lock is free. */
static int
interrupted_lock_wait_test(const char *path)
{
	int pipefd[2], lock_fd, status, child_lock;
	pid_t child;
	char ready = 'R', result = '\0';
	struct sigaction action, previous_action;
	struct itimerval timer, previous_timer, disabled_timer;

	lock_fd = nvram_transaction_lock_acquire_path(path, 1, 1);
	if (lock_fd < 0)
		return 0;
	if (pipe(pipefd) != 0) {
		nvram_transaction_lock_release(lock_fd);
		return 0;
	}
	child = fork();
	if (child < 0) {
		close(pipefd[0]);
		close(pipefd[1]);
		nvram_transaction_lock_release(lock_fd);
		return 0;
	}
	if (child == 0) {
		close(pipefd[0]);
		(void)close(lock_fd); /* Drop the parent's inherited lock description. */
		memset(&action, 0, sizeof(action));
		action.sa_handler = lock_wait_signal_handler;
		sigemptyset(&action.sa_mask);
		if (sigaction(SIGALRM, &action, &previous_action) != 0)
			_exit(2);
		lock_wait_signal_count = 0;
		memset(&timer, 0, sizeof(timer));
		timer.it_value.tv_usec = 100000;
		timer.it_interval.tv_usec = 200000;
		if (setitimer(ITIMER_REAL, &timer, &previous_timer) != 0)
			_exit(3);
		if (write(pipefd[1], &ready, 1) != 1)
			_exit(4);

		child_lock = nvram_transaction_lock_acquire_path(path, 1, 1);
		memset(&disabled_timer, 0, sizeof(disabled_timer));
		(void)setitimer(ITIMER_REAL, &disabled_timer, NULL);
		(void)sigaction(SIGALRM, &previous_action, NULL);
		(void)setitimer(ITIMER_REAL, &previous_timer, NULL);
		result = (child_lock >= 0 && lock_wait_signal_count >= 3) ? 'A' : 'F';
		(void)write(pipefd[1], &result, 1);
		if (child_lock >= 0)
			(void)nvram_transaction_lock_release(child_lock);
		close(pipefd[1]);
		_exit(result == 'A' ? 0 : 1);
	}

	close(pipefd[1]);
	if (read_byte_timeout(pipefd[0], &ready, 2000) != 1 || ready != 'R') {
		(void)kill(child, SIGKILL);
		(void)nvram_transaction_lock_release(lock_fd);
		(void)waitpid(child, NULL, 0);
		close(pipefd[0]);
		return 0;
	}
	pause_milliseconds(400);
	if (nvram_transaction_lock_release(lock_fd) != 0) {
		(void)kill(child, SIGKILL);
		(void)waitpid(child, NULL, 0);
		close(pipefd[0]);
		return 0;
	}
	if (read_byte_timeout(pipefd[0], &result, 3000) != 1) {
		(void)kill(child, SIGKILL);
		(void)waitpid(child, NULL, 0);
		close(pipefd[0]);
		return 0;
	}
	close(pipefd[0]);
	if (waitpid(child, &status, 0) != child)
		return 0;
	return WIFEXITED(status) && WEXITSTATUS(status) == 0 && result == 'A';
}

static int
cross_process_exclusion_test(const char *path)
{
	int pipefd[2], lock_fd, status;
	pid_t child;
	char signal = '\0';

	lock_fd = nvram_transaction_lock_acquire_path(path, 1, 1);
	if (lock_fd < 0)
		return 0;
	if (pipe(pipefd) != 0) {
		nvram_transaction_lock_release(lock_fd);
		return 0;
	}
	child = fork();
	if (child < 0) {
		close(pipefd[0]); close(pipefd[1]);
		nvram_transaction_lock_release(lock_fd);
		return 0;
	}
	if (child == 0) {
		int child_lock;
		close(pipefd[0]);
		(void)close(lock_fd); /* Drop the inherited open-file description. */
		child_lock = nvram_transaction_lock_acquire_path(path, 1, 2);
		signal = (child_lock < 0) ? 'F' : 'A';
		(void)write(pipefd[1], &signal, 1);
		if (child_lock >= 0)
			(void)nvram_transaction_lock_release(child_lock);
		close(pipefd[1]);
		_exit(child_lock < 0 ? 1 : 0);
	}

	close(pipefd[1]);
	status = read_byte_timeout(pipefd[0], &signal, 200);
	if (status != 0 || nvram_transaction_lock_release(lock_fd) != 0) {
		(void)kill(child, SIGKILL);
		(void)waitpid(child, NULL, 0);
		close(pipefd[0]);
		return 0;
	}
	(void)read_byte_timeout(pipefd[0], &signal, 3000);
	close(pipefd[0]);
	if (waitpid(child, &status, 0) != child)
		return 0;
	return status == 0 && signal == 'A';
}

static int
process_exit_release_test(const char *path)
{
	int pipefd[2], status, lock_fd;
	pid_t child;
	char signal = '\0';

	if (pipe(pipefd) != 0)
		return 0;
	child = fork();
	if (child < 0) {
		close(pipefd[0]); close(pipefd[1]);
		return 0;
	}
	if (child == 0) {
		int child_lock;
		close(pipefd[0]);
		child_lock = nvram_transaction_lock_acquire_path(path, 1, 1);
		if (child_lock < 0)
			_exit(2);
		signal = 'H';
		(void)write(pipefd[1], &signal, 1);
		close(pipefd[1]);
		_exit(0); /* The kernel releases flock when the process exits. */
	}
	close(pipefd[1]);
	(void)read_byte_timeout(pipefd[0], &signal, 3000);
	close(pipefd[0]);
	if (waitpid(child, &status, 0) != child || status != 0 || signal != 'H')
		return 0;
	lock_fd = nvram_transaction_lock_acquire_path(path, 1, 0);
	if (lock_fd < 0)
		return 0;
	return nvram_transaction_lock_release(lock_fd) == 0;
}


static int
lock_release_status_test(void)
{
	int result_errno = 0;

	/* Unlock is the primary release operation; close must not mask it. */
	if (nvram_transaction_lock_release_status(-1, EIO, -1, EBADF,
						  &result_errno) != -1 ||
	    result_errno != EIO)
		return 0;
	if (nvram_transaction_lock_release_status(0, 0, -1, ENOSPC,
						  &result_errno) != -1 ||
	    result_errno != ENOSPC)
		return 0;
	if (nvram_transaction_lock_release_status(-1, 0, 0, 0,
						  &result_errno) != -1 ||
	    result_errno != EIO)
		return 0;
	if (nvram_transaction_lock_release_status(0, 0, 0, 0,
						  &result_errno) != 0 ||
	    result_errno != 0)
		return 0;
	errno = 0;
	if (nvram_transaction_lock_release_status(0, 0, 0, 0, NULL) != -1 ||
	    errno != EINVAL)
		return 0;
	return 1;
}

static int
lock_finish_status_test(void)
{
	int result_errno = 0;
	int result;

	/* Successful read/write status cannot hide a failed unlock. */
	result = nvram_transaction_lock_finish_status(1, 0, -1, EBUSY,
						      &result_errno);
	if (result != -1 || result_errno != EBUSY)
		return 0;
	/* Positive API results (including GETALL byte counts) are successes too. */
	result = nvram_transaction_lock_finish_status(64, 0, -1, 0,
						      &result_errno);
	if (result != -1 || result_errno != EIO)
		return 0;
	/* A primary operation error remains authoritative over release failure. */
	result = nvram_transaction_lock_finish_status(-1, EFAULT, -1, EBUSY,
						      &result_errno);
	if (result != -1 || result_errno != EFAULT)
		return 0;
	/* Never return a negative operation result with errno == 0. */
	result = nvram_transaction_lock_finish_status(-1, 0, 0, 0,
						      &result_errno);
	if (result != -1 || result_errno != EIO)
		return 0;
	result = nvram_transaction_lock_finish_status(7, ENOSPC, 0, 0,
						      &result_errno);
	if (result != 7 || result_errno != ENOSPC)
		return 0;
	errno = 0;
	if (nvram_transaction_lock_finish_status(0, 0, 0, 0, NULL) != -1 ||
	    errno != EINVAL)
		return 0;
	return 1;
}

static int
invalid_descriptor_release_errno_test(void)
{
	int fd, result;

	fd = open("/dev/null", O_RDONLY);
	if (fd < 0)
		return 0;
	if (close(fd) != 0)
		return 0;
	errno = 0;
	result = nvram_transaction_lock_release(fd);
	return result < 0 && errno == EBADF;
}

int
main(void)
{
	char directory[] = "/tmp/nvram-lock-test.XXXXXX";
	char path[256], symlink_path[256], hardlink_path[256];
	struct stat st;
	int lock_fd, result;

	if (!mkdtemp(directory)) {
		perror("mkdtemp");
		return 1;
	}
	snprintf(path, sizeof(path), "%s/lock", directory);
	snprintf(symlink_path, sizeof(symlink_path), "%s/symlink", directory);
	snprintf(hardlink_path, sizeof(hardlink_path), "%s/hardlink", directory);

	lock_fd = nvram_transaction_lock_acquire_path(path, 1, 1);
	if (lock_fd < 0 || fstat(lock_fd, &st) != 0 ||
	    !S_ISREG(st.st_mode) || st.st_nlink != 1 ||
	    (st.st_mode & 07777) != NVRAM_TRANSACTION_LOCK_MODE) {
		fprintf(stderr, "FAIL: secure lock inode creation/permissions\n");
		return 1;
	}
	errno = 0;
	result = nvram_transaction_lock_acquire_path(path, 1, 0);
	if (result >= 0 || errno != EBUSY) {
		fprintf(stderr, "FAIL: bounded exclusive lock contention\n");
		return 1;
	}
	if (nvram_transaction_lock_release(lock_fd) != 0) {
		fprintf(stderr, "FAIL: lock release\n");
		return 1;
	}
	if (!lock_release_status_test() || !invalid_descriptor_release_errno_test()) {
		fprintf(stderr, "FAIL: unlock/close errno precedence\n");
		return 1;
	}
	puts("NVRAM unlock/close errno precedence regression: PASS");
	if (!lock_finish_status_test()) {
		fprintf(stderr, "FAIL: successful operation with lock-release failure\n");
		return 1;
	}
	puts("NVRAM business-success lock-release failure propagation regression: PASS");

	if (symlink(path, symlink_path) != 0) {
		perror("symlink");
		return 1;
	}
	errno = 0;
	result = nvram_transaction_lock_acquire_path(symlink_path, 1, 0);
	if (result >= 0 || (errno != ELOOP && errno != EPERM)) {
		fprintf(stderr, "FAIL: symlink lock path rejection\n");
		return 1;
	}
	unlink(symlink_path);

	if (link(path, hardlink_path) != 0) {
		perror("link");
		return 1;
	}
	errno = 0;
	result = nvram_transaction_lock_acquire_path(hardlink_path, 1, 0);
	if (result >= 0 || errno != EPERM) {
		fprintf(stderr, "FAIL: hard-linked lock inode rejection\n");
		return 1;
	}
	unlink(hardlink_path);

	if (!lock_flock_interrupt_retry_test()) {
		fprintf(stderr, "FAIL: NVRAM flock/unlock EINTR retry budget\n");
		return 1;
	}
	puts("NVRAM flock/unlock EINTR retry success and exhaustion budget: PASS");
	if (!lock_wait_interrupt_budget_test()) {
		fprintf(stderr, "FAIL: NVRAM lock wait interruption budget is not bounded\n");
		return 1;
	}
	puts("NVRAM shared-userland lock wait interruption budget: PASS");
	if (!interrupted_lock_wait_test(path)) {
		fprintf(stderr, "FAIL: signal interruptions shortened the bounded lock wait\n");
		return 1;
	}
	puts("NVRAM shared-userland lock wait preserves its interval across EINTR: PASS");
	if (!cross_process_exclusion_test(path)) {
		fprintf(stderr, "FAIL: cross-process exclusive lock ordering\n");
		return 1;
	}
	if (!process_exit_release_test(path)) {
		fprintf(stderr, "FAIL: process-exit lock release\n");
		return 1;
	}

	unlink(path);
	rmdir(directory);
	puts("NVRAM shared-userland transaction lock inode, contention, symlink, hardlink, EINTR deadline, cross-process and crash-release regression: PASS");
	return 0;
}
