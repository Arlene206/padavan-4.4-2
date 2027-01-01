#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "zcip_shutdown_policy.h"

static volatile sig_atomic_t supervisor_stop_requested;
static volatile sig_atomic_t supervisor_wakeup_fd = -1;

static int write_byte(int fd, char value)
{
	ssize_t written;

	do {
		written = write(fd, &value, 1);
	} while (written < 0 && errno == EINTR);
	return written == 1 ? 0 : -1;
}

static int read_byte(int fd, char *value)
{
	ssize_t received;

	do {
		received = read(fd, value, 1);
	} while (received < 0 && errno == EINTR);
	return received == 1 ? 0 : -1;
}

static void supervisor_sigterm_handler(int signal_number)
{
	int saved_errno = errno;
	int wakeup_fd = (int)supervisor_wakeup_fd;
	char wakeup = 'W';

	zcip_shutdown_record_signal(&supervisor_stop_requested, signal_number);
	if (zcip_shutdown_is_requested(supervisor_stop_requested) &&
	    wakeup_fd >= 0)
		(void)write(wakeup_fd, &wakeup, 1);
	errno = saved_errno;
}

static void supervisor_process(int gate_pipe[2], int event_pipe[2],
			       int wakeup_pipe[2])
{
	struct sigaction action;
	struct pollfd poll_fd;
	pid_t callback_pid;
	int poll_status, wait_status, callback_status;
	char byte;

	close(gate_pipe[1]);
	close(event_pipe[0]);
	supervisor_stop_requested = 0;
	supervisor_wakeup_fd = wakeup_pipe[1];

	memset(&action, 0, sizeof(action));
	action.sa_handler = supervisor_sigterm_handler;
	if (sigemptyset(&action.sa_mask) != 0 ||
	    sigaction(SIGTERM, &action, NULL) != 0)
		_exit(10);

	callback_pid = fork();
	if (callback_pid < 0)
		_exit(11);
	if (callback_pid == 0) {
		close(wakeup_pipe[0]);
		close(wakeup_pipe[1]);
		if (read_byte(gate_pipe[0], &byte) != 0)
			_exit(12);
		close(gate_pipe[0]);
		if (write_byte(event_pipe[1], 'C') != 0)
			_exit(13);
		_exit(0);
	}

	close(gate_pipe[0]);
	poll_fd.fd = wakeup_pipe[0];
	poll_fd.events = POLLIN;
	poll_fd.revents = 0;
	if (write_byte(event_pipe[1], 'S') != 0)
		_exit(14);
	do {
		poll_status = poll(&poll_fd, 1, -1);
	} while (poll_status < 0 && errno == EINTR &&
		 !zcip_shutdown_is_requested(supervisor_stop_requested));
	if (!zcip_shutdown_is_requested(supervisor_stop_requested) ||
	    (poll_status < 0 && errno != EINTR) ||
	    (poll_status > 0 && !(poll_fd.revents & POLLIN)))
		_exit(15);
	if (read_byte(wakeup_pipe[0], &byte) != 0 || byte != 'W')
		_exit(16);

	/* SIGTERM stops the monitor, not its in-flight callback child. */
	do {
		wait_status = waitpid(callback_pid, &callback_status, 0);
	} while (wait_status < 0 && errno == EINTR);
	if (wait_status != callback_pid ||
	    !WIFEXITED(callback_status) || WEXITSTATUS(callback_status) != 0)
		_exit(17);
	if (!zcip_shutdown_is_requested(supervisor_stop_requested))
		_exit(18);
	if (write_byte(event_pipe[1], 'D') != 0)
		_exit(19);
	_exit(0);
}

static int test_signal_latch(void)
{
	volatile sig_atomic_t requested = 0;

	zcip_shutdown_record_signal(&requested, SIGUSR1);
	if (zcip_shutdown_is_requested(requested))
		return -1;
	zcip_shutdown_record_signal(&requested, SIGTERM);
	if (!zcip_shutdown_is_requested(requested))
		return -1;
	zcip_shutdown_record_signal(&requested, SIGTERM);
	return zcip_shutdown_is_requested(requested) ? 0 : -1;
}

int main(void)
{
	int gate_pipe[2], event_pipe[2], wakeup_pipe[2];
	int flags, status, wait_status;
	pid_t supervisor_pid;
	char event;

	if (test_signal_latch() != 0)
		return 1;
	if (pipe(gate_pipe) != 0 || pipe(event_pipe) != 0 ||
	    pipe(wakeup_pipe) != 0)
		return 2;
	flags = fcntl(wakeup_pipe[1], F_GETFL);
	if (flags < 0 || fcntl(wakeup_pipe[1], F_SETFL,
			       flags | O_NONBLOCK) != 0)
		return 3;

	supervisor_pid = fork();
	if (supervisor_pid < 0)
		return 4;
	if (supervisor_pid == 0)
		supervisor_process(gate_pipe, event_pipe, wakeup_pipe);

	close(gate_pipe[0]);
	close(event_pipe[1]);
	close(wakeup_pipe[0]);
	close(wakeup_pipe[1]);
	alarm(8);
	if (read_byte(event_pipe[0], &event) != 0 || event != 'S')
		goto failed;
	if (kill(supervisor_pid, SIGTERM) != 0)
		goto failed;
	if (write_byte(gate_pipe[1], 'R') != 0)
		goto failed;
	if (read_byte(event_pipe[0], &event) != 0 || event != 'C')
		goto failed;
	if (read_byte(event_pipe[0], &event) != 0 || event != 'D')
		goto failed;
	do {
		wait_status = waitpid(supervisor_pid, &status, 0);
	} while (wait_status < 0 && errno == EINTR);
	alarm(0);
	close(gate_pipe[1]);
	close(event_pipe[0]);
	if (wait_status != supervisor_pid ||
	    !WIFEXITED(status) || WEXITSTATUS(status) != 0)
		return 5;
	return 0;

failed:
	alarm(0);
	close(gate_pipe[1]);
	close(event_pipe[0]);
	(void)kill(supervisor_pid, SIGTERM);
	do {
		wait_status = waitpid(supervisor_pid, &status, 0);
	} while (wait_status < 0 && errno == EINTR);
	return 6;
}
