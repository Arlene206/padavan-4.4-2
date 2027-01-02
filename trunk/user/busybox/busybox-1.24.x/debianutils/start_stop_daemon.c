/* vi: set sw=4 ts=4: */
/*
 * Mini start-stop-daemon implementation(s) for busybox
 *
 * Written by Marek Michalkiewicz <marekm@i17linuxb.ists.pwr.wroc.pl>,
 * Adapted for busybox David Kimdon <dwhedon@gordian.com>
 *
 * Licensed under GPLv2 or later, see file LICENSE in this source tree.
 */

/*
This is how it is supposed to work:

start-stop-daemon [OPTIONS] [--start|--stop] [[--] arguments...]

One (only) of these must be given:
        -S,--start              Start
        -K,--stop               Stop

Search for matching processes.
If --stop is given, stop all matching processes (by sending a signal).
If --start is given, start a new process unless a matching process was found.

Options controlling process matching
(if multiple conditions are specified, all must match):
        -u,--user USERNAME|UID  Only consider this user's processes
        -n,--name PROCESS_NAME  Look for processes by matching PROCESS_NAME
                                with comm field in /proc/$PID/stat.
                                Only basename is compared:
                                "ntpd" == "./ntpd" == "/path/to/ntpd".
[TODO: can PROCESS_NAME be a full pathname? Should we require full match then
with /proc/$PID/exe or argv[0] (comm can't be matched, it never contains path)]
        -x,--exec EXECUTABLE    Look for processes that were started with this
                                command in /proc/$PID/exe and /proc/$PID/cmdline
                                (/proc/$PID/cmdline is a bbox extension)
                                Unlike -n, we match against the full path:
                                "ntpd" != "./ntpd" != "/path/to/ntpd"
        -p,--pidfile PID_FILE   Look for processes with PID from this file

Options which are valid for --start only:
        -x,--exec EXECUTABLE    Program to run (1st arg of execvp). Mandatory.
        -a,--startas NAME       argv[0] (defaults to EXECUTABLE)
        -b,--background         Put process into background
        -N,--nicelevel N        Add N to process' nice level
        -c,--chuid USER[:[GRP]] Change to specified user [and group]
        -m,--make-pidfile       Write PID to the pidfile
                                (both -m and -p must be given!)

Options which are valid for --stop only:
        -s,--signal SIG         Signal to send (default:TERM)
        -t,--test               Exit with status 0 if process is found
                                (we don't actually start or stop daemons)

Misc options:
        -o,--oknodo             Exit with status 0 if nothing is done
        -q,--quiet              Quiet
        -v,--verbose            Verbose
*/

//usage:#define start_stop_daemon_trivial_usage
//usage:       "[OPTIONS] [-S|-K] ... [-- ARGS...]"
//usage:#define start_stop_daemon_full_usage "\n\n"
//usage:       "Search for matching processes, and then\n"
//usage:       "-K: stop all matching processes.\n"
//usage:       "-S: start a process unless a matching process is found.\n"
//usage:	IF_FEATURE_START_STOP_DAEMON_LONG_OPTIONS(
//usage:     "\nProcess matching:"
//usage:     "\n	-u,--user USERNAME|UID	Match only this user's processes"
//usage:     "\n	-n,--name NAME		Match processes with NAME"
//usage:     "\n				in comm field in /proc/PID/stat"
//usage:     "\n	-x,--exec EXECUTABLE	Match processes with this command"
//usage:     "\n				in /proc/PID/{exe,cmdline}"
//usage:     "\n	-p,--pidfile FILE	Match a process with PID from the file"
//usage:     "\n	All specified conditions must match"
//usage:     "\n-S only:"
//usage:     "\n	-x,--exec EXECUTABLE	Program to run"
//usage:     "\n	-a,--startas NAME	Zeroth argument"
//usage:     "\n	-b,--background		Background"
//usage:	IF_FEATURE_START_STOP_DAEMON_FANCY(
//usage:     "\n	-N,--nicelevel N	Change nice level"
//usage:	)
//usage:     "\n	-c,--chuid USER[:[GRP]]	Change to user/group"
//usage:     "\n	-m,--make-pidfile	Write PID to the pidfile specified by -p"
//usage:     "\n-K only:"
//usage:     "\n	-s,--signal SIG		Signal to send"
//usage:     "\n	-t,--test		Match only, exit with 0 if a process is found"
//usage:     "\nOther:"
//usage:	IF_FEATURE_START_STOP_DAEMON_FANCY(
//usage:     "\n	-o,--oknodo		Exit with status 0 if nothing is done"
//usage:     "\n	-v,--verbose		Verbose"
//usage:	)
//usage:     "\n	-q,--quiet		Quiet"
//usage:	)
//usage:	IF_NOT_FEATURE_START_STOP_DAEMON_LONG_OPTIONS(
//usage:     "\nProcess matching:"
//usage:     "\n	-u USERNAME|UID	Match only this user's processes"
//usage:     "\n	-n NAME		Match processes with NAME"
//usage:     "\n			in comm field in /proc/PID/stat"
//usage:     "\n	-x EXECUTABLE	Match processes with this command"
//usage:     "\n			command in /proc/PID/cmdline"
//usage:     "\n	-p FILE		Match a process with PID from the file"
//usage:     "\n	All specified conditions must match"
//usage:     "\n-S only:"
//usage:     "\n	-x EXECUTABLE	Program to run"
//usage:     "\n	-a NAME		Zeroth argument"
//usage:     "\n	-b		Background"
//usage:	IF_FEATURE_START_STOP_DAEMON_FANCY(
//usage:     "\n	-N N		Change nice level"
//usage:	)
//usage:     "\n	-c USER[:[GRP]]	Change to user/group"
//usage:     "\n	-m		Write PID to the pidfile specified by -p"
//usage:     "\n-K only:"
//usage:     "\n	-s SIG		Signal to send"
//usage:     "\n	-t		Match only, exit with 0 if a process is found"
//usage:     "\nOther:"
//usage:	IF_FEATURE_START_STOP_DAEMON_FANCY(
//usage:     "\n	-o		Exit with status 0 if nothing is done"
//usage:     "\n	-v		Verbose"
//usage:	)
//usage:     "\n	-q		Quiet"
//usage:	)

#include <grp.h>
#include <limits.h>
#include <pwd.h>
#include <sys/resource.h>

/* Override ENABLE_FEATURE_PIDFILE */
#define WANT_PIDFILE 1
#include "libbb.h"
#include "procps_pidlist_policy.h"
#include "../libbb/procps_io_policy.h"
#include "start_stop_daemon_pid_policy.h"
#include "start_stop_daemon_exec_policy.h"
#include "start_stop_daemon_name_policy.h"
#include "start_stop_daemon_user_policy.h"
#include "start_stop_daemon_stop_policy.h"
#include "start_stop_daemon_readdir_policy.h"
#include "pidfile_policy.h"

struct pid_list {
	struct pid_list *next;
	pid_t pid;
	unsigned long long start_time;
};

enum {
	CTX_STOP       = (1 <<  0),
	CTX_START      = (1 <<  1),
	OPT_BACKGROUND = (1 <<  2), // -b
	OPT_QUIET      = (1 <<  3), // -q
	OPT_TEST       = (1 <<  4), // -t
	OPT_MAKEPID    = (1 <<  5), // -m
	OPT_a          = (1 <<  6), // -a
	OPT_n          = (1 <<  7), // -n
	OPT_s          = (1 <<  8), // -s
	OPT_u          = (1 <<  9), // -u
	OPT_c          = (1 << 10), // -c
	OPT_x          = (1 << 11), // -x
	OPT_p          = (1 << 12), // -p
	OPT_OKNODO     = (1 << 13) * ENABLE_FEATURE_START_STOP_DAEMON_FANCY, // -o
	OPT_VERBOSE    = (1 << 14) * ENABLE_FEATURE_START_STOP_DAEMON_FANCY, // -v
	OPT_NICELEVEL  = (1 << 15) * ENABLE_FEATURE_START_STOP_DAEMON_FANCY, // -N
};
#define QUIET (option_mask32 & OPT_QUIET)
#define TEST  (option_mask32 & OPT_TEST)

struct globals {
	struct pid_list *found_procs;
	char *userspec;
	char *cmdname;
	char *execname;
	char *pidfile;
	char *execname_cmpbuf;
	unsigned execname_sizeof;
	int user_id;
	smallint signal_nr;
} FIX_ALIASING;
#define G (*(struct globals*)&bb_common_bufsiz1)
#define userspec          (G.userspec            )
#define cmdname           (G.cmdname             )
#define execname          (G.execname            )
#define pidfile           (G.pidfile             )
#define user_id           (G.user_id             )
#define signal_nr         (G.signal_nr           )
#define INIT_G() do { \
	user_id = -1; \
	signal_nr = 15; \
} while (0)

/*
 * start-stop-daemon has a private PID-file writer. Keep the identity of the
 * inode it publishes so its failure paths never use libbb's unrelated,
 * generic write_pidfile() bookkeeping.
 */
static dev_t start_stop_daemon_pidfile_dev;
static ino_t start_stop_daemon_pidfile_ino;
static int start_stop_daemon_pidfile_identity_valid;

#ifdef OLDER_VERSION_OF_X
/* -x,--exec EXECUTABLE
 * Look for processes with matching /proc/$PID/exe.
 * Match is performed using device+inode.
 */
static int pid_is_exec(pid_t pid)
{
	struct stat st;
	char buf[sizeof("/proc/%u/exe") + sizeof(int)*3];

	sprintf(buf, "/proc/%u/exe", (unsigned)pid);
	if (stat(buf, &st) < 0)
		return 0;
	if (st.st_dev == execstat.st_dev
	 && st.st_ino == execstat.st_ino)
		return 1;
	return 0;
}
#endif

static ssize_t start_stop_daemon_read_proc_file(pid_t pid, const char *name,
                                               void *buffer, size_t size)
{
	char path[64];
	int path_length, fd, saved_error = 0;
	int close_status, close_error;
	ssize_t bytes;

	if (pid <= 0 || !name || !buffer || size == 0) {
		errno = EINVAL;
		return -1;
	}
	path_length = snprintf(path, sizeof(path), "/proc/%u/%s", (unsigned)pid, name);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	fd = procps_open_with_retry(path, O_RDONLY);
	if (fd < 0) {
		if (errno == 0)
			errno = EIO;
		return -1;
	}
	bytes = procps_read_with_retry(fd, buffer, size);
	if (bytes < 0)
		saved_error = errno ? errno : EIO;
	close_status = close(fd);
	close_error = errno ? errno : EIO;
	if (saved_error == 0 && close_status != 0)
		saved_error = close_error;
	if (saved_error != 0) {
		errno = saved_error;
		return -1;
	}
	errno = 0;
	return bytes;
}

static int pid_is_exec(pid_t pid)
{
	ssize_t bytes;
	char buf[sizeof("/proc/%u/cmdline") + sizeof(int)*3];
	char *procname, *exelink, *verified_exelink;
	int match, error, stable_match;

	procname = buf + sprintf(buf, "/proc/%u/exe", (unsigned)pid) - 3;
	exelink = xmalloc_readlink(buf);
	if (exelink) {
		/*
		 * execve() preserves PID start_time. Re-read /proc/PID/exe even
		 * when the first path is not a match, or a process changing into
		 * the requested executable could be missed during this scan.
		 */
		verified_exelink = xmalloc_readlink(buf);
		if (!verified_exelink) {
			error = errno ? errno : EIO;
			free(exelink);
			if (error == ENOENT || error == ESRCH) {
				errno = 0;
				return 0;
			}
			errno = error;
			return -1;
		}
		stable_match = start_stop_daemon_exec_path_snapshot_result(
			exelink, verified_exelink, execname);
		error = errno;
		free(exelink);
		free(verified_exelink);
		if (stable_match < 0) {
			errno = error ? error : EIO;
			return -1;
		}
		if (stable_match == 1) {
			errno = 0;
			return 1;
		}
		errno = 0;
	} else {
		error = errno ? errno : EIO;
		if (error != ENOENT && error != ESRCH) {
			errno = error;
			return -1;
		}
		if (error == ESRCH) {
			errno = 0;
			return 0;
		}
		/* ENOENT may be a kernel thread without an executable image. */
	}

	strcpy(procname, "cmdline");
	bytes = start_stop_daemon_read_proc_file(pid, "cmdline",
	                                         G.execname_cmpbuf,
	                                         G.execname_sizeof);
	if (bytes < 0) {
		error = errno ? errno : EIO;
		if (error == ENOENT || error == ESRCH) {
			errno = 0;
			return 0;
		}
		errno = error;
		return -1;
	}
	match = start_stop_daemon_exec_cmdline_snapshot_result(
		G.execname_cmpbuf, (size_t)bytes, G.execname_sizeof, execname);
	if (match < 0)
		return -1;
	return match;
}

static int start_stop_daemon_read_comm(pid_t pid, char *buf,
                                            size_t buf_size, const char **comm)
{
	ssize_t bytes;
	char *p, *pe;
	int error;

	if (!buf || !comm || buf_size < 2U) {
		errno = EINVAL;
		return -1;
	}
	bytes = start_stop_daemon_read_proc_file(pid, "stat", buf, buf_size - 1U);
	if (bytes < 0) {
		error = errno ? errno : EIO;
		if (start_stop_daemon_pid_metadata_result(error) == 0) {
			errno = 0;
			return 0;
		}
		errno = error;
		return -1;
	}
	if (bytes == 0) {
		errno = EPROTO;
		return -1;
	}
	buf[bytes] = '\0';
	p = strchr(buf, '(');
	if (!p) {
		errno = EPROTO;
		return -1;
	}
	pe = strrchr(++p, ')');
	if (!pe) {
		errno = EPROTO;
		return -1;
	}
	*pe = '\0';
	/*
	 * A full-width comm may be a truncated longer name. If the requested
	 * name is also full width, the match is ambiguous and must fail closed.
	 */
	{
		int name_length_status = start_stop_daemon_name_comm_length_result(
			strlen(p), strlen(cmdname), COMM_LEN - 1U);

		if (name_length_status < 0)
			return name_length_status;
	}
	*comm = p;
	errno = 0;
	return 1;
}

static int pid_is_name(pid_t pid)
{
	char buf[32], verified_buf[32];
	const char *comm, *verified_comm;
	int status;

	status = start_stop_daemon_read_comm(pid, buf, sizeof(buf), &comm);
	if (status <= 0)
		return status;
	/*
	 * Read twice even for an initial non-match: execve() preserves PID
	 * start_time but may change a nonmatching comm into the requested name.
	 */
status = start_stop_daemon_read_comm(
		pid, verified_buf, sizeof(verified_buf), &verified_comm);
	if (status <= 0)
		return status;
	return start_stop_daemon_name_snapshot_result(comm, verified_comm, cmdname);
}

static int pid_is_user(pid_t pid)
{
	struct stat sb, verified_sb;
	char buf[sizeof("/proc/") + sizeof(int)*3];
	int error;

	sprintf(buf, "/proc/%u", (unsigned)pid);
	if (stat(buf, &sb) != 0) {
		error = errno ? errno : EIO;
		if (start_stop_daemon_pid_metadata_result(error) == 0) {
			errno = 0;
			return 0;
		}
		errno = error;
		return -1;
	}
	/* Effective UID can change without changing PID start_time. */
	if (stat(buf, &verified_sb) != 0) {
		error = errno ? errno : EIO;
		if (start_stop_daemon_pid_metadata_result(error) == 0) {
			errno = 0;
			return 0;
		}
		errno = error;
		return -1;
	}
	return start_stop_daemon_user_snapshot_result(
		sb.st_uid, verified_sb.st_uid, (uid_t)user_id);
}

static int pid_matches_options(pid_t pid)
{
	int status;

	if (execname) {
		status = pid_is_exec(pid);
		if (status <= 0)
			return status;
	}
	if (cmdname) {
		status = pid_is_name(pid);
		if (status <= 0)
			return status;
	}
	if (userspec) {
		status = pid_is_user(pid);
		if (status <= 0)
			return status;
	}
	errno = 0;
	return 1;
}

static int check(pid_t pid)
{
	struct pid_list *p;
	unsigned long long start_time;
	int status, match_status, generation_status;

	if (pid <= 0) {
		errno = EINVAL;
		return -1;
	}
	status = procps_read_pid_start_time((unsigned int)pid, &start_time);
	if (status <= 0)
		return status;
	/* Capture errno after all match predicates have completed. */
	match_status = pid_matches_options(pid);
	status = start_stop_daemon_match_result(match_status, errno);
	if (status != 1)
		return status;
	generation_status = procps_pid_generation_is_current(
		(unsigned int)pid, start_time);
	status = start_stop_daemon_pid_generation_result(generation_status, errno);
	if (status != 1) {
		if (status < 0 && errno == 0)
			errno = EIO;
		return status;
	}
	p = xmalloc(sizeof(*p));
	p->next = G.found_procs;
	p->pid = pid;
	p->start_time = start_time;
	G.found_procs = p;
	return 1;
}

/* Revalidate each requested match predicate and the original PID generation. */
static int check_candidate(const struct pid_list *candidate)
{
	int status, match_status, generation_status;

	/* Capture errno after all match predicates have completed. */
	match_status = pid_matches_options(candidate->pid);
	status = start_stop_daemon_match_result(match_status, errno);
	if (status != 1)
		return status;
	generation_status = procps_pid_generation_is_current(
		(unsigned int)candidate->pid, candidate->start_time);
	status = start_stop_daemon_pid_generation_result(generation_status, errno);
	if (status < 0 && errno == 0)
		errno = EIO;
	return status;
}


static void start_stop_daemon_remove_pidfile(const char *path)
{
	int saved_error = errno;

	if (wrote_pidfile) {
		wrote_pidfile = 0;
		if (start_stop_daemon_pidfile_identity_valid)
			(void)bb_pidfile_unlink_if_same(
				path, start_stop_daemon_pidfile_dev,
				start_stop_daemon_pidfile_ino);
	}
	start_stop_daemon_pidfile_identity_valid = 0;
	start_stop_daemon_pidfile_dev = 0;
	start_stop_daemon_pidfile_ino = 0;
	errno = saved_error;
}


static void start_stop_daemon_write_pidfile(const char *path)
{
	int fd, saved_error = 0, target_result;
	ssize_t written;
	size_t length;
	char *end;
	char buf[sizeof(int)*3 + 2];
	struct stat sb;

	if (!path) {
		errno = EINVAL;
		bb_perror_msg_and_die("open pidfile");
	}
	wrote_pidfile = 0;
	start_stop_daemon_pidfile_identity_valid = 0;
	start_stop_daemon_pidfile_dev = 0;
	start_stop_daemon_pidfile_ino = 0;
	fd = open(path, start_stop_daemon_pidfile_open_flags(), 0644);
	if (fd < 0)
		bb_perror_msg_and_die("open pidfile %s", path);

	if (fstat(fd, &sb) != 0) {
		saved_error = errno ? errno : EIO;
	} else {
		target_result = start_stop_daemon_pidfile_write_target_result(
			S_ISREG(sb.st_mode), sb.st_uid == geteuid(),
			sb.st_nlink == 1, (sb.st_mode & 022) != 0);
		if (target_result < 0) {
			saved_error = errno ? errno : EPERM;
		} else if (target_result == 0) {
			if (bb_pidfile_path_is_same(path, sb.st_dev, sb.st_ino) != 0) {
				saved_error = errno ? errno : ESTALE;
			} else if (ftruncate(fd, 0) != 0) {
				saved_error = errno ? errno : EIO;
			} else {
				start_stop_daemon_pidfile_dev = sb.st_dev;
				start_stop_daemon_pidfile_ino = sb.st_ino;
				start_stop_daemon_pidfile_identity_valid = 1;
				wrote_pidfile = 1;
				end = utoa_to_buf(getpid(), buf, sizeof(buf));
				*end = '\n';
				length = (size_t)(end - buf) + 1U;
				errno = 0;
				written = full_write(fd, buf, length);
				if (start_stop_daemon_pidfile_write_result(
						(long)written, (long)length, errno) != 0)
					saved_error = errno;
			}
		}
	}
	if (close(fd) != 0 && saved_error == 0)
		saved_error = errno ? errno : EIO;
	if (saved_error != 0) {
		if (wrote_pidfile)
			start_stop_daemon_remove_pidfile(path);
		errno = saved_error;
		bb_perror_msg_and_die("write pidfile %s", path);
	}
}


static FILE *start_stop_daemon_open_pidfile(const char *path)
{
	int fd, saved_error;
	FILE *file;

	if (!path) {
		errno = EINVAL;
		return NULL;
	}
	fd = open(path, start_stop_daemon_pidfile_read_flags());
	if (fd < 0)
		return NULL;
	file = fdopen(fd, "r");
	if (file)
		return file;
	saved_error = errno ? errno : EIO;
	close(fd);
	errno = saved_error;
	return NULL;
}

static int start_stop_daemon_read_pidfile(FILE *file, unsigned int *pid)
{
	char contents[64];
	size_t length = 0;
	int ch, saved_error = 0, file_result;
	struct stat sb;

	if (!file || !pid) {
		if (file)
			fclose(file);
		errno = EINVAL;
		return -1;
	}
	if (fstat(fileno(file), &sb) != 0) {
		file_result = start_stop_daemon_pidfile_file_result(
			0, errno ? errno : EIO);
	} else {
		file_result = start_stop_daemon_pidfile_file_result(
			S_ISREG(sb.st_mode), 0);
	}
	if (file_result != 0) {
		if (file_result < 0)
			saved_error = errno;
		if (fclose(file) != 0 && saved_error == 0)
			saved_error = errno ? errno : EIO;
		if (saved_error != 0) {
			errno = saved_error;
			return -1;
		}
		return 1; /* Preserve non-regular targets such as /dev/null. */
	}
	for (;;) {
		errno = 0;
		ch = fgetc(file);
		if (ch == EOF) {
			if (ferror(file))
				saved_error = errno ? errno : EIO;
			break;
		}
		if (length == sizeof(contents)) {
			saved_error = EOVERFLOW;
			break;
		}
		contents[length++] = (char)ch;
	}
	if (fclose(file) != 0 && saved_error == 0)
		saved_error = errno ? errno : EIO;
	if (saved_error != 0) {
		errno = saved_error;
		return -1;
	}
	return start_stop_daemon_pidfile_parse(contents, length, pid);
}

static void do_pidfile(void)
{
	FILE *f;
	unsigned int pid;
	int status;

	f = start_stop_daemon_open_pidfile(pidfile);
	if (f) {
		status = start_stop_daemon_read_pidfile(f, &pid);
		if (status < 0)
			bb_perror_msg_and_die("can't read pidfile %s", pidfile);
		if (status == 0) {
			status = check((pid_t)pid);
			if (status < 0)
				bb_perror_msg_and_die("can't inspect pidfile process %s", pidfile);
		}
	} else if (errno != ENOENT) {
		bb_perror_msg_and_die("open pidfile %s", pidfile);
	}
}

static void do_procinit(void)
{
	DIR *procdir;
	struct dirent *entry;
	unsigned long parsed_pid;
	char *end;
	int non_init_pid_seen = 0;
	int scan_error = 0;
	int entry_status, check_status;

	if (pidfile) {
		do_pidfile();
		return;
	}

	procdir = xopendir("/proc");
	for (;;) {
		entry_status = start_stop_daemon_readdir_next(procdir, &entry);
		if (entry_status == 0)
			break;
		if (entry_status < 0) {
			scan_error = errno ? errno : EIO;
			break;
		}

		errno = 0;
		parsed_pid = bb_strtou(entry->d_name, &end, 10);
		if (errno != 0 || end == entry->d_name || *end != '\0' ||
		    parsed_pid == 0 || parsed_pid > INT_MAX)
			continue;
		if (procps_pidlist_inventory_counts_pid((pid_t)parsed_pid, getpid()))
			non_init_pid_seen = 1;
		check_status = check((pid_t)parsed_pid);
		if (check_status < 0) {
			scan_error = errno ? errno : EIO;
			break;
		}
	}

	if (closedir(procdir) != 0 && scan_error == 0)
		scan_error = errno ? errno : EIO;
	if (!start_stop_daemon_inventory_is_complete(scan_error, non_init_pid_seen)) {
		if (scan_error == 0)
			bb_error_msg_and_die("nothing in /proc - not mounted?");
		errno = scan_error;
		bb_perror_msg_and_die("can't scan /proc");
	}
}

static int do_stop(void)
{
	char *what;
	struct pid_list *p;
	int killed = 0;
	int identity_status, generation_result, saved_error;
	int stop_error = 0;

	if (cmdname) {
		if (ENABLE_FEATURE_CLEAN_UP) what = xstrdup(cmdname);
		if (!ENABLE_FEATURE_CLEAN_UP) what = cmdname;
	} else if (execname) {
		if (ENABLE_FEATURE_CLEAN_UP) what = xstrdup(execname);
		if (!ENABLE_FEATURE_CLEAN_UP) what = execname;
	} else if (pidfile) {
		what = xasprintf("process in pidfile '%s'", pidfile);
	} else if (userspec) {
		what = xasprintf("process(es) owned by '%s'", userspec);
	} else {
		bb_error_msg_and_die("internal error, please report");
	}

	if (!G.found_procs) {
		if (!QUIET)
			printf("no %s found; none killed\n", what);
		killed = START_STOP_DAEMON_STOP_NO_MATCH;
		goto ret;
	}

	/* Complete the identity preflight before the first signal. */
	for (p = G.found_procs; p; p = p->next) {
		identity_status = check_candidate(p);
		generation_result = identity_status;
		if (generation_result == 0) {
			p->pid = 0;
			continue;
		}
		if (generation_result < 0) {
			saved_error = errno ? errno : EIO;
			errno = saved_error;
			bb_perror_msg("cannot verify process %u before stop",
			              (unsigned)p->pid);
			killed = START_STOP_DAEMON_STOP_ERROR;
			goto ret;
		}
	}

	/* Recheck each requested match and PID generation immediately before kill(2). */
	for (p = G.found_procs; p; p = p->next) {
		if (p->pid == 0)
			continue;
		identity_status = check_candidate(p);
		generation_result = identity_status;
		if (generation_result == 0) {
			p->pid = 0;
			continue;
		}
		if (generation_result < 0) {
			saved_error = errno ? errno : EIO;
			errno = saved_error;
			bb_perror_msg("cannot verify process %u before stop",
			              (unsigned)p->pid);
			killed = START_STOP_DAEMON_STOP_ERROR;
			goto ret;
		}
		if (kill(p->pid, TEST ? 0 : signal_nr) == 0) {
			killed++;
		} else {
			saved_error = errno ? errno : EIO;
			if (saved_error == ESRCH) {
				p->pid = 0;
				errno = 0;
				continue;
			}
			errno = saved_error;
			bb_perror_msg("warning: killing process %u", (unsigned)p->pid);
			p->pid = 0;
			stop_error = start_stop_daemon_stop_record_error(
				stop_error, saved_error);
			if (TEST) {
				killed = START_STOP_DAEMON_STOP_ERROR;
				goto ret;
			}
		}
	}
	killed = start_stop_daemon_stop_result(killed, stop_error);
	if (killed == START_STOP_DAEMON_STOP_ERROR)
		goto ret;
	if (!QUIET && killed) {
		printf("stopped %s (pid", what);
		for (p = G.found_procs; p; p = p->next)
			if (p->pid)
				printf(" %u", (unsigned)p->pid);
		puts(")");
	}
 ret:
	if (ENABLE_FEATURE_CLEAN_UP)
		free(what);
	return killed;
}


/* Return only a candidate whose original process generation still exists. */
static struct pid_list *find_current_proc(void)
{
	struct pid_list *p;
	int result;

	for (p = G.found_procs; p; p = p->next) {
		result = check_candidate(p);
		if (result > 0)
			return p;
		if (result < 0)
			bb_perror_msg_and_die("cannot verify process %u before start",
			                      (unsigned)p->pid);
	}
	return NULL;
}

#if ENABLE_FEATURE_START_STOP_DAEMON_LONG_OPTIONS
static const char start_stop_daemon_longopts[] ALIGN1 =
	"stop\0"         No_argument       "K"
	"start\0"        No_argument       "S"
	"background\0"   No_argument       "b"
	"quiet\0"        No_argument       "q"
	"test\0"         No_argument       "t"
	"make-pidfile\0" No_argument       "m"
#if ENABLE_FEATURE_START_STOP_DAEMON_FANCY
	"oknodo\0"       No_argument       "o"
	"verbose\0"      No_argument       "v"
	"nicelevel\0"    Required_argument "N"
#endif
	"startas\0"      Required_argument "a"
	"name\0"         Required_argument "n"
	"signal\0"       Required_argument "s"
	"user\0"         Required_argument "u"
	"chuid\0"        Required_argument "c"
	"exec\0"         Required_argument "x"
	"pidfile\0"      Required_argument "p"
#if ENABLE_FEATURE_START_STOP_DAEMON_FANCY
	"retry\0"        Required_argument "R"
#endif
	;
#endif

int start_stop_daemon_main(int argc, char **argv) MAIN_EXTERNALLY_VISIBLE;
int start_stop_daemon_main(int argc UNUSED_PARAM, char **argv)
{
	unsigned opt;
	char *signame;
	char *startas;
	char *chuid;
	struct pid_list *already_running;
	struct bb_uidgid_t ugid = { -1, -1 };
#if ENABLE_FEATURE_START_STOP_DAEMON_FANCY
	int nicelevel = 0;
#endif
#ifdef OLDER_VERSION_OF_X
	struct stat execstat;
#endif
#if ENABLE_FEATURE_START_STOP_DAEMON_FANCY
//	char *retry_arg = NULL;
//	int retries = -1;
	char *opt_N;
#endif

	INIT_G();

#if ENABLE_FEATURE_START_STOP_DAEMON_LONG_OPTIONS
	applet_long_options = start_stop_daemon_longopts;
#endif

	/* -K or -S is required; they are mutually exclusive */
	/* -p is required if -m is given */
	/* -xpun (at least one) is required if -K is given */
	/* -xa (at least one) is required if -S is given */
	/* -q turns off -v */
	opt_complementary = "K:S:K--S:S--K:m?p:K?xpun:S?xa"
		IF_FEATURE_START_STOP_DAEMON_FANCY("q-v");
	opt = getopt32(argv, "KSbqtma:n:s:u:c:x:p:"
		IF_FEATURE_START_STOP_DAEMON_FANCY("ovN:R:"),
		&startas, &cmdname, &signame, &userspec, &chuid, &execname, &pidfile
		IF_FEATURE_START_STOP_DAEMON_FANCY(,&opt_N)
		/* We accept and ignore -R <param> / --retry <param> */
		IF_FEATURE_START_STOP_DAEMON_FANCY(,NULL)
	);

	if (opt & OPT_s) {
		signal_nr = get_signum(signame);
		if (signal_nr < 0) bb_show_usage();
	}

	if (!(opt & OPT_a))
		startas = execname;
	if (!execname) /* in case -a is given and -x is not */
		execname = startas;
	if (execname) {
		G.execname_sizeof = strlen(execname) + 1;
		G.execname_cmpbuf = xmalloc(G.execname_sizeof + 1);
	}

//	IF_FEATURE_START_STOP_DAEMON_FANCY(
//		if (retry_arg)
//			retries = xatoi_positive(retry_arg);
//	)
	//argc -= optind;
	argv += optind;

	if (userspec) {
		user_id = bb_strtou(userspec, NULL, 10);
		if (errno)
			user_id = xuname2uid(userspec);
	}
	/* Both start and stop need to know current processes */
	do_procinit();

	if (opt & CTX_STOP) {
		int i = do_stop();
		return start_stop_daemon_stop_exit_status(i, !!(opt & OPT_OKNODO));
	}

	already_running = find_current_proc();
	if (already_running) {
		if (!QUIET)
			printf("%s is already running\n%u\n", execname,
			       (unsigned)already_running->pid);
		return !(opt & OPT_OKNODO);
	}

#ifdef OLDER_VERSION_OF_X
	if (execname)
		xstat(execname, &execstat);
#endif

	*--argv = startas;
	/*
	 * Validate start-only arguments before backgrounding so the parent can
	 * report malformed --chuid/--nicelevel values to its caller.
	 */
	if (opt & OPT_c)
		parse_chown_usergroup_or_die(&ugid, chuid);
#if ENABLE_FEATURE_START_STOP_DAEMON_FANCY
	if (opt & OPT_NICELEVEL)
		nicelevel = xatoi_range(opt_N, INT_MIN/2, INT_MAX/2);
#endif

	if (opt & OPT_BACKGROUND) {
#if BB_MMU
		bb_daemonize(DAEMON_DEVNULL_STDIO + DAEMON_CLOSE_EXTRA_FDS);
		/* DAEMON_DEVNULL_STDIO is superfluous -
		 * it's always done by bb_daemonize() */
#else
		pid_t pid = xvfork();
		if (pid != 0) {
			/* parent */
			/* why _exit? the child may have changed the stack,
			 * so "return 0" may do bad things */
			_exit(EXIT_SUCCESS);
		}
		/* Child */
		setsid(); /* detach from controlling tty */
		/* Redirect stdio to /dev/null, close extra FDs.
		 * We do not actually daemonize because of DAEMON_ONLY_SANITIZE */
		bb_daemonize_or_rexec(DAEMON_DEVNULL_STDIO
			+ DAEMON_CLOSE_EXTRA_FDS
			+ DAEMON_ONLY_SANITIZE,
			NULL /* argv, unused */ );
#endif
	}
	if (opt & OPT_MAKEPID)
		start_stop_daemon_write_pidfile(pidfile);
	if (opt & OPT_c) {
		struct passwd *passwd_entry = NULL;
		const char *group_user = NULL;
		gid_t group_id = ugid.gid;

		if (ugid.uid != (uid_t) -1) {
			passwd_entry = getpwuid(ugid.uid);
			if (passwd_entry) {
				group_user = passwd_entry->pw_name;
				if (group_id == (gid_t) -1)
					group_id = passwd_entry->pw_gid;
			}
		}
		if (start_stop_daemon_chuid_requires_group_reset(
			    ugid.uid, group_id, geteuid(), getegid())) {
			if (start_stop_daemon_prepare_supplementary_groups(
				    group_user, group_id, initgroups, setgroups) != 0) {
				int saved_error = errno ? errno : EIO;
				start_stop_daemon_remove_pidfile(pidfile);
				errno = saved_error;
				bb_perror_msg_and_die("set supplementary groups");
			}
			/* Match change_identity(): close NSS group-database state before exec. */
			endgrent();
		}
		if (group_id != (gid_t) -1 && setgid(group_id) != 0) {
			int saved_error = errno ? errno : EIO;
			start_stop_daemon_remove_pidfile(pidfile);
			errno = saved_error;
			bb_perror_msg_and_die("setgid");
		}
		if (ugid.uid != (uid_t) -1 && setuid(ugid.uid) != 0) {
			int saved_error = errno ? errno : EIO;
			start_stop_daemon_remove_pidfile(pidfile);
			errno = saved_error;
			bb_perror_msg_and_die("setuid");
		}
	}
#if ENABLE_FEATURE_START_STOP_DAEMON_FANCY
	if (opt & OPT_NICELEVEL) {
		int current_priority, prio, priority_error;

		/* A nice value of -1 is valid, so clear errno before the call. */
		errno = 0;
		current_priority = getpriority(PRIO_PROCESS, 0);
		priority_error = start_stop_daemon_getpriority_error(
			current_priority, errno);
		if (priority_error != 0) {
			start_stop_daemon_remove_pidfile(pidfile);
			errno = priority_error;
			bb_perror_msg_and_die("getpriority");
		}

		prio = current_priority + nicelevel;
		if (setpriority(PRIO_PROCESS, 0, prio) < 0) {
			int saved_error = errno ? errno : EIO;
			start_stop_daemon_remove_pidfile(pidfile);
			errno = saved_error;
			bb_perror_msg_and_die("setpriority(%d)", prio);
		}
	}
#endif
	execvp(startas, argv);
	{
		int saved_error = errno ? errno : EIO;
		start_stop_daemon_remove_pidfile(pidfile);
		errno = saved_error;
	}
	bb_perror_msg_and_die("can't execute '%s'", startas);
}
