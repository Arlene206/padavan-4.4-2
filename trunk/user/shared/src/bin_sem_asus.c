/*
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston,
 * MA 02111-1307 USA
 */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>

#include "bin_sem_asus.h"
#include "file_lock_directory_policy.h"

/* ipc semaphore id */
int semid_bs = -1;

#ifdef BIN_SEM_TEST_KEY
#define BIN_SEM_KEY ((key_t)BIN_SEM_TEST_KEY)
#else
#define BIN_SEM_KEY KEY_ID
#endif

/* Obtain a binary semaphore's ID, allocating if necessary. */
int bin_sem_alloc(key_t key, int sem_flags)
{
	return semget (key, 1, sem_flags);
}

/* Deallocate a binary semaphore. All users must have finished their 
   use. Returns -1 on failure. */
int bin_sem_dealloc(int semid)
{
	union semun ignored_argument;
	int status;

	ignored_argument.val = 0;
	status = semctl (semid, 0, IPC_RMID, ignored_argument);
	if (status == 0 && semid_bs == semid)
		semid_bs = -1;

	return status;
}

/* Create a binary semaphore unlocked, or attach without resetting a live set. */
int bin_sem_init()
{
	union semun argument;
	unsigned short values[1];
	int saved_errno;

	values[0] = 1;
	argument.array = values;

	/* Only the process that wins IPC_EXCL owns initialization. */
	semid_bs = bin_sem_alloc(BIN_SEM_KEY, IPC_CREAT | IPC_EXCL | 1023);
	if (semid_bs == -1) {
		if (errno != EEXIST)
			return -1;

		/* SETALL on an attached set can release another process's lock. */
		semid_bs = bin_sem_alloc(BIN_SEM_KEY, 0);
		return semid_bs == -1 ? -1 : 0;
	}

	if (semctl(semid_bs, 0, SETALL, argument) == -1) {
		saved_errno = errno ? errno : EIO;
		(void)bin_sem_dealloc(semid_bs);
		/* A failed initialization must not publish an unusable global ID. */
		semid_bs = -1;
		errno = saved_errno;
		return -1;
	}

	return 0;
}

/* Wait on a binary semaphore. Block until the semaphore value is positive, then
   decrement it by 1. */
int bin_sem_wait()
{
	struct sembuf operations[1];
	/* Use the first (and only) semaphore. */
	operations[0].sem_num = 0;
	/* Decrement by 1. */
	operations[0].sem_op = -1;
	/* Permit undo'ing. */
	operations[0].sem_flg = SEM_UNDO;

	return semop (semid_bs, operations, 1);
}

/* Post to a binary semaphore: increment its value by 1.
   This returns immediately. */
int bin_sem_post()
{
	struct sembuf operations[1];
	/* Use the first (and only) semaphore. */ 
	operations[0].sem_num = 0;
	/* Increment by 1. */ 
	operations[0].sem_op = 1;
	/* Permit undo'ing. */ 
	operations[0].sem_flg = SEM_UNDO;

	return semop (semid_bs, operations, 1);
}

#ifndef BIN_SEM_LOCK_DIR
#define BIN_SEM_LOCK_DIR "/var/lock"
#endif

/*
 * POSIX record locks belong to a process, not to an individual descriptor.
 * Closing any descriptor for a locked inode releases all of that process's
 * locks on the inode. Track active lock paths before opening so a rejected
 * same-process reentry does not leak another descriptor.
 */
struct file_lock_registry_entry {
	int fd;
	char path[64];
	struct file_lock_registry_entry *next;
};

static struct file_lock_registry_entry *file_lock_registry;
static pid_t file_lock_registry_pid;

static void
file_lock_registry_prepare(void)
{
	pid_t current_pid = getpid();
	struct file_lock_registry_entry *entry;

	if (file_lock_registry_pid == current_pid)
		return;

	/* POSIX record locks are not inherited across fork(). */
	while (file_lock_registry) {
		entry = file_lock_registry;
		file_lock_registry = entry->next;
		(void)close(entry->fd);
		free(entry);
	}
	file_lock_registry_pid = current_pid;
}

static int
file_lock_registry_contains(const char *path)
{
	struct file_lock_registry_entry *entry;

	for (entry = file_lock_registry; entry; entry = entry->next) {
		if (strcmp(entry->path, path) == 0)
			return 1;
	}
	return 0;
}

static int
file_lock_registry_remove(int fd)
{
	struct file_lock_registry_entry **cursor = &file_lock_registry;

	while (*cursor) {
		struct file_lock_registry_entry *entry = *cursor;

		if (entry->fd == fd) {
			*cursor = entry->next;
			free(entry);
			return 1;
		}
		cursor = &entry->next;
	}
	return 0;
}

int
file_lock(char *tag)
{
	char fn[64];
	struct flock fl;
	struct file_lock_registry_entry *entry;
	int fd_lock, path_length, saved_errno;
	pid_t ppid;

	struct stat lock_status, lock_dir_status;

	if (!tag || !tag[0] || strchr(tag, '/') != NULL ||
	    strcmp(tag, ".") == 0 || strcmp(tag, "..") == 0) {
		errno = EINVAL;
		return -1;
	}

	/* File locks coordinate privileged storage changes; protect their parent. */
	if (lstat(BIN_SEM_LOCK_DIR, &lock_dir_status) < 0 ||
	    file_lock_directory_policy_validate(&lock_dir_status) < 0)
		return -1;

	file_lock_registry_prepare();
	path_length = snprintf(fn, sizeof(fn), "%s/%s.lock",
			       BIN_SEM_LOCK_DIR, tag);
	if (path_length < 0 || (size_t)path_length >= sizeof(fn)) {
		errno = ENAMETOOLONG;
		return -1;
	}

	/* Preserve the legacy nested-call refusal without opening/leaking an fd. */
	if (file_lock_registry_contains(fn)) {
		errno = EDEADLK;
		return -1;
	}

	entry = (struct file_lock_registry_entry *)malloc(sizeof(*entry));
	if (!entry)
		return -1;
	entry->fd = -1;
	memcpy(entry->path, fn, (size_t)path_length + 1U);
	entry->next = NULL;

	fd_lock = open(fn, O_CREAT | O_RDWR | O_NOFOLLOW | O_CLOEXEC | O_NONBLOCK, 0600);
	if (fd_lock < 0) {
		saved_errno = errno;
		free(entry);
		errno = saved_errno;
		return -1;
	}

	/*
	 * Lock files are privileged shared state. Do not follow a planted
	 * symlink, lock a special inode, or write PID metadata through a hard link.
	 * O_NONBLOCK keeps a FIFO substituted at the path from stalling open().
	 */
	if (fstat(fd_lock, &lock_status) < 0) {
		saved_errno = errno;
		(void)close(fd_lock);
		free(entry);
		errno = saved_errno;
		return -1;
	}
	if (!S_ISREG(lock_status.st_mode) ||
	    lock_status.st_uid != geteuid() ||
	    lock_status.st_nlink != 1 ||
	    (lock_status.st_mode & (S_IWGRP | S_IWOTH)) != 0) {
		saved_errno = !S_ISREG(lock_status.st_mode) ? EINVAL :
			(lock_status.st_uid != geteuid() ? EPERM :
			 (lock_status.st_nlink != 1 ? EMLINK : EACCES));
		(void)close(fd_lock);
		free(entry);
		errno = saved_errno;
		return -1;
	}

	ppid = getpid();
	memset(&fl, 0, sizeof(fl));
	fl.l_type = F_WRLCK;
	fl.l_pid = ppid;
	if (fcntl(fd_lock, F_SETLKW, &fl) < 0) {
		saved_errno = errno;
		(void)close(fd_lock);
		free(entry);
		errno = saved_errno;
		return -1;
	}

	/* Keep the PID as diagnostic metadata, not as the lock authority. */
	(void)lseek(fd_lock, 0, SEEK_SET);
	(void)write(fd_lock, &ppid, sizeof(ppid));

	entry->fd = fd_lock;
	entry->next = file_lock_registry;
	file_lock_registry = entry;
	return fd_lock;
}

void
file_unlock(int fd_lock)
{
	if (fd_lock >= 0) {
		file_lock_registry_prepare();
		/* Never truncate or close a descriptor not owned by this process. */
		if (!file_lock_registry_remove(fd_lock))
			return;
		(void)ftruncate(fd_lock, 0);
		(void)close(fd_lock);
	}
}

