/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * COPYING NOTES
 *
 * timeout.c -- a timeout handler for shell commands
 *
 * Copyright (C) 2005-6, Roberto A. Foglietta <me@roberto.foglietta.name>
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; version 2 of the License.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, write to the Free Software
 *   Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307, USA.
 */
/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *
 * REVISION NOTES:
 * released 17-11-2005 by Roberto A. Foglietta
 * talarm   04-12-2005 by Roberto A. Foglietta
 * modified 05-12-2005 by Roberto A. Foglietta
 * sizerdct 06-12-2005 by Roberto A. Foglietta
 * splitszf 12-05-2006 by Roberto A. Foglietta
 * rewrite  14-11-2008 vda
 */

//usage:#define timeout_trivial_usage
//usage:       "[-t SECS] [-s SIG] PROG ARGS"
//usage:#define timeout_full_usage "\n\n"
//usage:       "Runs PROG. Sends SIG to it if it is not gone in SECS seconds.\n"
//usage:       "Defaults: SECS: 10, SIG: TERM."

#include "libbb.h"
#include "procps_pidlist_policy.h"
#include "timeout_parent_policy.h"
#include "timeout_wait_policy.h"

int timeout_main(int argc, char **argv) MAIN_EXTERNALLY_VISIBLE;
int timeout_main(int argc UNUSED_PARAM, char **argv)
{
	int signo;
	int status;
	int identity_status;
	int parent = 0;
	unsigned long long parent_start_time = 0;
	int timeout = 10;
	pid_t pid;
#if !BB_MMU
	char *sv1, *sv2;
	char *parent_start_arg = NULL;
#endif
	const char *opt_s = "TERM";

	/* -p/-P are internal options used to carry parent identity across NOMMU re-exec. */

	/* -t SECONDS; -p PARENT_PID; -P PARENT_START_TIME */
#if !BB_MMU
	opt_complementary = "t+:p+";
	/* '+': stop at first non-option */
	getopt32(argv, "+s:t:p:P:", &opt_s, &timeout, &parent, &parent_start_arg);
#else
	opt_complementary = "t+";
	/* '+': stop at first non-option */
	getopt32(argv, "+s:t:", &opt_s, &timeout);
#endif
	/*argv += optind; - no, wait for bb_daemonize_or_rexec! */
	signo = get_signum(opt_s);
	if (signo < 0)
		bb_error_msg_and_die("unknown signal '%s'", opt_s);

	/* We want to create a grandchild which will watch
	 * and kill the grandparent. Other methods:
	 * making parent watch child disrupts parent<->child link
	 * (example: "tcpsvd 0.0.0.0 1234 timeout service_prog" -
	 * it's better if service_prog is a child of tcpsvd!),
	 * making child watch parent results in programs having
	 * unexpected children. */

#if !BB_MMU
	if (!parent && parent_start_arg) {
		bb_error_msg("parent start time requires a parent PID");
		return EXIT_FAILURE;
	}
	if (parent) { /* re-execed grandchild: restore the original parent's generation */
		if (timeout_parent_start_time_parse(parent_start_arg,
						    &parent_start_time) != 0) {
			bb_perror_msg("invalid parent process start time");
			return EXIT_FAILURE;
		}
		goto grandchild;
	}
#endif
	if (!argv[optind]) /* no PROG? */
		bb_show_usage();

#if !BB_MMU
	sv1 = argv[optind];
	sv2 = argv[optind + 1];
#endif

	/*
	 * Capture the timeout wrapper's own PID generation before forking. Reading
	 * getppid() in the child can accidentally pin PID 1 if the wrapper is
	 * orphaned before the child runs; the parent remains this PID across exec.
	 */
	parent = getpid();
	identity_status = procps_read_pid_start_time((unsigned int)parent,
					     &parent_start_time);
	if (identity_status != 1) {
		if (!errno)
			errno = ESRCH;
		bb_perror_msg("can't identify timeout process %d", parent);
		return EXIT_FAILURE;
	}

	pid = xvfork();
	if (pid == 0) {
			enum procps_pid_generation_decision decision;

#if !BB_MMU
		{
			char **reexec_argv = xzalloc((optind + 3U) * sizeof(*reexec_argv));

			memcpy(reexec_argv, argv, optind * sizeof(*reexec_argv));
			reexec_argv[optind] = xasprintf("-p%u", (unsigned int)parent);
			reexec_argv[optind + 1] = xasprintf("-P%llu", parent_start_time);
			reexec_argv[optind + 2] = NULL;
			/* NB: exits with nonzero on error: */
			bb_daemonize_or_rexec(0, reexec_argv);
		}
#else
		/* NB: exits with nonzero on error: */
		bb_daemonize_or_rexec(0, argv);
#endif
		/* Here we are grandchild. Sleep, then signal only the pinned parent. */
 grandchild:
		while (1) {
			if (timeout_sleep_full_interval(1U, sleep) != 0) {
				bb_perror_msg("timeout monitor sleep");
				return EXIT_FAILURE;
			}
			if (--timeout <= 0)
				break;
			identity_status = procps_pid_generation_is_current(
				(unsigned int)parent, parent_start_time);
			decision = procps_pid_generation_decide(identity_status, errno);
			if (decision == PROCPS_PID_GENERATION_SKIP)
				return EXIT_SUCCESS;
			if (decision == PROCPS_PID_GENERATION_ERROR) {
				bb_perror_msg("can't verify timeout parent %d", parent);
				return EXIT_FAILURE;
			}
		}

		/* The parent may exit and its PID be reused after the last poll. */
		identity_status = procps_pid_generation_is_current(
			(unsigned int)parent, parent_start_time);
		decision = procps_pid_generation_decide(identity_status, errno);
		if (decision == PROCPS_PID_GENERATION_SKIP)
			return EXIT_SUCCESS;
		if (decision == PROCPS_PID_GENERATION_ERROR) {
			bb_perror_msg("can't verify timeout parent %d", parent);
			return EXIT_FAILURE;
		}
		kill(parent, signo);
		return EXIT_SUCCESS;
	}

	/* Parent: wait for this exact monitor child across caught signals. */
	if (timeout_wait_for_child(pid, &status, waitpid) != 0) {
		bb_perror_msg("wait for timeout monitor %d", (int)pid);
		return EXIT_FAILURE;
	}
	/* Did intermediate [v]fork or exec fail? */
	if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
		return EXIT_FAILURE;
	/* Ok, exec a program as requested */
	argv += optind;
#if !BB_MMU
	argv[0] = sv1;
	argv[1] = sv2;
#endif
	BB_EXECVP_or_die(argv);
}
