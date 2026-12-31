#include <assert.h>
#include <errno.h>
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include "bin_sem_asus.h"

#ifndef BIN_SEM_TEST_KEY
#error "BIN_SEM_TEST_KEY must isolate the SysV semaphore regression from the firmware key"
#endif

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
	{
		struct stat status;
		int descriptor_flags;

		assert(fstat(fd, &status) == 0);
		assert(S_ISREG(status.st_mode));
		assert(status.st_uid == geteuid());
		assert(status.st_nlink == 1);
		assert((status.st_mode & (S_IWGRP | S_IWOTH)) == 0);
		descriptor_flags = fcntl(fd, F_GETFD);
		assert(descriptor_flags >= 0);
		assert((descriptor_flags & FD_CLOEXEC) != 0);
	}
	locked = count_open_fds();
	for (i = 0; i < 128U; ++i) {
		errno = EACCES;
		assert(file_lock(tag) == -1);
		assert(errno == EDEADLK);
	}
	assert(count_open_fds() == locked);
	file_unlock(fd);
	assert(count_open_fds() == baseline);
	assert(unlink(path) == 0);
}

static void test_stale_unlock_does_not_truncate_reused_descriptor(void)
{
	char tag[32], path[128], unrelated_path[128];
	struct stat status;
	int lock_fd, stale_fd, unrelated_fd;

	snprintf(tag, sizeof(tag), "flstale_unlock_%ld", (long)getpid());
	lock_path(path, sizeof(path), tag);
	snprintf(unrelated_path, sizeof(unrelated_path),
		 "/tmp/flunrelated_%ld", (long)getpid());
	(void)unlink(path);
	(void)unlink(unrelated_path);

	lock_fd = file_lock(tag);
	assert(lock_fd >= 0);
	stale_fd = lock_fd;
	file_unlock(lock_fd);

	/* The next open reuses the released descriptor for an unrelated file. */
	unrelated_fd = open(unrelated_path, O_CREAT | O_EXCL | O_RDWR, 0600);
	assert(unrelated_fd == stale_fd);
	assert(write(unrelated_fd, "keep", 4) == 4);

	/* A duplicate/stale unlock must not truncate or close this new file. */
	file_unlock(stale_fd);
	assert(fcntl(unrelated_fd, F_GETFD) >= 0);
	assert(fstat(unrelated_fd, &status) == 0);
	assert(status.st_size == 4);
	assert(close(unrelated_fd) == 0);
	assert(unlink(unrelated_path) == 0);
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

static void test_file_lock_rejects_unsafe_lock_paths(void)
{
	char tag[32], path[128], target[128], buffer[32];
	int target_fd;
	ssize_t length;

	/* A pre-planted symlink must never redirect the privileged PID write. */
	snprintf(tag, sizeof(tag), "flsym_%ld", (long)getpid());
	lock_path(path, sizeof(path), tag);
	snprintf(target, sizeof(target), "/tmp/fllock_target_%ld", (long)getpid());
	(void)unlink(path);
	(void)unlink(target);
	target_fd = open(target, O_CREAT | O_EXCL | O_WRONLY, 0600);
	assert(target_fd >= 0);
	assert(write(target_fd, "keep-this-file", 14) == 14);
	assert(close(target_fd) == 0);
	assert(symlink(target, path) == 0);
	assert(file_lock(tag) == -1);
	target_fd = open(target, O_RDONLY);
	assert(target_fd >= 0);
	length = read(target_fd, buffer, sizeof(buffer));
	assert(length == 14 && memcmp(buffer, "keep-this-file", 14) == 0);
	assert(close(target_fd) == 0);
	assert(unlink(path) == 0);
	assert(unlink(target) == 0);

	/* FIFOs and directories are not lock files. */
	snprintf(tag, sizeof(tag), "flfifo_%ld", (long)getpid());
	lock_path(path, sizeof(path), tag);
	(void)unlink(path);
	assert(mkfifo(path, 0600) == 0);
	assert(file_lock(tag) == -1);
	assert(unlink(path) == 0);

	snprintf(tag, sizeof(tag), "fldir_%ld", (long)getpid());
	lock_path(path, sizeof(path), tag);
	(void)rmdir(path);
	assert(mkdir(path, 0700) == 0);
	assert(file_lock(tag) == -1);
	assert(rmdir(path) == 0);
}

static void test_file_lock_rejects_hardlinks_and_unsafe_tags(void)
{
	char tag[32], path[128], target[128];
	int fd;

	snprintf(tag, sizeof(tag), "flhard_%ld", (long)getpid());
	lock_path(path, sizeof(path), tag);
	snprintf(target, sizeof(target), "/tmp/fllock_hardlink_%ld", (long)getpid());
	(void)unlink(path);
	(void)unlink(target);
	fd = open(target, O_CREAT | O_EXCL | O_WRONLY, 0600);
	assert(fd >= 0);
	assert(write(fd, "owned", 5) == 5);
	assert(close(fd) == 0);
	assert(link(target, path) == 0);
	assert(file_lock(tag) == -1);
	assert(unlink(path) == 0);
	assert(unlink(target) == 0);

	errno = 0;
	assert(file_lock(NULL) == -1 && errno == EINVAL);
	errno = 0;
	assert(file_lock("") == -1 && errno == EINVAL);
	errno = 0;
	assert(file_lock("../escape") == -1 && errno == EINVAL);
	errno = 0;
	assert(file_lock("nested/name") == -1 && errno == EINVAL);
}

static void test_bin_sem_init_preserves_a_live_lock(void)
{
	union semun argument;
	pid_t child;
	int existing, semid, status;

	argument.val = 0;
	existing = semget((key_t)BIN_SEM_TEST_KEY, 1, 0);
	if (existing >= 0) {
		assert(semctl(existing, 0, IPC_RMID, argument) == 0);
	} else {
		assert(errno == ENOENT);
	}

	/* A newly created set starts unlocked. */
	assert(bin_sem_init() == 0);
	semid = semget((key_t)BIN_SEM_TEST_KEY, 1, 0);
	assert(semid >= 0);
	assert(semctl(semid, 0, GETVAL, argument) == 1);

	/* Reinitializing the lock owner must attach without releasing its lock. */
	assert(bin_sem_wait() == 0);
	assert(semctl(semid, 0, GETVAL, argument) == 0);
	assert(bin_sem_init() == 0);
	assert(semctl(semid, 0, GETVAL, argument) == 0);

	/* A child attaching while the parent owns the lock must not release it. */
	child = fork();
	assert(child >= 0);
	if (child == 0)
		_exit(bin_sem_init() == 0 ? 0 : 1);
	assert(waitpid(child, &status, 0) == child);
	assert(WIFEXITED(status) && WEXITSTATUS(status) == 0);

	/* The old implementation's SETALL(1) on EEXIST failed this assertion. */
	assert(semctl(semid, 0, GETVAL, argument) == 0);
	assert(bin_sem_post() == 0);
	assert(semctl(semid, 0, GETVAL, argument) == 1);

	assert(bin_sem_dealloc(semid) == 0);
	errno = 0;
	assert(semget((key_t)BIN_SEM_TEST_KEY, 1, 0) == -1 && errno == ENOENT);
}

int main(void)
{
	test_reentrant_refusal_does_not_leak_descriptors();
	test_stale_same_pid_marker_does_not_block_lock();
	test_stale_unlock_does_not_truncate_reused_descriptor();
	test_forked_process_still_obeys_record_lock();
	test_file_lock_rejects_unsafe_lock_paths();
	test_file_lock_rejects_hardlinks_and_unsafe_tags();
	test_bin_sem_init_preserves_a_live_lock();
	puts("shared file_lock and SysV binary semaphore exclusion regression: PASS");
	return 0;
}
