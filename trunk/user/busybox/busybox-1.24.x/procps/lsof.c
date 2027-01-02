/* vi: set sw=4 ts=4: */
/*
 * Mini lsof implementation for busybox
 *
 * Copyright (C) 2012 by Sven Oliver 'SvOlli' Moll <svolli@svolli.de>
 *
 * Licensed under GPLv2, see file LICENSE in this source tree.
 */

//config:config LSOF
//config:	bool "lsof"
//config:	default y
//config:	help
//config:	  Show open files in the format of:
//config:	  PID <TAB> /path/to/executable <TAB> /path/to/opened/file

//applet:IF_LSOF(APPLET(lsof, BB_DIR_USR_BIN, BB_SUID_DROP))

//kbuild:lib-$(CONFIG_LSOF) += lsof.o

//usage:#define lsof_trivial_usage
//usage:       ""
//usage:#define lsof_full_usage "\n\n"
//usage:       "Show all open files"

#include "libbb.h"
#include "lsof_fd_path_policy.h"
#include "procps_pidlist_policy.h"

/*
 * Examples of "standard" lsof output:
 *
 * COMMAND    PID USER   FD   TYPE             DEVICE     SIZE       NODE NAME
 * init         1 root  cwd    DIR                8,5     4096          2 /
 * init         1 root  rtd    DIR                8,5     4096          2 /
 * init         1 root  txt    REG                8,5   872400      63408 /app/busybox-1.19.2/busybox
 * rpc.portm 1064 root  mem    REG                8,5    43494      47451 /app/glibc-2.11/lib/libnss_files-2.11.so
 * rpc.portm 1064 root    3u  IPv4               2178                 UDP *:111
 * rpc.portm 1064 root    4u  IPv4               1244                 TCP *:111 (LISTEN)
 * runsvdir  1116 root    0r   CHR                1,3                1214 /dev/null
 * runsvdir  1116 root    1w   CHR                1,3                1214 /dev/null
 * runsvdir  1116 root    2w   CHR                1,3                1214 /dev/null
 * runsvdir  1116 root    3r   DIR                8,6     1560      58359 /.local/var/service
 * gpm       1128 root    4u  unix 0xffff88007c09ccc0                1302 /dev/gpmctl
 */

static int lsof_proc_error_is_gone(int error)
{
	return error == ENOENT || error == ESRCH;
}

int lsof_main(int argc, char **argv) MAIN_EXTERNALLY_VISIBLE;
int lsof_main(int argc UNUSED_PARAM, char **argv UNUSED_PARAM)
{
	procps_status_t *proc = NULL;
	int scan_error = 0;
	int non_init_pid_seen = 0;

	errno = 0;
	while ((proc = procps_scan(proc, PSSCAN_PID|PSSCAN_EXE|PSSCAN_COMM)) != NULL) {
		char name[sizeof("/proc/%u/fd/0123456789") + sizeof(int)*3];
		unsigned baseofs;
		DIR *d_fd;
		char *fdlink;
		struct dirent *entry;

		if (procps_pidlist_inventory_counts_pid(proc->pid, getpid()))
			non_init_pid_seen = 1;
		if (getpid() == proc->pid)
			continue;

		baseofs = sprintf(name, "/proc/%u/fd/", proc->pid);
		d_fd = opendir(name);
		if (!d_fd) {
			int open_error = errno ? errno : EIO;
			if (lsof_proc_error_is_gone(open_error))
				continue; /* process exited during /proc enumeration */
			scan_error = open_error;
			break;
		}

		for (;;) {
			errno = 0;
			entry = readdir(d_fd);
			if (!entry) {
				if (errno != 0)
					scan_error = errno;
				break;
			}

			/* Skip entries '.' and '..' (and any hidden file) */
			if (entry->d_name[0] == '.')
				continue;

			if (!lsof_fd_path_append(name, sizeof(name), baseofs, entry->d_name)) {
				scan_error = EIO;
				break;
			}
			errno = 0;
			fdlink = xmalloc_readlink(name);
			if (fdlink) {
				printf("%d\t%s\t%s\n", proc->pid,
				       proc->exe ? proc->exe : proc->comm, fdlink);
				free(fdlink);
			} else {
				int link_error = errno ? errno : EIO;
				if (!lsof_proc_error_is_gone(link_error)) {
					scan_error = link_error;
					break;
				}
				/* An individual descriptor may close during enumeration. */
			}
		}

		if (closedir(d_fd) != 0 && scan_error == 0)
			scan_error = errno ? errno : EIO;
		if (scan_error != 0)
			break;
	}

	if (scan_error != 0) {
		free_procps_scan(proc);
		errno = scan_error;
		bb_perror_msg("can't scan /proc");
		return EXIT_FAILURE;
	}
	if (errno != 0) {
		bb_perror_msg("can't scan /proc");
		return EXIT_FAILURE;
	}
	if (!procps_pidlist_inventory_is_complete(0, non_init_pid_seen)) {
		errno = EIO;
		bb_perror_msg("can't scan /proc");
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}
