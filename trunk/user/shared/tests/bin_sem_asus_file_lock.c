#include <assert.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "bin_sem_asus.h"

static unsigned int count_open_fds(void)
{
	DIR *dir = opendir("/proc/self/fd");
	struct dirent *entry;
	unsigned int count = 0;
	assert(dir != NULL);
	while ((entry = readdir(dir)) != NULL) {
		if (entry->d_name[0] != '.')
			++count;
	}
	(void)closedir(dir);
	return count;
}

static void lock_path(char *path, size_t size, const char *tag)
{
	int length = snprintf(path, size, "/tmp/%s.lock", tag);
	assert(length > 0 && (size_t)length < size);
}

static void test_reentrant_refusal_does_not_leak_descriptors(void)
{
	char tag[32], path[128];
	unsigned int baseline, locked, i;
	int fd;
	snprintf(tag, sizeof(tag), "fllock_%ld", (long)getpid());
	lock_path(path, sizeof(path), tag);
	(void)unlink(path);
	baseline = count_open_fds();
	fd = file_lock(tag);
	assert(fd >= 0);
	locked = count_open_fds();
	for (i = 0; i < 128U; ++i)
		assert(file_lock(tag) == -1);
	assert(count_open_fds() == locked);
	file_unlock(fd);
	assert(count_open_fds() == baseline);
	assert(unlink(path) == 0);
}

static void test_stale_same_pid_marker_does_not_block_lock(void)
{
	char tag[32], path[128];
	pid_t pid = getpid();
	int fd, marker;
	snprintf(tag, sizeof(tag), "flstale_%ld", (long)getpid());
	lock_path(path, sizeof(path), tag);
	marker = open(path, O_CREAT | O_TRUNC | O_WRONLY, 0600);
	assert(marker >= 0);
	assert(write(marker, &pid, sizeof(pid)) == (ssize_t)sizeof(pid));
	assert(close(marker) == 0);
	fd = file_lock(tag);
	assert(fd >= 0);
	file_unlock(fd);
	assert(unlink(path) == 0);
}

static void test_forked_process_still_obeys_record_lock(void)
{
	char tag[32], path[128], signal_byte;
	int started[2], acquired[2], parent_fd, probe_fd, status, ready;
	pid_t child;
	struct flock probe_lock;
	fd_set read_fds;
	struct timeval timeout;

	snprintf(tag, sizeof(tag), "flfork_%ld", (long)getpid());
	lock_path(path, sizeof(path), tag);
	(void)unlink(path);
	parent_fd = file_lock(tag);
	assert(parent_fd >= 0);
	assert(pipe(started) == 0);
	assert(pipe(acquired) == 0);
	child = fork();
	assert(child >= 0);
	if (child == 0) {
		int child_fd;
		(void)close(started[0]);
		(void)close(acquired[0]);
		probe_fd = open(path, O_RDWR);
		if (probe_fd < 0)
			_exit(2);
		memset(&probe_lock, 0, sizeof(probe_lock));
		probe_lock.l_type = F_WRLCK;
		probe_lock.l_whence = SEEK_SET;
		if (fcntl(probe_fd, F_GETLK, &probe_lock) < 0 ||
		    probe_lock.l_type != F_WRLCK ||
		    probe_lock.l_pid != getppid())
			_exit(3);
		(void)close(probe_fd);
		signal_byte = 'S';
		if (write(started[1], &signal_byte, 1) != 1)
			_exit(4);
		child_fd = file_lock(tag);
		if (child_fd < 0)
			_exit(5);
		signal_byte = 'L';
		if (write(acquired[1], &signal_byte, 1) != 1)
			_exit(6);
		file_unlock(child_fd);
		_exit(0);
	}
	(void)close(started[1]);
	(void)close(acquired[1]);
	assert(read(started[0], &signal_byte, 1) == 1 && signal_byte == 'S');
	FD_ZERO(&read_fds);
	FD_SET(acquired[0], &read_fds);
	timeout.tv_sec = 0;
	timeout.tv_usec = 200000;
	ready = select(acquired[0] + 1, &read_fds, NULL, NULL, &timeout);
	assert(ready == 0);
	file_unlock(parent_fd);
	FD_ZERO(&read_fds);
	FD_SET(acquired[0], &read_fds);
	timeout.tv_sec = 2;
	timeout.tv_usec = 0;
	ready = select(acquired[0] + 1, &read_fds, NULL, NULL, &timeout);
	assert(ready == 1);
	assert(read(acquired[0], &signal_byte, 1) == 1 && signal_byte == 'L');
	assert(waitpid(child, &status, 0) == child);
	assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	(void)close(started[0]);
	(void)close(acquired[0]);
	assert(unlink(path) == 0);
}

int main(void)
{
	test_reentrant_refusal_does_not_leak_descriptors();
	test_stale_same_pid_marker_does_not_block_lock();
	test_forked_process_still_obeys_record_lock();
	puts("shared file_lock reentrancy, stale PID metadata and cross-process exclusion: PASS");
	return 0;
}
