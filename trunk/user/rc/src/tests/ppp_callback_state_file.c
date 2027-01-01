#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static const char *ppp_callback_test_mkstemp_failure_path;
static int ppp_callback_test_mkstemp_failure_enabled;
static int ppp_callback_test_mkstemp(char *template);
static unsigned int ppp_callback_test_read_eintr_remaining;
static unsigned int ppp_callback_test_read_calls;
static int ppp_callback_test_read_eintr_enabled;
static unsigned int ppp_callback_test_write_eintr_remaining;
static unsigned int ppp_callback_test_write_calls;
static void assert_no_staged_files(const char *directory);
static int ppp_callback_test_write_eintr_enabled;
static ssize_t ppp_callback_test_read(int fd, void *buffer, size_t length);
static ssize_t ppp_callback_test_write(int fd, const void *buffer, size_t length);
#define PPP_CALLBACK_STATE_FILE_MKSTEMP(path) ppp_callback_test_mkstemp(path)
#define PPP_CALLBACK_STATE_FILE_READ(fd, buffer, length) ppp_callback_test_read(fd, buffer, length)
#define PPP_CALLBACK_STATE_FILE_WRITE(fd, buffer, length) ppp_callback_test_write(fd, buffer, length)

#include "ppp_callback_state_file.h"

static int
ppp_callback_test_mkstemp(char *template)
{
	if (ppp_callback_test_mkstemp_failure_enabled) {
		strcpy(template, ppp_callback_test_mkstemp_failure_path);
		ppp_callback_test_mkstemp_failure_enabled = 0;
		errno = EEXIST;
		return -1;
	}
	return mkstemp(template);
}

static ssize_t
ppp_callback_test_read(int fd, void *buffer, size_t length)
{
	if (ppp_callback_test_read_eintr_enabled) {
		ppp_callback_test_read_calls++;
		if (ppp_callback_test_read_eintr_remaining > 0) {
			ppp_callback_test_read_eintr_remaining--;
			errno = EINTR;
			return -1;
		}
	}
	return read(fd, buffer, length);
}

static ssize_t
ppp_callback_test_write(int fd, const void *buffer, size_t length)
{
	if (ppp_callback_test_write_eintr_enabled) {
		ppp_callback_test_write_calls++;
		if (ppp_callback_test_write_eintr_remaining > 0) {
			ppp_callback_test_write_eintr_remaining--;
			errno = EINTR;
			return -1;
		}
	}
	return write(fd, buffer, length);
}

static void
test_state_file_eintr_retries_are_bounded(const char *state_path,
					  const char *directory)
{
	unsigned long generation;

	ppp_callback_test_read_eintr_enabled = 1;
	ppp_callback_test_read_eintr_remaining = PROCESS_IO_MAX_INTERRUPTS + 1U;
	ppp_callback_test_read_calls = 0;
	errno = 0;
	assert(ppp_callback_state_file_read(state_path, 0, &generation) == -1);
	assert(errno == EINTR);
	assert(ppp_callback_test_read_calls == PROCESS_IO_MAX_INTERRUPTS + 1U);

	ppp_callback_test_read_eintr_remaining = PROCESS_IO_MAX_INTERRUPTS - 1U;
	ppp_callback_test_read_calls = 0;
	assert(ppp_callback_state_file_read(state_path, 0, &generation) == 0);
	assert(generation == 42);
	assert(ppp_callback_test_read_calls == PROCESS_IO_MAX_INTERRUPTS + 1U);
	ppp_callback_test_read_eintr_enabled = 0;

	ppp_callback_test_write_eintr_enabled = 1;
	ppp_callback_test_write_eintr_remaining = PROCESS_IO_MAX_INTERRUPTS + 1U;
	ppp_callback_test_write_calls = 0;
	errno = 0;
	assert(ppp_callback_state_file_publish(state_path, 43) == -1);
	assert(errno == EINTR);
	assert(ppp_callback_test_write_calls == PROCESS_IO_MAX_INTERRUPTS + 1U);
	ppp_callback_test_write_eintr_remaining = PROCESS_IO_MAX_INTERRUPTS - 1U;
	ppp_callback_test_write_calls = 0;
	assert(ppp_callback_state_file_publish(state_path, 42) == 0);
	assert(ppp_callback_test_write_calls == PROCESS_IO_MAX_INTERRUPTS);
	ppp_callback_test_write_eintr_enabled = 0;

	assert(ppp_callback_state_file_read(state_path, 0, &generation) == 0);
	assert(generation == 42);
	assert_no_staged_files(directory);
}

static void
assert_no_staged_files(const char *directory)
{
	DIR *stream;
	struct dirent *entry;

	stream = opendir(directory);
	assert(stream != NULL);
	while ((entry = readdir(stream)) != NULL)
		assert(strstr(entry->d_name, ".tmp.") == NULL);
	assert(closedir(stream) == 0);
}

int
main(void)
{
	char directory[] = "/tmp/ppp-callback-state.XXXXXX";
	char lock_path[320], state_path[320], binary_path[320], link_path[320];
	char victim_path[320], empty_path[320], directory_path[320];
	struct stat lock_fd_stat, lock_path_stat, state_stat;
	struct rlimit saved_limit, limited;
	void (*saved_sigxfsz)(int);
	unsigned long generation, next_generation;
	char formatted[sizeof(unsigned long) * CHAR_BIT + 2];
	const char embedded_nul_state[] = "42\0ignored\n";
	int lock_fd, status, fd;
	pid_t child;
	int child_status;

	assert(mkdtemp(directory) != NULL);
	assert(ppp_callback_generation_matches("42", 42));
	assert(ppp_callback_generation_initial_state_allowed(1, 1));
	assert(ppp_callback_generation_next(42, &next_generation) == 0);
	assert(next_generation == 43);
	errno = 0;
	assert(ppp_callback_generation_next(ULONG_MAX, &next_generation) == -1);
	assert(errno == ERANGE);
	puts("PPP callback generation overflow is rejected before lifecycle replacement: PASS");
	assert(ppp_callback_generation_format(next_generation, formatted,
					      sizeof(formatted)) == 0);
	assert(strcmp(formatted, "43") == 0);
	assert(snprintf(lock_path, sizeof(lock_path), "%s/wan-session.lock",
			directory) > 0);
	assert(snprintf(state_path, sizeof(state_path), "%s/wan-session.state",
			directory) > 0);
	assert(snprintf(link_path, sizeof(link_path), "%s/state-link",
			directory) > 0);
	assert(snprintf(victim_path, sizeof(victim_path), "%s/victim",
			directory) > 0);
	assert(snprintf(empty_path, sizeof(empty_path), "%s/empty",
			directory) > 0);
	assert(snprintf(binary_path, sizeof(binary_path), "%s/binary",
			directory) > 0);
	assert(snprintf(directory_path, sizeof(directory_path), "%s/target-dir",
			directory) > 0);

	assert(ppp_callback_state_file_read(state_path, 0, &generation) == -1);
	assert(errno == ENOENT);
	assert(ppp_callback_state_file_read(state_path, 1, &generation) == 0);
	assert(generation == 0);

	lock_fd = ppp_callback_state_file_lock(lock_path, state_path,
					       &generation, 1, 10);
	assert(lock_fd >= 0);
	assert(generation == 0);
	assert(fstat(lock_fd, &lock_fd_stat) == 0);
	assert((fcntl(lock_fd, F_GETFD) & FD_CLOEXEC) != 0);
	assert(stat(lock_path, &lock_path_stat) == 0);
	assert(lock_fd_stat.st_dev == lock_path_stat.st_dev);
	assert(lock_fd_stat.st_ino == lock_path_stat.st_ino);
	assert((lock_fd_stat.st_mode & 0777) == 0600);

	/* Replacing state must leave the inode containing the lock untouched. */
	assert(ppp_callback_state_file_publish(state_path, 41) == 0);
	assert(stat(lock_path, &lock_path_stat) == 0);
	assert(lock_fd_stat.st_dev == lock_path_stat.st_dev);
	assert(lock_fd_stat.st_ino == lock_path_stat.st_ino);
	assert(ppp_callback_state_file_read(state_path, 0, &generation) == 0);
	assert(generation == 41);
	assert(stat(state_path, &state_stat) == 0);
	assert((state_stat.st_mode & 0777) == 0600);
	assert(ppp_callback_state_file_unlock(lock_fd) == 0);

	lock_fd = ppp_callback_state_file_lock(lock_path, state_path,
					       &generation, 0, 10);
	assert(lock_fd >= 0);
	assert(generation == 41);

	/* The sidecar lock fences a second process across data-file renames. */
	child = fork();
	assert(child >= 0);
	if (child == 0) {
		close(lock_fd);
		fd = ppp_callback_state_file_lock(lock_path, state_path,
						  &generation, 0, 1);
		if (fd >= 0) {
			(void)ppp_callback_state_file_unlock(fd);
			_exit(2);
		}
		_exit(errno == EBUSY ? 0 : 3);
	}
	assert(waitpid(child, &child_status, 0) == child);
	assert(WIFEXITED(child_status) && WEXITSTATUS(child_status) == 0);

	assert(ppp_callback_state_file_publish(state_path, 42) == 0);
	assert(ppp_callback_state_file_read(state_path, 0, &generation) == 0);
	assert(generation == 42);
	assert(stat(lock_path, &lock_path_stat) == 0);
	assert(lock_fd_stat.st_ino == lock_path_stat.st_ino);

	/* A failed mkstemp template is not an owned stage and must not be unlinked. */
	{
		static const char collision_data[] = "preserve-collision-target";
		char collision_readback[sizeof(collision_data)];
		ssize_t collision_length;

		fd = open(victim_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
		assert(fd >= 0);
		assert(write(fd, collision_data, sizeof(collision_data) - 1) ==
		       (ssize_t)(sizeof(collision_data) - 1));
		assert(close(fd) == 0);
		ppp_callback_test_mkstemp_failure_path = victim_path;
		ppp_callback_test_mkstemp_failure_enabled = 1;
		errno = 0;
		assert(ppp_callback_state_file_publish(state_path, 43) == -1);
		assert(errno == EEXIST);
		assert(ppp_callback_test_mkstemp_failure_enabled == 0);
		assert(ppp_callback_state_file_read(state_path, 0, &generation) == 0);
		assert(generation == 42);
		fd = open(victim_path, O_RDONLY | O_NOFOLLOW | O_NONBLOCK);
		assert(fd >= 0);
		collision_length = read(fd, collision_readback, sizeof(collision_readback));
		assert(collision_length == (ssize_t)(sizeof(collision_data) - 1));
		assert(memcmp(collision_readback, collision_data,
			      sizeof(collision_data) - 1) == 0);
		assert(close(fd) == 0);
		assert(unlink(victim_path) == 0);
		assert_no_staged_files(directory);
	}

	/* A partial write must leave the previous complete generation intact. */
	assert(getrlimit(RLIMIT_FSIZE, &saved_limit) == 0);
	assert(saved_limit.rlim_max == RLIM_INFINITY || saved_limit.rlim_max >= 1);
	limited = saved_limit;
	limited.rlim_cur = 1;
	saved_sigxfsz = signal(SIGXFSZ, SIG_IGN);
	assert(saved_sigxfsz != SIG_ERR);
	assert(setrlimit(RLIMIT_FSIZE, &limited) == 0);
	status = ppp_callback_state_file_publish(state_path, 43);
	assert(setrlimit(RLIMIT_FSIZE, &saved_limit) == 0);
	assert(signal(SIGXFSZ, saved_sigxfsz) != SIG_ERR);
	assert(status == -1);
	assert(ppp_callback_state_file_read(state_path, 0, &generation) == 0);
	assert(generation == 42);
	assert_no_staged_files(directory);

	/* Embedded NUL must not let the parser accept only a valid prefix. */
	fd = open(binary_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(write(fd, embedded_nul_state, sizeof(embedded_nul_state) - 1) ==
	       (ssize_t)(sizeof(embedded_nul_state) - 1));
	assert(close(fd) == 0);
	assert(ppp_callback_state_file_read(binary_path, 1, &generation) == -1);
	assert(errno == EINVAL);
	assert(generation == 0);

	/* Empty, non-regular and linked state must never reset or follow. */
	fd = open(empty_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0 && close(fd) == 0);
	assert(ppp_callback_state_file_read(empty_path, 1, &generation) == -1);
	assert(errno == ENOENT);
	fd = open(victim_path, O_WRONLY | O_CREAT | O_EXCL, 0600);
	assert(fd >= 0);
	assert(write(fd, "do-not-follow", 13) == 13);
	assert(close(fd) == 0);
	assert(symlink(victim_path, link_path) == 0);
	assert(ppp_callback_state_file_read(link_path, 1, &generation) == -1);
	assert(errno == ELOOP || errno == EINVAL);
	assert(ppp_callback_state_file_publish(link_path, 44) == -1);
	{
		FILE *victim = fopen(victim_path, "r");
		char text[32];
		size_t length;

		assert(victim != NULL);
		length = fread(text, 1, sizeof(text), victim);
		assert(!ferror(victim));
		assert(fclose(victim) == 0);
		assert(length == 13 && memcmp(text, "do-not-follow", 13) == 0);
	}
	assert(mkdir(directory_path, 0700) == 0);
	assert(ppp_callback_state_file_read(directory_path, 1, &generation) == -1);
	assert(errno == EINVAL);

	assert(ppp_callback_state_file_unlock(lock_fd) == 0);
	test_state_file_eintr_retries_are_bounded(state_path, directory);
	assert(unlink(state_path) == 0);
	assert(unlink(lock_path) == 0);
	assert(unlink(link_path) == 0);
	assert(unlink(victim_path) == 0);
	assert(unlink(empty_path) == 0);
	assert(unlink(binary_path) == 0);
	assert(rmdir(directory_path) == 0);
	assert(rmdir(directory) == 0);
	puts("PPP callback stable lock and atomic generation-state publication: PASS");
	return 0;
}
