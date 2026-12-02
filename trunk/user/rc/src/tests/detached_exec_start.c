#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "detached_exec_start.h"

static int
wait_for_child(pid_t child, int expected_exit)
{
	int status;
	pid_t result;

	do {
		result = waitpid(child, &status, 0);
	} while (result < 0 && errno == EINTR);
	assert(result == child);
	assert(WIFEXITED(status));
	assert(WEXITSTATUS(status) == expected_exit);
	return 0;
}

static int
make_script(char path[], const char *contents, mode_t mode)
{
	int fd;
	int status = 0;
	size_t length = strlen(contents);
	size_t written = 0;
	ssize_t count;

	strcpy(path, "/tmp/rc-detached-exec-XXXXXX");
	fd = mkstemp(path);
	if (fd < 0)
		return -1;
	while (written < length) {
		count = write(fd, contents + written, length - written);
		if (count < 0 && errno == EINTR)
			continue;
		if (count <= 0) {
			status = errno ? errno : EIO;
			break;
		}
		written += (size_t)count;
	}
	if (status == 0 && fchmod(fd, mode) != 0)
		status = errno ? errno : EIO;
	if (close(fd) != 0 && status == 0)
		status = errno ? errno : EIO;
	if (status != 0) {
		unlink(path);
		errno = status;
		return -1;
	}
	return 0;
}

static int
test_exec_success_returns_while_worker_is_running(void)
{
	char *argv[] = { "/bin/sleep", "2", NULL };
	pid_t child = (pid_t)-1;

	assert(rc_detached_exec_start(argv, &child) == 0);
	assert(child > 0);
	assert(kill(child, 0) == 0);
	return wait_for_child(child, 0);
}

static int
test_missing_executable_reports_enoent(void)
{
	char *argv[] = { "/definitely/missing/rc-update-worker", "force", NULL };
	pid_t child = (pid_t)-1;

	errno = 0;
	assert(rc_detached_exec_start(argv, &child) == ENOENT);
	assert(errno == ENOENT);
	assert(child > 0);
	return wait_for_child(child, 127);
}

static int
test_non_executable_file_reports_eacces(void)
{
	char path[] = "/tmp/rc-detached-exec-XXXXXX";
	char *argv[2];
	pid_t child = (pid_t)-1;
	int fd;

	fd = mkstemp(path);
	assert(fd >= 0);
	assert(close(fd) == 0);
	assert(chmod(path, 0600) == 0);
	argv[0] = path;
	argv[1] = NULL;

	errno = 0;
	assert(rc_detached_exec_start(argv, &child) == EACCES);
	assert(errno == EACCES);
	assert(child > 0);
	assert(wait_for_child(child, 127) == 0);
	assert(unlink(path) == 0);
	return 0;
}

static int
test_missing_script_interpreter_reports_enoent(void)
{
	char path[] = "/tmp/rc-detached-exec-XXXXXX";
	char *argv[2];
	pid_t child = (pid_t)-1;

	assert(make_script(path, "#!/definitely/missing/rc-interpreter\nexit 0\n",
			   0700) == 0);
	argv[0] = path;
	argv[1] = NULL;

	errno = 0;
	assert(rc_detached_exec_start(argv, &child) == ENOENT);
	assert(errno == ENOENT);
	assert(child > 0);
	assert(wait_for_child(child, 127) == 0);
	assert(unlink(path) == 0);
	return 0;
}

static int
test_executable_script_without_shebang_uses_shell_fallback(void)
{
	char path[] = "/tmp/rc-detached-exec-XXXXXX";
	char marker[] = "/tmp/rc-detached-marker-XXXXXX";
	char contents[512];
	char *argv[2];
	int marker_fd;
	int length;
	pid_t child = (pid_t)-1;

	marker_fd = mkstemp(marker);
	assert(marker_fd >= 0);
	assert(close(marker_fd) == 0);
	assert(unlink(marker) == 0);

	length = snprintf(contents, sizeof(contents), ": > '%s'\n", marker);
	assert(length > 0 && (size_t)length < sizeof(contents));
	assert(make_script(path, contents, 0700) == 0);
	argv[0] = path;
	argv[1] = NULL;

	assert(rc_detached_exec_start(argv, &child) == 0);
	assert(child > 0);
	assert(wait_for_child(child, 0) == 0);
	assert(access(marker, F_OK) == 0);
	assert(unlink(marker) == 0);
	assert(unlink(path) == 0);
	return 0;
}

static int
test_invalid_arguments_fail_closed(void)
{
	char *empty[] = { "", NULL };
	pid_t child = (pid_t)-1;

	errno = 0;
	assert(rc_detached_exec_start(NULL, &child) == EINVAL);
	assert(errno == EINVAL && child == (pid_t)-1);
	errno = 0;
	assert(rc_detached_exec_start(empty, &child) == EINVAL);
	assert(errno == EINVAL && child == (pid_t)-1);
	return 0;
}

int
main(void)
{
	assert(test_exec_success_returns_while_worker_is_running() == 0);
	assert(test_missing_executable_reports_enoent() == 0);
	assert(test_non_executable_file_reports_eacces() == 0);
	assert(test_missing_script_interpreter_reports_enoent() == 0);
	assert(test_executable_script_without_shebang_uses_shell_fallback() == 0);
	assert(test_invalid_arguments_fail_closed() == 0);
	puts("Detached worker exec-status handshake: PASS");
	return 0;
}
