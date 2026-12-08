/* vi: set sw=4 ts=4: */
/*
 * Mini pgrep/pkill implementation for busybox
 *
 * Copyright (C) 2007 Loic Grenie <loic.grenie@gmail.com>
 *
 * Licensed under GPLv2 or later, see file LICENSE in this source tree.
 */

//usage:#define pgrep_trivial_usage
//usage:       "[-flnovx] [-s SID|-P PPID|PATTERN]"
//usage:#define pgrep_full_usage "\n\n"
//usage:       "Display process(es) selected by regex PATTERN\n"
//usage:     "\n	-l	Show command name too"
//usage:     "\n	-f	Match against entire command line"
//usage:     "\n	-n	Show the newest process only"
//usage:     "\n	-o	Show the oldest process only"
//usage:     "\n	-v	Negate the match"
//usage:     "\n	-x	Match whole name (not substring)"
//usage:     "\n	-s	Match session ID (0 for current)"
//usage:     "\n	-P	Match parent process ID"
//usage:
//usage:#define pkill_trivial_usage
//usage:       "[-l|-SIGNAL] [-fnovx] [-s SID|-P PPID|PATTERN]"
//usage:#define pkill_full_usage "\n\n"
//usage:       "Send a signal to process(es) selected by regex PATTERN\n"
//usage:     "\n	-l	List all signals"
//usage:     "\n	-f	Match against entire command line"
//usage:     "\n	-n	Signal the newest process only"
//usage:     "\n	-o	Signal the oldest process only"
//usage:     "\n	-v	Negate the match"
//usage:     "\n	-x	Match whole name (not substring)"
//usage:     "\n	-s	Match session ID (0 for current)"
//usage:     "\n	-P	Match parent process ID"

#include "libbb.h"
#include "xregex.h"
#include "../libbb/procps_io_policy.h"
#include "../libbb/procps_stat_policy.h"

/* Idea taken from kill.c */
#define pgrep (ENABLE_PGREP && applet_name[1] == 'g')
#define pkill (ENABLE_PKILL && applet_name[1] == 'k')

enum {
	/* "vlfxons:P:" */
	OPTBIT_V = 0, /* must be first, we need OPT_INVERT = 0/1 */
	OPTBIT_L,
	OPTBIT_F,
	OPTBIT_X,
	OPTBIT_O,
	OPTBIT_N,
	OPTBIT_S,
	OPTBIT_P,
};

#define OPT_INVERT	(opt & (1 << OPTBIT_V))
#define OPT_LIST	(opt & (1 << OPTBIT_L))
#define OPT_FULL	(opt & (1 << OPTBIT_F))
#define OPT_ANCHOR	(opt & (1 << OPTBIT_X))
#define OPT_FIRST	(opt & (1 << OPTBIT_O))
#define OPT_LAST	(opt & (1 << OPTBIT_N))
#define OPT_SID		(opt & (1 << OPTBIT_S))
#define OPT_PPID	(opt & (1 << OPTBIT_P))

struct pgrep_pid_candidate {
	pid_t pid;
	unsigned long start_time;
};

/* Read a fresh stat generation with bounded EINTR retries. */
static int pgrep_read_pid_start_time(unsigned int pid,
				     unsigned long *start_time)
{
	char path[32];
	char record[4096];
	int path_length, fd, saved_error = 0;
	int close_status, close_error;
	ssize_t length;

	path_length = snprintf(path, sizeof(path), "/proc/%u/stat", pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		errno = ENAMETOOLONG;
		return -1;
	}
	fd = procps_open_with_retry(path, O_RDONLY);
	if (fd < 0) {
		saved_error = errno ? errno : EIO;
		if (saved_error == ENOENT || saved_error == ESRCH) {
			errno = 0; /* normal PID-exit race, not a scan error */
			return 0;
		}
		errno = saved_error;
		return -1;
	}

	length = procps_read_with_retry(fd, record, sizeof(record) - 1U);
	if (length < 0)
		saved_error = errno ? errno : EIO;
	else if (length == 0)
		saved_error = EPROTO;
	else if ((size_t)length == sizeof(record) - 1U)
		saved_error = EOVERFLOW;

	close_status = close(fd);
	close_error = errno;
	if (saved_error == 0 && close_status != 0)
		saved_error = close_error ? close_error : EIO;
	if (saved_error != 0) {
		errno = saved_error;
		if (saved_error == ENOENT || saved_error == ESRCH) {
			errno = 0; /* normal PID-exit race, not a scan error */
			return 0;
		}
		return -1;
	}
	if (!procps_stat_pid_start_time(record, (size_t)length, pid,
					start_time)) {
		errno = EPROTO;
		return -1;
	}
	errno = 0; /* successful identity checks must not poison procps EOF checks */
	return 1;
}

static int pgrep_pid_generation_is_current(unsigned int pid,
					   unsigned long expected_start_time)
{
	unsigned long current_start_time;
	int status = pgrep_read_pid_start_time(pid, &current_start_time);

	if (status <= 0)
		return status;
	if (current_start_time != expected_start_time) {
		errno = EAGAIN;
		return -1;
	}
	return 1;
}

static void act(unsigned pid, char *cmd, int signo)
{
	if (pgrep) {
		if (option_mask32 & (1 << OPTBIT_L)) /* OPT_LIST */
			printf("%u %s\n", pid, cmd);
		else
			printf("%u\n", pid);
	} else
		kill(pid, signo);
}

int pgrep_main(int argc, char **argv) MAIN_EXTERNALLY_VISIBLE;
int pgrep_main(int argc UNUSED_PARAM, char **argv)
{
	unsigned pid;
	int signo;
	unsigned opt;
	int scan_mask;
	int matched_pid;
	int scan_error;
	int pending_count;
	int i;
	int identity_error;
	int last_pid;
	int last_generation_valid;
	unsigned long last_start_time;
	struct pgrep_pid_candidate *pending_pids;
	int sid2match, ppid2match;
	char *cmd_last;
	procps_status_t *proc;
	/* These are initialized to 0 */
	struct {
		regex_t re_buffer;
		regmatch_t re_match[1];
	} Z;
#define re_buffer (Z.re_buffer)
#define re_match  (Z.re_match )

	memset(&Z, 0, sizeof(Z));

	/* Parse -SIGNAL for pkill. Must be first option, if present */
	signo = SIGTERM;
	if (pkill && argv[1] && argv[1][0] == '-') {
		int temp = get_signum(argv[1]+1);
		if (temp != -1) {
			signo = temp;
			argv++;
		}
	}

	/* Parse remaining options */
	ppid2match = -1;
	sid2match = -1;
	opt_complementary = "s+:P+"; /* numeric opts */
	opt = getopt32(argv, "vlfxons:P:", &sid2match, &ppid2match);
	argv += optind;

	if (pkill && OPT_LIST) { /* -l: print the whole signal list */
		print_signames();
		return 0;
	}

	pid = getpid();
	if (sid2match == 0)
		sid2match = getsid(pid);

	scan_mask = PSSCAN_COMM | PSSCAN_ARGV0;
	if (OPT_FULL)
		scan_mask |= PSSCAN_ARGVN;
	if (pkill)
		scan_mask |= PSSCAN_START_TIME;

	/* One pattern is required, if no -s and no -P */
	if ((sid2match & ppid2match) < 0 && (!argv[0] || argv[1]))
		bb_show_usage();

	if (argv[0])
		xregcomp(&re_buffer, argv[0], OPT_ANCHOR ? REG_EXTENDED : (REG_EXTENDED|REG_NOSUB));

	matched_pid = 0;
	pending_count = 0;
	pending_pids = NULL;
	identity_error = 0;
	last_pid = 0;
	last_start_time = 0;
	last_generation_valid = 1;
	cmd_last = NULL;
	proc = NULL;
	errno = 0;
	while ((proc = procps_scan(proc, scan_mask)) != NULL) {
		char *cmd;

		if (proc->pid == pid)
			continue;

		cmd = proc->argv0;
		if (!cmd) {
			cmd = proc->comm;
		} else {
			int i = proc->argv_len;
			while (--i >= 0) {
				if ((unsigned char)cmd[i] < ' ')
					cmd[i] = ' ';
			}
		}

		if (ppid2match >= 0 && ppid2match != proc->ppid)
			continue;
		if (sid2match >= 0  && sid2match != proc->sid)
			continue;

		/* NB: OPT_INVERT is always 0 or 1 */
		if (!argv[0]
		 || (regexec(&re_buffer, cmd, 1, re_match, 0) == 0 /* match found */
		    && (!OPT_ANCHOR || (re_match[0].rm_so == 0 && re_match[0].rm_eo == (regoff_t)strlen(cmd)))
		    ) ^ OPT_INVERT
		) {
			if (pkill && OPT_FIRST) {
				int identity_status = pgrep_pid_generation_is_current(
					proc->pid, proc->start_time);
				if (identity_status == 0)
					continue; /* the first candidate vanished before signalling */
				if (identity_status < 0) {
					identity_error = 1;
					free_procps_scan(proc);
					proc = NULL;
					break;
				}
			}
			matched_pid = proc->pid;
			if (OPT_LAST) {
				free(cmd_last);
				cmd_last = xstrdup(cmd);
				last_pid = proc->pid;
				last_start_time = proc->start_time;
				continue;
			}
			/* Keep PID generations private until the full scan completes. */
			if (pkill && !OPT_FIRST) {
				pending_pids = xrealloc_vector(pending_pids, 2, pending_count);
				pending_pids[pending_count].pid = proc->pid;
				pending_pids[pending_count].start_time = proc->start_time;
				pending_count++;
			} else {
				act(proc->pid, cmd, signo);
				if (OPT_FIRST) {
					free_procps_scan(proc);
					proc = NULL;
					break;
				}
			}
		}
	}

	/* Validate every staged PID before the first destructive action. */
	if (pkill && pending_count != 0 && !identity_error) {
		int kept = 0;
		for (i = 0; i < pending_count; i++) {
			int status = pgrep_pid_generation_is_current(
				pending_pids[i].pid, pending_pids[i].start_time);
			if (status == 0)
				continue;
			if (status < 0) {
				identity_error = 1;
				break;
			}
			pending_pids[kept++] = pending_pids[i];
		}
		pending_count = kept;
	}
	if (pkill && OPT_LAST && cmd_last && last_pid != 0 &&
	    !identity_error) {
		int status = pgrep_pid_generation_is_current(last_pid, last_start_time);
		if (status == 0)
			last_generation_valid = 0;
		else if (status < 0)
			identity_error = 1;
	}

	/* -n needs a complete inventory before selecting the newest PID.
	 * -o may stop early by definition once its first match is found. */
	if (identity_error || (errno != 0 && !(OPT_FIRST && matched_pid != 0))) {
		scan_error = errno ? errno : EIO;
		if (ENABLE_FEATURE_CLEAN_UP) {
			free(cmd_last);
			free(pending_pids);
		}
		errno = scan_error;
		bb_perror_msg("can't scan /proc");
		return EXIT_FAILURE;
	}

	if (cmd_last) {
		if (!pkill) {
			act(matched_pid, cmd_last, signo);
		} else if (last_generation_valid) {
			int status = pgrep_pid_generation_is_current(last_pid,
							      last_start_time);
			if (status > 0) {
				act(matched_pid, cmd_last, signo);
			} else if (status < 0) {
				scan_error = errno ? errno : EIO;
				bb_perror_msg("cannot validate newest PID before signal");
				if (ENABLE_FEATURE_CLEAN_UP) {
					free(cmd_last);
					free(pending_pids);
				}
				errno = scan_error;
				return EXIT_FAILURE;
			}
		}
		if (ENABLE_FEATURE_CLEAN_UP)
			free(cmd_last);
	}
	/* Recheck each process generation immediately before the signal. */
	for (i = 0; i < pending_count; i++) {
		int status = pgrep_pid_generation_is_current(
			pending_pids[i].pid, pending_pids[i].start_time);
		if (status == 0)
			continue;
		if (status < 0) {
			scan_error = errno ? errno : EIO;
			bb_perror_msg("cannot validate PID %u before signal",
				      (unsigned)pending_pids[i].pid);
			if (ENABLE_FEATURE_CLEAN_UP)
				free(pending_pids);
			errno = scan_error;
			return EXIT_FAILURE;
		}
		act(pending_pids[i].pid, NULL, signo);
	}
	if (ENABLE_FEATURE_CLEAN_UP)
		free(pending_pids);
	return matched_pid == 0; /* return 1 if no processes listed/signaled */
}
