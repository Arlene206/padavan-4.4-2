/* vi: set sw=4 ts=4: */
/*
 * Licensed under GPLv2 or later, see file LICENSE in this source tree.
 */

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include "libbb.h"
#include "bb_archive.h"
#include "safe_extract_path.h"

#include <fcntl.h>
#include <sys/time.h>
#include <time.h>

/* Quiet extraction still has to fail when an archive member cannot be
 * created. Otherwise tar can report success after publishing a partial tree.
 */
static void archive_extract_fail_if_quiet(archive_handle_t *archive_handle)
{
	if (archive_handle->ah_flags & ARCHIVE_EXTRACT_QUIET)
		exit(EXIT_FAILURE);
}

void FAST_FUNC data_extract_all(archive_handle_t *archive_handle)
{
	file_header_t *file_header = archive_handle->file_header;
	int parent_fd = -1;
	int link_parent_fd = -1;
	int entry_fd = -1;
	int res;
	int is_hardlink;
	char *member_leaf = NULL;
	char *link_leaf = NULL;
	char *replace_leaf = NULL;
	struct stat existing_sb;
	mode_t created_dir_umask = 0;
	int created_directory = 0;

#if ENABLE_FEATURE_TAR_SELINUX
	char *sctx = archive_handle->tar__sctx[PAX_NEXT_FILE];
	int sctx_set = 0;
	if (!sctx)
		sctx = archive_handle->tar__sctx[PAX_GLOBAL];
	if (sctx) { /* setfscreatecon is 4 syscalls, avoid if possible */
		if (setfscreatecon(sctx) != 0)
			bb_perror_msg_and_die("cannot set SELinux creation context");
		sctx_set = 1;
		free(archive_handle->tar__sctx[PAX_NEXT_FILE]);
		archive_handle->tar__sctx[PAX_NEXT_FILE] = NULL;
	}
#endif

	/* A "." directory entry refers to the caller's extraction root. Ignore its
	 * metadata instead of chmod/chown'ing the directory that contains output.
	 * This also covers harmless repeated "./" spellings in real-world tarballs.
	 */
	if (S_ISDIR(file_header->mode)
	 && bb_archive_path_is_current_directory(file_header->name)) {
		data_skip(archive_handle);
		goto ret;
	}

	/* A damaged archive may omit the symlink target entirely. Reject it
	 * before symlinkat(2) and before diagnostics can format a NULL pointer.
	 */
	if (S_ISLNK(file_header->mode)
	 && !bb_archive_symlink_target_is_valid(file_header->link_target))
		bb_error_msg_and_die("refusing to extract symlink with empty target: %s",
				     file_header->name);

	is_hardlink = S_ISREG(file_header->mode)
		&& file_header->link_target
		&& file_header->size == 0;
	if (is_hardlink && strcmp(file_header->link_target, file_header->name) == 0)
		goto ret;

	/*
	 * Resolve and pin both parent directories before touching any member.
	 * openat(O_NOFOLLOW|O_DIRECTORY) is used one component at a time; a
	 * symlink swapped in after any earlier check cannot redirect later writes.
	 */
	if (is_hardlink
	 && bb_archive_open_parent_dir(file_header->link_target, 0,
				       &link_parent_fd, &link_leaf) != 0)
		bb_error_msg_and_die("refusing to link from unsafe archive path: %s",
				     file_header->link_target);

	if (bb_archive_open_parent_dir(file_header->name,
			(archive_handle->ah_flags & ARCHIVE_CREATE_LEADING_DIRS) != 0,
			&parent_fd, &member_leaf) != 0)
		bb_error_msg_and_die("refusing to extract through unsafe path component: %s",
				     file_header->name);

	if (archive_handle->ah_flags & (ARCHIVE_UNLINK_OLD | ARCHIVE_O_TRUNC)) {
		/* Unlink the entry itself relative to the pinned parent. Never open
		 * an old symlink or truncate the inode shared by an old hardlink.
		 */
		if (!S_ISDIR(file_header->mode)) {
			if (bb_archive_unlink_old_entry_at(parent_fd, member_leaf) != 0)
				bb_perror_msg_and_die("can't remove old file %s",
						      file_header->name);
		}
	}
	else if (archive_handle->ah_flags & ARCHIVE_EXTRACT_NEWER) {
		/* fstatat with AT_SYMLINK_NOFOLLOW preserves lstat semantics while
		 * keeping the lookup anchored to the already-open parent directory.
		 */
		if (fstatat(parent_fd, member_leaf, &existing_sb,
			    AT_SYMLINK_NOFOLLOW) == -1) {
			if (errno != ENOENT)
				bb_perror_msg_and_die("can't stat old file %s",
						      file_header->name);
		}
		else if (existing_sb.st_mtime >= file_header->mtime) {
			if (!(archive_handle->ah_flags & ARCHIVE_EXTRACT_QUIET)
			 && !S_ISDIR(file_header->mode))
				bb_error_msg("%s not created: newer or same age file exists",
					     file_header->name);
			data_skip(archive_handle);
			goto ret;
		}
		else if ((unlinkat(parent_fd, member_leaf, 0) == -1)
			 && (errno != EISDIR)) {
			bb_perror_msg_and_die("can't remove old file %s",
					      file_header->name);
		}
	}

	/* Handle hard links separately. linkat without AT_SYMLINK_FOLLOW keeps
	 * the legacy behavior of linking a symlink inode rather than its target.
	 */
	if (is_hardlink) {
		res = linkat(link_parent_fd, link_leaf,
			     parent_fd, member_leaf, 0);
		if (res == -1) {
			archive_extract_fail_if_quiet(archive_handle);
			bb_perror_msg_and_die("can't create hard link from %s to %s",
					      file_header->name, file_header->link_target);
		}
		/* Hardlinks have no separate mode/ownership, skip metadata changes. */
		goto ret;
	}

	/* Create the filesystem entry using the pinned parent descriptor. */
	switch (file_header->mode & S_IFMT) {
	case S_IFREG: {
		int flags = O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC;
		const char *dst_leaf = member_leaf;

#ifdef ARCHIVE_REPLACE_VIA_RENAME
		if (archive_handle->ah_flags & ARCHIVE_REPLACE_VIA_RENAME) {
			replace_leaf = xasprintf("%s;%x", member_leaf, (int)getpid());
			dst_leaf = replace_leaf;
		}
#endif
		entry_fd = openat(parent_fd, dst_leaf, flags, file_header->mode);
		if (entry_fd == -1) {
			archive_extract_fail_if_quiet(archive_handle);
			bb_perror_msg_and_die("can't create file %s", file_header->name);
		}
		bb_copyfd_exact_size(archive_handle->src_fd, entry_fd, file_header->size);
		break;
	}
	case S_IFDIR: {
		/*
		 * Open the new directory before applying restrictive archive modes.
		 * mkdir() historically applied umask immediately; temporarily give
		 * the owner access so openat() can pin the inode, then restore the
		 * exact effective mode through that descriptor below.
		 */
		created_dir_umask = umask(0);
		res = mkdirat(parent_fd, member_leaf,
			      file_header->mode | S_IRUSR | S_IWUSR | S_IXUSR);
		umask(created_dir_umask);
		created_directory = (res == 0);
		if ((res == -1)
		 && (errno != EISDIR)
		 && (errno != EEXIST)) {
			archive_extract_fail_if_quiet(archive_handle);
			bb_perror_msg_and_die("can't make dir %s", file_header->name);
		}
		/* Do not chmod/chown a path that could have become a symlink. */
		entry_fd = openat(parent_fd, member_leaf,
				  O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
		if (entry_fd == -1) {
			archive_extract_fail_if_quiet(archive_handle);
			bb_perror_msg_and_die("can't open extracted dir %s",
					      file_header->name);
		}
		break;
	}
	case S_IFLNK:
		res = symlinkat(file_header->link_target, parent_fd, member_leaf);
		if (res == -1) {
			archive_extract_fail_if_quiet(archive_handle);
			bb_perror_msg_and_die("can't create symlink from %s to %s",
					      file_header->name, file_header->link_target);
		}
		break;
	case S_IFSOCK:
	case S_IFBLK:
	case S_IFCHR:
	case S_IFIFO: {
		mode_t old_umask = 0;

		/* When restoring permissions, prevent umask from changing the
		 * requested node mode. Restore the process umask on every path.
		 */
		if (!(archive_handle->ah_flags & ARCHIVE_DONT_RESTORE_PERM))
			old_umask = umask(0);
		res = mknodat(parent_fd, member_leaf, file_header->mode,
			      file_header->device);
		if (!(archive_handle->ah_flags & ARCHIVE_DONT_RESTORE_PERM))
			umask(old_umask);
		if (res == -1) {
			archive_extract_fail_if_quiet(archive_handle);
			bb_perror_msg_and_die("can't create node %s", file_header->name);
		}
		break;
	}
	default:
		bb_error_msg_and_die("unrecognized file type");
	}

	if (!S_ISLNK(file_header->mode)) {
		uid_t uid = file_header->uid;
		gid_t gid = file_header->gid;
		int have_entry_fd = (entry_fd >= 0);

#if ENABLE_FEATURE_TAR_UNAME_GNAME
		if (!(archive_handle->ah_flags & ARCHIVE_NUMERIC_OWNER)) {
			if (file_header->tar__uname) {
				struct passwd *pwd = getpwnam(file_header->tar__uname);
				if (pwd)
					uid = pwd->pw_uid;
			}
			if (file_header->tar__gname) {
				struct group *grp = getgrnam(file_header->tar__gname);
				if (grp)
					gid = grp->gr_gid;
			}
		}
#endif
		if (!(archive_handle->ah_flags & ARCHIVE_DONT_RESTORE_OWNER)) {
			if (have_entry_fd)
				fchown(entry_fd, uid, gid);
			else
				/* Special nodes must never be chowned through a symlink. */
				fchownat(parent_fd, member_leaf, uid, gid,
					 AT_SYMLINK_NOFOLLOW);
		}
		if (have_entry_fd) {
			if (!(archive_handle->ah_flags & ARCHIVE_DONT_RESTORE_PERM))
				fchmod(entry_fd, file_header->mode);
			else if (created_directory)
				fchmod(entry_fd, file_header->mode & 07777 & ~created_dir_umask);
		}

		if (archive_handle->ah_flags & ARCHIVE_RESTORE_DATE) {
			if (have_entry_fd) {
				struct timeval t[2];

				t[1].tv_sec = t[0].tv_sec = file_header->mtime;
				t[1].tv_usec = t[0].tv_usec = 0;
				futimes(entry_fd, t);
			}
			else {
				struct timespec t[2];

				t[1].tv_sec = t[0].tv_sec = file_header->mtime;
				t[1].tv_nsec = t[0].tv_nsec = 0;
				utimensat(parent_fd, member_leaf, t,
					  AT_SYMLINK_NOFOLLOW);
			}
		}
	}

#ifdef ARCHIVE_REPLACE_VIA_RENAME
	if (replace_leaf) {
		if (renameat(parent_fd, replace_leaf, parent_fd, member_leaf) == -1) {
			int saved_errno = errno;

			unlinkat(parent_fd, replace_leaf, 0);
			errno = saved_errno;
			archive_extract_fail_if_quiet(archive_handle);
			bb_perror_msg_and_die("can't publish extracted file %s",
					      file_header->name);
		}
	}
#endif

 ret:
	if (entry_fd >= 0)
		close(entry_fd);
	if (link_parent_fd >= 0)
		close(link_parent_fd);
	if (parent_fd >= 0)
		close(parent_fd);
	free(link_leaf);
	free(member_leaf);
	free(replace_leaf);
#if ENABLE_FEATURE_TAR_SELINUX
	if (sctx_set && setfscreatecon(NULL) != 0)
		bb_perror_msg_and_die("cannot reset SELinux creation context");
#endif
}
