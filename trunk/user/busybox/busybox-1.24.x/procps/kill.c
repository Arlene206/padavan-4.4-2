/* vi: set sw=4 ts=4: */
/*
 * Mini kill/killall[5] implementation for busybox
 *
 * Copyright (C) 1995, 1996 by Bruce Perens <bruce@pixar.com>.
 * Copyright (C) 1999-2004 by Erik Andersen <andersen@codepoet.org>
 *
 * Licensed under GPLv2 or later, see file LICENSE in this source tree.
 */

//usage:#define kill_trivial_usage
//usage:       "[-l] [-SIG] PID..."
//usage:#define kill_full_usage "\n\n"
//usage:       "Send a signal (default: TERM) to given PIDs\n"
//usage:     "\n	-l	List all signal names and numbers"
/* //usage:  "\n	-s SIG	Yet another way of specifying SIG" */
//usage:
//usage:#define kill_example_usage
//usage:       "$ ps | grep apache\n"
//usage:       "252 root     root     S [apache]\n"
//usage:       "263 www-data www-data S [apache]\n"
//usage:       "264 www-data www-data S [apache]\n"
//usage:       "265 www-data www-data S [apache]\n"
//usage:       "266 www-data www-data S [apache]\n"
//usage:       "267 www-data www-data S [apache]\n"
//usage:       "$ kill 252\n"
//usage:
//usage:#define killall_trivial_usage
//usage:       "[-l] [-q] [-SIG] PROCESS_NAME..."
//usage:#define killall_full_usage "\n\n"
//usage:       "Send a signal (default: TERM) to given processes\n"
//usage:     "\n	-l	List all signal names and numbers"
/* //usage:  "\n	-s SIG	Yet another way of specifying SIG" */
//usage:     "\n	-q	Don't complain if no processes were killed"
//usage:
//usage:#define killall_example_usage
//usage:       "$ killall apache\n"
//usage:
//usage:#define killall5_trivial_usage
//usage:       "[-l] [-SIG] [-o PID]..."
//usage:#define killall5_full_usage "\n\n"
//usage:       "Send a signal (default: TERM) to all processes outside current session\n"
//usage:     "\n	-l	List all signal names and numbers"
//usage:     "\n	-o PID	Don't signal this PID"
/* //usage:  "\n	-s SIG	Yet another way of specifying SIG" */

#include <stdlib.h>

#include "libbb.h"
#include "procps_pidlist_policy.h"
#include "killall5_scan_policy.h"

static int parse_killall5_omit_args(char **argv, pid_t **omit_pids,
                                    unsigned int *omit_count)
{
    pid_t *list;
    *omit_pids = NULL;
    *omit_count = 0;
    list = xzalloc(sizeof(*list));
    while (*argv) {
        char *arg = *argv++;
        char *end;
        int omit;
        int parse_error;
        if (arg[0] != '-' || arg[1] != 'o') {
            bb_error_msg("bad option '%s'", arg);
            free(list);
            return -1;
        }
        arg += 2;
        if (!arg[0] && *argv)
            arg = *argv++;
        if (!arg[0]) {
            bb_error_msg("invalid number '%s'", arg);
            free(list);
            return -1;
        }
        errno = 0;
        end = arg;
        omit = bb_strtoi(arg, &end, 10);
        parse_error = errno;
        if (!killall5_omit_pid_is_valid(
                omit, parse_error, end != arg && *end == '\0')) {
            bb_error_msg("invalid number '%s'", arg);
            free(list);
            return -1;
        }
        list = xrealloc_vector(list, 2, *omit_count);
        list[(*omit_count)++] = (pid_t)omit;
    }
    *omit_pids = list;
    return 0;
}

static int killall5_pid_is_omitted(pid_t pid, const pid_t *omit_pids,
                                   unsigned int omit_count)
{
    unsigned int i;
    for (i = 0; i < omit_count; i++) {
        if (omit_pids[i] == pid)
            return 1;
    }
    return 0;
}

struct killall5_candidate {
    pid_t pid;
    unsigned long long start_time;
};

/* Use recoverable allocation while killall5 has the process cohort stopped. */
static void *
killall5_pidlist_realloc(void *items, size_t bytes)
{
    return realloc(items, bytes);
}

struct killall_candidate {
    pid_t pid;
    unsigned long long start_time;
};

/* Complete the name scan and pin each PID generation before killall signals. */
static int killall_by_name(const char *proc_name, pid_t self, int signo, int quiet)
{
	struct killall_candidate *pending;
	procps_status_t *proc = NULL;
	unsigned int pending_count = 0, i, kept;
	int scan_error = 0, error_count = 0, signaled = 0, matched_self = 0;
	int non_init_pid_seen = 0;

	pending = xzalloc(sizeof(*pending));
	errno = 0;
	while ((proc = procps_scan(proc, PSSCAN_PID|PSSCAN_COMM|PSSCAN_ARGVN|PSSCAN_START_TIME)) != NULL) {
		if (procps_pidlist_inventory_counts_pid((pid_t)proc->pid, self))
			non_init_pid_seen = 1;
		if (!procps_status_matches_name(proc, proc_name))
			continue;
		if ((pid_t)proc->pid == self) {
			matched_self = 1;
			continue;
		}
		pending = xrealloc_vector(pending, 2, pending_count);
		pending[pending_count].pid = (pid_t)proc->pid;
		pending[pending_count].start_time = proc->start_time;
		pending_count++;
	}

	if (errno != 0)
		scan_error = errno ? errno : EIO;
	if (!procps_killall_inventory_is_complete(
			scan_error, non_init_pid_seen, matched_self))
		scan_error = errno ? errno : EIO;
	if (scan_error != 0) {
		free(pending);
		errno = scan_error;
		if (!quiet)
			bb_perror_msg("%s: process scan failed", proc_name);
		return 1;
	}
	if (pending_count == 0) {
		int result;
		free(pending);
		result = procps_killall_name_result(0, 0, matched_self);
		if (result != 0 && !quiet)
			bb_error_msg("%s: no process killed", proc_name);
		return result;
	}

	/* Preflight every candidate before the first signal. */
	kept = 0;
	for (i = 0; i < pending_count; i++) {
		int status = procps_pid_name_matches(
			(unsigned int)pending[i].pid, pending[i].start_time, proc_name);
		enum procps_pid_generation_decision decision =
			procps_pid_generation_decide(status, errno);

		if (decision == PROCPS_PID_GENERATION_SKIP)
			continue;
		if (decision == PROCPS_PID_GENERATION_ERROR) {
			scan_error = errno ? errno : EIO;
			if (!quiet)
				bb_perror_msg("cannot verify pid %d", (int)pending[i].pid);
			break;
		}
		pending[kept++] = pending[i];
	}
	if (scan_error != 0) {
		free(pending);
		errno = scan_error;
		return 1;
	}
	pending_count = kept;
	if (pending_count == 0) {
		int result;
		free(pending);
		result = procps_killall_name_result(0, 0, matched_self);
		if (result != 0 && !quiet)
			bb_error_msg("%s: no process killed", proc_name);
		return result;
	}

	/* Revalidate each pinned generation immediately before its signal. */
	for (i = 0; i < pending_count; i++) {
		int status = procps_pid_name_matches(
			(unsigned int)pending[i].pid, pending[i].start_time, proc_name);
		enum procps_pid_generation_decision decision =
			procps_pid_generation_decide(status, errno);

		if (decision == PROCPS_PID_GENERATION_SKIP)
			continue;
		if (decision == PROCPS_PID_GENERATION_ERROR) {
			int saved_error = errno ? errno : EIO;
			error_count++;
			if (!quiet) {
				errno = saved_error;
				bb_perror_msg("cannot verify pid %d", (int)pending[i].pid);
			}
			break;
		}
		if (kill(pending[i].pid, signo) == 0) {
			signaled = 1;
		} else if (errno != ESRCH) {
			int saved_error = errno ? errno : EIO;
			error_count++;
			if (!quiet) {
				errno = saved_error;
				bb_perror_msg("can't kill pid %d", (int)pending[i].pid);
			}
		}
	}
	free(pending);
	if (error_count == 0 && !signaled && !matched_self && !quiet)
		bb_error_msg("%s: no process killed", proc_name);
	return procps_killall_name_result(signaled, error_count, matched_self);
}


/* Note: kill_main is directly called from shell in order to implement
 * kill built-in. Shell substitutes job ids with process groups first.
 *
 * This brings some complications:
 *
 * + we can't use xfunc here
 * + we can't use applet_name
 * + we can't use bb_show_usage
 * (Above doesn't apply for killall[5] cases)
 *
 * kill %n gets translated into kill ' -<process group>' by shell (note space!)
 * This is needed to avoid collision with kill -9 ... syntax
 */

int kill_main(int argc UNUSED_PARAM, char **argv)
{
	char *arg;
	pid_t pid;
	int signo = SIGTERM, errors = 0, quiet = 0;
#if !ENABLE_KILLALL && !ENABLE_KILLALL5
#define killall 0
#define killall5 0
#else
/* How to determine who we are? find 3rd char from the end:
 * kill, killall, killall5
 *  ^i       ^a        ^l  - it's unique
 * (checking from the start is complicated by /bin/kill... case) */
	const char char3 = argv[0][strlen(argv[0]) - 3];
#define killall (ENABLE_KILLALL && char3 == 'a')
#define killall5 (ENABLE_KILLALL5 && char3 == 'l')
#endif

	/* Parse any options */
	arg = *++argv;

	if (!arg || arg[0] != '-') {
		goto do_it_now;
	}

	/* The -l option, which prints out signal names.
	 * Intended usage in shell:
	 * echo "Died of SIG`kill -l $?`"
	 * We try to mimic what kill from coreutils-6.8 does */
	if (arg[1] == 'l' && arg[2] == '\0') {
		arg = *++argv;
		if (!arg) {
			/* Print the whole signal list */
			print_signames();
			return 0;
		}
		/* -l <sig list> */
		do {
			if (isdigit(arg[0])) {
				signo = bb_strtou(arg, NULL, 10);
				if (errno) {
					bb_error_msg("unknown signal '%s'", arg);
					return EXIT_FAILURE;
				}
				/* Exitcodes >= 0x80 are to be treated
				 * as "killed by signal (exitcode & 0x7f)" */
				puts(get_signame(signo & 0x7f));
				/* TODO: 'bad' signal# - coreutils says:
				 * kill: 127: invalid signal
				 * we just print "127" instead */
			} else {
				signo = get_signum(arg);
				if (signo < 0) {
					bb_error_msg("unknown signal '%s'", arg);
					return EXIT_FAILURE;
				}
				printf("%d\n", signo);
			}
			arg = *++argv;
		} while (arg);
		return EXIT_SUCCESS;
	}

	/* The -q quiet option */
	if (killall && arg[1] == 'q' && arg[2] == '\0') {
		quiet = 1;
		arg = *++argv;
		if (!arg)
			bb_show_usage();
		if (arg[0] != '-')
			goto do_it_now;
	}

	arg++; /* skip '-' */

	/* -o PID? (if present, it always is at the end of command line) */
	if (killall5 && arg[0] == 'o')
		goto do_it_now;

	if (argv[1] && arg[0] == 's' && arg[1] == '\0') { /* -s SIG? */
		arg = *++argv;
	} /* else it must be -SIG */
	signo = get_signum(arg);
	if (signo < 0) { /* || signo > MAX_SIGNUM ? */
		bb_error_msg("bad signal name '%s'", arg);
		return EXIT_FAILURE;
	}
	arg = *++argv;

 do_it_now:
	pid = getpid();

	if (killall5) {
		pid_t sid;
		pid_t *omit_pids = NULL;
		unsigned int omit_count = 0;
		struct killall5_candidate *pending = NULL;
		struct killall5_candidate *grown_pending;
		procps_status_t *p = NULL;
		unsigned int pending_count = 0;
		unsigned int i;
		int ret = 2; /* compat: exitcode 2 is "no one was signaled" */
		int scan_error = 0, allocation_error = 0;
		int non_init_pid_seen = 0;
		int signal_error = 0, resume_error = 0;
		pid_t error_pid = 0;
		int stop_requested = signo != SIGSTOP && signo != SIGCONT;
		int cohort_stopped = 0;

		/* Validate the complete -o list before stopping or signalling anyone. */
		if (parse_killall5_omit_args(argv, &omit_pids, &omit_count) != 0)
			return EXIT_FAILURE;
		/* Allocate lazily so an empty inventory needs no staging buffer. */
		sid = getsid(pid);
		if (stop_requested) {
			if (kill(-1, SIGSTOP) == 0)
				cohort_stopped = 1;
			else if (errno != ESRCH) {
				scan_error = errno ? errno : EIO;
				goto resume;
			}
		}

		/* Stage targets; no individual process is signalled during this scan. */
		errno = 0;
		while ((p = procps_scan(p, PSSCAN_PID|PSSCAN_SID|PSSCAN_START_TIME)) != NULL) {
			/* PID 1 alone is not evidence of a complete procfs mount. */
			if (procps_pidlist_inventory_counts_pid((pid_t)p->pid, getpid()))
				non_init_pid_seen = 1;
			if (p->sid == (unsigned)sid
			 || p->sid == 0
			 || p->pid == (unsigned)pid
			 || p->pid == 1
			 || killall5_pid_is_omitted((pid_t)p->pid, omit_pids, omit_count)
			)
				continue;
			grown_pending = procps_pidlist_vector_grow_with(
				pending, (size_t)pending_count, sizeof(*pending), 4U,
				killall5_pidlist_realloc);
			if (!grown_pending) {
				allocation_error =
					killall5_stage_allocation_error(errno);
				/* Release the in-progress /proc iterator before resuming peers. */
				free_procps_scan(p);
				p = NULL;
				errno = allocation_error;
				/* Never bypass SIGCONT after allocation failure. */
				goto resume;
			}
			pending = grown_pending;
			pending[pending_count].pid = (pid_t)p->pid;
			pending[pending_count].start_time = p->start_time;
			pending_count++;
		}

		if (errno != 0)
			scan_error = errno;
		if (!killall5_inventory_is_complete(scan_error, non_init_pid_seen)) {
			if (scan_error == 0)
				scan_error = EIO;
			goto resume;
		}

		/*
		 * Preflight every staged PID generation before the first per-PID
		 * signal. A late procfs permission/I/O error must not leave an
		 * arbitrary prefix of the process set already signalled.
		 */
		for (i = 0; i < pending_count; i++) {
			int identity_status = procps_pid_generation_is_current(
				pending[i].pid, pending[i].start_time);
			int decision = killall5_generation_decision(identity_status, errno);

			if (decision == KILLALL5_GENERATION_SKIP) {
				pending[i].pid = 0;
				continue;
			}
			if (decision == KILLALL5_GENERATION_ERROR) {
				signal_error = errno ? errno : EIO;
				error_pid = pending[i].pid;
				break;
			}
		}
		if (signal_error != 0)
			goto resume;

		/* Revalidate each pinned generation immediately before kill(2). */
		for (i = 0; i < pending_count; i++) {
			int identity_status;
			int decision;

			if (pending[i].pid == 0)
				continue;
			identity_status = procps_pid_generation_is_current(
				pending[i].pid, pending[i].start_time);
			decision = killall5_generation_decision(identity_status, errno);

			if (decision == KILLALL5_GENERATION_SKIP) {
				pending[i].pid = 0;
				continue;
			}
			if (decision == KILLALL5_GENERATION_ERROR) {
				signal_error = errno ? errno : EIO;
				error_pid = pending[i].pid;
				break;
			}
			if (kill(pending[i].pid, signo) == 0)
				ret = 0;
			else if (errno != ESRCH) {
				signal_error = errno ? errno : EIO;
				error_pid = pending[i].pid;
				break;
			}
		}

	resume:
		/* Resume the cohort before reporting any scan or signal error. */
		if (killall5_should_resume_cohort(stop_requested, cohort_stopped) &&
		    kill(-1, SIGCONT) != 0 && errno != ESRCH)
			resume_error = errno ? errno : EIO;
		free(pending);
		free(omit_pids);
		/*
		 * A failed SIGCONT can leave stopped processes behind. Report that
		 * separately even when an earlier scan/signal error also occurred.
		 */
		if (scan_error != 0) {
			errno = scan_error;
			bb_perror_msg("process scan failed");
		}
		if (allocation_error != 0) {
			errno = allocation_error;
			bb_perror_msg("cannot stage process list");
		}
		if (signal_error != 0) {
			errno = signal_error;
			bb_perror_msg("can't signal pid %d", (int)error_pid);
		}
		if (resume_error != 0) {
			errno = resume_error;
			bb_perror_msg("can't resume processes");
		}
		if (scan_error != 0 || allocation_error != 0 ||
	    signal_error != 0 || resume_error != 0)
			return 1;
		errno = 0;
		return ret;
	}

	/* Pid or name is required for kill/killall */
	if (!arg) {
		bb_error_msg("you need to specify whom to kill");
		return EXIT_FAILURE;
	}

	if (killall) {
		/* Looks like they want to do a killall.  Do that */
		do {
			errors += killall_by_name(arg, pid, signo, quiet);
			arg = *++argv;
		} while (arg);
		return errors;
	}

	/* Looks like they want to do a kill. Do that */
	while (arg) {
#if ENABLE_ASH || ENABLE_HUSH
		/*
		 * We need to support shell's "hack formats" of
		 * " -PRGP_ID" (yes, with a leading space)
		 * and " PID1 PID2 PID3" (with degenerate case "")
		 */
		while (*arg != '\0') {
			char *end;
			if (*arg == ' ')
				arg++;
			pid = bb_strtoi(arg, &end, 10);
			if (errno && (errno != EINVAL || *end != ' ')) {
				bb_error_msg("invalid number '%s'", arg);
				errors++;
				break;
			}
			if (kill(pid, signo) != 0) {
				bb_perror_msg("can't kill pid %d", (int)pid);
				errors++;
			}
			arg = end; /* can only point to ' ' or '\0' now */
		}
#else
		pid = bb_strtoi(arg, NULL, 10);
		if (errno) {
			bb_error_msg("invalid number '%s'", arg);
			errors++;
		} else if (kill(pid, signo) != 0) {
			bb_perror_msg("can't kill pid %d", (int)pid);
			errors++;
		}
#endif
		arg = *++argv;
	}
	return errors;
}
