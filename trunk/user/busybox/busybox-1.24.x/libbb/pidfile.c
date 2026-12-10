/* vi: set sw=4 ts=4: */
/*
 * pid file routines
 *
 * Copyright (C) 2007 by Stephane Billiart <stephane.billiart@gmail.com>
 *
 * Licensed under GPLv2 or later, see file LICENSE in this source tree.
 */

/* Override ENABLE_FEATURE_PIDFILE */
#define WANT_PIDFILE 1
#include "libbb.h"
#include "pidfile_policy.h"

smallint wrote_pidfile;
static dev_t wrote_pidfile_dev;
static ino_t wrote_pidfile_ino;

int FAST_FUNC write_pidfile(const char *path)
{
	int pid_fd = -1;
	char *end;
	char buf[sizeof(int)*3 + 2];
	struct stat sb;
	int created_by_us = 0;
	int have_stat = 0;
	int did_truncate = 0;
	int saved_errno = 0;
	int flags = bb_pidfile_open_flags();

	/* Keep the previous owned inode until a replacement is fully published. */
	if (!path || !path[0])
		return 0;

	/*
	 * Exclusive creation distinguishes a new pidfile from a stale one.
	 * The existing-file fallback omits O_CREAT so a disappearing path
	 * cannot be recreated by a second, racy open.
	 */
	pid_fd = open(path, flags | O_EXCL, 0666);
	if (pid_fd >= 0)
		created_by_us = 1;
	else if (errno == EEXIST)
		pid_fd = open(path, flags & ~O_CREAT);
	if (pid_fd < 0)
		return -1;

	if (fstat(pid_fd, &sb) != 0) {
		saved_errno = errno ? errno : EIO;
		goto failed;
	}
	have_stat = 1;
	if (bb_pidfile_stat_is_safe(&sb, geteuid()) != 0) {
		saved_errno = errno ? errno : EIO;
		goto failed;
	}

	/* Do not truncate a path that was replaced after the descriptor open. */
	if (bb_pidfile_path_is_same(path, sb.st_dev, sb.st_ino) != 0) {
		saved_errno = errno ? errno : ESTALE;
		goto failed;
	}
	if (ftruncate(pid_fd, 0) != 0) {
		saved_errno = errno ? errno : EIO;
		goto failed;
	}
	did_truncate = 1;

	/* few bytes larger, but doesn't use stdio */
	end = utoa_to_buf(getpid(), buf, sizeof(buf));
	*end = '\n';
	if (bb_pidfile_write_all(pid_fd, buf, end - buf + 1, write) != 0) {
		saved_errno = errno ? errno : EIO;
		goto failed;
	}

	if (close(pid_fd) != 0) {
		pid_fd = -1;
		saved_errno = errno ? errno : EIO;
		goto failed;
	}
	pid_fd = -1;
	wrote_pidfile_dev = sb.st_dev;
	wrote_pidfile_ino = sb.st_ino;
	wrote_pidfile = 1;
	return 0;

failed:
	if (saved_errno == 0)
		saved_errno = errno ? errno : EIO;
	if (have_stat && (created_by_us || did_truncate))
		(void)bb_pidfile_unlink_if_same(path, sb.st_dev, sb.st_ino);
	if (pid_fd >= 0)
		(void)close(pid_fd);
	errno = saved_errno;
	return -1;
}

void FAST_FUNC remove_pidfile_safe(const char *path)
{
	int saved_errno = errno;

	if (wrote_pidfile) {
		wrote_pidfile = 0;
		(void)bb_pidfile_unlink_if_same(path, wrote_pidfile_dev,
								wrote_pidfile_ino);
		wrote_pidfile_dev = 0;
		wrote_pidfile_ino = 0;
	}
	errno = saved_errno;
}
