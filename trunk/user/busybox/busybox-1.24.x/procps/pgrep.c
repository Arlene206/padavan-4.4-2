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

#include <stdlib.h>

#include "libbb.h"
#include "xregex.h"
#include "../libbb/procps_io_policy.h"
#include "../libbb/procps_stat_policy.h"
#include "pgrep_pid_policy.h"
#include "procps_pidlist_policy.h"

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
	unsigned long long start_time;
};

/* Keep pgrep/pkill allocation failures recoverable instead of using xrealloc. */
static void *
pgrep_pidlist_realloc(void *items, size_t bytes)
{
	return realloc(items, bytes);
}


#define PGREP_PROCFS_READ_SIZE 1024U

/* Read one PID-scoped procfs file with the same bounded EINTR policy as procps. */
static ssize_t pgrep_procfs_read_with_retry(int fd, void *buffer,
                                            size_t length, void *context)
{
	(void)context;
	return procps_read_with_retry(fd, buffer, length);
}

static int pgrep_read_procfs_file(pid_t pid, const char *name,
                                  char *buffer, size_t size,
                                  size_t *length)
{
	char path[64];
	int path_length, fd, saved_error = 0;
	int close_status, close_error;

	if (pid <= 0 || !name || !buffer || size < 2U || !length) {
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
		saved_error = errno ? errno : EIO;
		if (procps_scan_error_is_gone(saved_error)) {
			errno = 0;
			return 0;
		}
		errno = saved_error;
		return -1;
	}

	if (pgrep_pid_read_bounded_record_with(
			fd, buffer, size, length, pgrep_procfs_read_with_retry, NULL) != 0)
		saved_error = errno ? errno : EIO;
	close_status = close(fd);
	close_error = errno ? errno : EIO;
	if (saved_error == 0 && close_status != 0)
		saved_error = close_error;
	if (saved_error != 0) {
		if (procps_scan_error_is_gone(saved_error)) {
			errno = 0;
			return 0;
		}
		errno = saved_error;
		return -1;
	}

	errno = 0;
	return 1;
}

/*
 * PID start_time survives execve(). Re-read stat and cmdline around one
 * another, then require the original generation, stat identity and every
 * selected pgrep predicate to remain stable before authorizing kill(2).
 */
static int pgrep_candidate_matches_current(pid_t pid,
                                           unsigned long long expected_start_time,
                                           const char *pattern,
                                           regex_t *regex,
                                           int ppid2match, int sid2match,
                                           int invert, int anchor, int full)
{
	char stat_before[PGREP_PROCFS_READ_SIZE];
	char stat_middle[PGREP_PROCFS_READ_SIZE];
	char stat_after[PGREP_PROCFS_READ_SIZE];
	char cmdline_before[PGREP_PROCFS_READ_SIZE];
	char cmdline_after[PGREP_PROCFS_READ_SIZE];
	char comm_before[COMM_LEN], comm_middle[COMM_LEN], comm_after[COMM_LEN];
	char *command;
	regmatch_t match[1];
	size_t stat_before_length = 0, stat_middle_length = 0;
	size_t stat_after_length = 0, cmdline_before_length = 0;
	size_t cmdline_after_length = 0;
	unsigned int ppid_before, sid_before, ppid_middle, sid_middle;
	unsigned int ppid_after, sid_after;
	unsigned long long start_before, start_middle, start_after;
	int stat_before_status, cmdline_before_status;
	int stat_middle_status, cmdline_after_status, stat_after_status;
	int identity_matches, filters_match, pattern_matches;
	int error, i;

	stat_before_status = pgrep_read_procfs_file(pid, "stat", stat_before,
						   sizeof(stat_before),
						   &stat_before_length);
	if (stat_before_status != 1)
		return pgrep_pid_candidate_result(stat_before_status, 1, 1, 1, 1,
						  0, 0, errno);
	if (pgrep_stat_identity_parse(stat_before, stat_before_length,
				      (unsigned int)pid, comm_before,
				      sizeof(comm_before), &ppid_before,
				      &sid_before, &start_before) != 0)
		return -1;
	if (start_before != expected_start_time) {
		errno = 0;
		return 0;
	}

	cmdline_before_status = pgrep_read_procfs_file(pid, "cmdline",
						       cmdline_before,
						       sizeof(cmdline_before),
						       &cmdline_before_length);
	if (cmdline_before_status != 1)
		return pgrep_pid_candidate_result(1, cmdline_before_status, 1, 1, 1,
						  0, 0, errno);

	stat_middle_status = pgrep_read_procfs_file(pid, "stat", stat_middle,
						   sizeof(stat_middle),
						   &stat_middle_length);
	if (stat_middle_status != 1)
		return pgrep_pid_candidate_result(1, 1, stat_middle_status, 1, 1,
						  0, 0, errno);
	if (pgrep_stat_identity_parse(stat_middle, stat_middle_length,
				      (unsigned int)pid, comm_middle,
				      sizeof(comm_middle), &ppid_middle,
				      &sid_middle, &start_middle) != 0)
		return -1;

	cmdline_after_status = pgrep_read_procfs_file(pid, "cmdline",
						      cmdline_after,
						      sizeof(cmdline_after),
						      &cmdline_after_length);
	if (cmdline_after_status != 1)
		return pgrep_pid_candidate_result(1, 1, 1, cmdline_after_status, 1,
						  0, 0, errno);

	stat_after_status = pgrep_read_procfs_file(pid, "stat", stat_after,
						  sizeof(stat_after),
						  &stat_after_length);
	if (stat_after_status != 1)
		return pgrep_pid_candidate_result(1, 1, 1, 1, stat_after_status,
						  0, 0, errno);
	if (pgrep_stat_identity_parse(stat_after, stat_after_length,
				      (unsigned int)pid, comm_after,
				      sizeof(comm_after), &ppid_after,
				      &sid_after, &start_after) != 0)
		return -1;

	identity_matches = start_middle == expected_start_time &&
		start_after == expected_start_time &&
		start_before == start_middle && start_middle == start_after &&
		ppid_before == ppid_middle && ppid_middle == ppid_after &&
		sid_before == sid_middle && sid_middle == sid_after &&
		strcmp(comm_before, comm_middle) == 0 &&
		strcmp(comm_middle, comm_after) == 0 &&
		cmdline_before_length == cmdline_after_length &&
		memcmp(cmdline_before, cmdline_after, cmdline_before_length) == 0;

	command = comm_after;
	if (cmdline_after_length != 0) {
		if (full) {
			for (i = 0; (size_t)i < cmdline_after_length; ++i) {
				if ((unsigned char)cmdline_after[i] < ' ')
					cmdline_after[i] = ' ';
			}
		} else {
			cmdline_after[cmdline_after_length] = '\0';
		}
		command = cmdline_after;
	}

	filters_match = (ppid2match < 0 ||
			 ppid_after == (unsigned int)ppid2match) &&
			(sid2match < 0 || sid_after == (unsigned int)sid2match);
	if (filters_match && pattern) {
		pattern_matches = regexec(regex, command, 1, match, 0) == 0;
		if (pattern_matches && anchor)
			pattern_matches = match[0].rm_so == 0 &&
				match[0].rm_eo == (regoff_t)strlen(command);
		filters_match = pattern_matches ^ invert;
	}

	error = errno;
	return pgrep_pid_candidate_result(1, 1, 1, 1, 1,
					  identity_matches, filters_match, error);
}

static int act(unsigned pid, char *cmd, int signo)
{
	if (pgrep) {
		if (option_mask32 & (1 << OPTBIT_L)) /* OPT_LIST */
			printf("%u %s\n", pid, cmd);
		else
			printf("%u\n", pid);
		return 0;
	} else {
		int kill_status = kill(pid, signo);
		int kill_error = kill_status == 0 ? 0 : errno;

		return pgrep_pid_signal_result(kill_status, kill_error);
	}
}

int pgrep_main(int argc, char **argv) MAIN_EXTERNALLY_VISIBLE;
int pgrep_main(int argc UNUSED_PARAM, char **argv)
{
	unsigned pid;
	int signo;
	unsigned opt;
	int scan_mask;
	int matched_pid;
	int signaled_count;
	int scan_error;
	int non_init_pid_seen;
	int allocation_error;
	int pending_count;
	int i;
	int identity_error;
	int selected_pid;
	int selected_generation_valid;
	unsigned long long selected_start_time;
	struct pgrep_pid_candidate *pending_pids;
	struct pgrep_pid_candidate *grown_pending;
	int sid2match, ppid2match;
	char *selected_cmd;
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
	if (pkill || OPT_FIRST || OPT_LAST)
		scan_mask |= PSSCAN_START_TIME;

	/* One pattern is required, if no -s and no -P */
	if ((sid2match & ppid2match) < 0 && (!argv[0] || argv[1]))
		bb_show_usage();

	if (argv[0])
		xregcomp(&re_buffer, argv[0], OPT_ANCHOR ? REG_EXTENDED : (REG_EXTENDED|REG_NOSUB));

	matched_pid = 0;
	signaled_count = 0;
	pending_count = 0;
	pending_pids = NULL;
	identity_error = 0;
	non_init_pid_seen = 0;
	allocation_error = 0;
	selected_pid = 0;
	selected_start_time = 0;
	selected_generation_valid = 0;
	selected_cmd = NULL;
	proc = NULL;
	errno = 0;
	while ((proc = procps_scan(proc, scan_mask)) != NULL) {
		char *cmd;

		if (procps_pidlist_inventory_counts_pid(proc->pid, pid))
			non_init_pid_seen = 1;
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
			if (OPT_FIRST || OPT_LAST) {
				int preferred = pgrep_pid_start_time_preferred(
					proc->start_time, selected_start_time,
					selected_generation_valid, OPT_FIRST != 0);

				if (preferred < 0) {
					identity_error = 1;
					free_procps_scan(proc);
					proc = NULL;
					break;
				}
				if (preferred) {
					char *saved_cmd = strdup(cmd);

					if (!saved_cmd) {
						allocation_error = errno > 0 ? errno : ENOMEM;
						free_procps_scan(proc);
						proc = NULL;
						errno = allocation_error;
						break;
					}
					free(selected_cmd);
					selected_cmd = saved_cmd;
					matched_pid = proc->pid;
					selected_pid = proc->pid;
					selected_start_time = proc->start_time;
					selected_generation_valid = 1;
				}
				continue;
			}
			matched_pid = proc->pid;
			/* Keep PID generations private until the full scan completes. */
			if (pkill && !OPT_FIRST) {
				grown_pending = procps_pidlist_vector_grow_with(
					pending_pids, (size_t)pending_count,
					sizeof(*pending_pids), 4U, pgrep_pidlist_realloc);
				if (!grown_pending) {
					allocation_error = errno > 0 ? errno : ENOMEM;
					free_procps_scan(proc);
					proc = NULL;
					errno = allocation_error;
					break;
				}
				pending_pids = grown_pending;
				pending_pids[pending_count].pid = proc->pid;
				pending_pids[pending_count].start_time = proc->start_time;
				pending_count++;
			} else {
				if (act(proc->pid, cmd, signo) > 0)
					signaled_count++;
				if (OPT_FIRST) {
					free_procps_scan(proc);
					proc = NULL;
					break;
				}
			}
		}
	}

	scan_error = errno;
	if (scan_error == 0 &&
	    !procps_pidlist_inventory_is_complete(scan_error, non_init_pid_seen))
		scan_error = EIO;

	/* Validate every staged PID before the first destructive action. */
	if (pkill && pending_count != 0 && !identity_error) {
		int kept = 0;
		for (i = 0; i < pending_count; i++) {
			int status = pgrep_candidate_matches_current(
				pending_pids[i].pid, pending_pids[i].start_time,
				argv[0], &re_buffer, ppid2match, sid2match,
				OPT_INVERT, OPT_ANCHOR, OPT_FULL);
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
	if (pkill && selected_cmd && selected_pid != 0 && !identity_error) {
		int status = pgrep_candidate_matches_current(
			(pid_t)selected_pid, selected_start_time, argv[0], &re_buffer,
			ppid2match, sid2match, OPT_INVERT, OPT_ANCHOR, OPT_FULL);
		if (status == 0)
			selected_generation_valid = 0;
		else if (status < 0)
			identity_error = 1;
	}

	/* Start time, not PID value or procfs iteration order, defines process age. */
	if (identity_error || allocation_error != 0 ||
	    pgrep_pid_scan_error_blocks_signal(scan_error)) {
		if (identity_error && errno != 0)
			scan_error = errno;
		if (allocation_error != 0)
			scan_error = allocation_error;
		if (scan_error == 0)
			scan_error = EIO;
		if (ENABLE_FEATURE_CLEAN_UP) {
			free(selected_cmd);
			free(pending_pids);
		}
		errno = scan_error;
		if (allocation_error != 0)
			bb_perror_msg("cannot stage process list");
		else
			bb_perror_msg("can't scan /proc");
		return EXIT_FAILURE;
	}

	if (selected_cmd) {
		if (!pkill) {
			if (act(selected_pid, selected_cmd, signo) > 0)
				signaled_count++;
		} else if (selected_generation_valid) {
			int status = pgrep_candidate_matches_current(
				(pid_t)selected_pid, selected_start_time, argv[0],
				&re_buffer, ppid2match, sid2match, OPT_INVERT,
				OPT_ANCHOR, OPT_FULL);
			if (status > 0) {
				if (act(selected_pid, selected_cmd, signo) > 0)
					signaled_count++;
			} else if (status < 0) {
				scan_error = errno ? errno : EIO;
				bb_perror_msg("cannot validate selected PID before signal");
				if (ENABLE_FEATURE_CLEAN_UP) {
					free(selected_cmd);
					free(pending_pids);
				}
				errno = scan_error;
				return EXIT_FAILURE;
			}
		}
		if (ENABLE_FEATURE_CLEAN_UP)
			free(selected_cmd);
	}
	/* Recheck each process generation immediately before the signal. */
	for (i = 0; i < pending_count; i++) {
		int status = pgrep_candidate_matches_current(
			pending_pids[i].pid, pending_pids[i].start_time,
			argv[0], &re_buffer, ppid2match, sid2match,
			OPT_INVERT, OPT_ANCHOR, OPT_FULL);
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
		if (act(pending_pids[i].pid, NULL, signo) > 0)
			signaled_count++;
	}
	if (ENABLE_FEATURE_CLEAN_UP)
		free(pending_pids);
	return pkill ? pgrep_pid_signal_exit_status((unsigned int)signaled_count) : matched_pid == 0;
}
