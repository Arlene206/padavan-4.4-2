/*
Copyright (c) 2001-2006, Gerrit Pape
All rights reserved.

Redistribution and use in source and binary forms, with or without
modification, are permitted provided that the following conditions are met:

   1. Redistributions of source code must retain the above copyright notice,
      this list of conditions and the following disclaimer.
   2. Redistributions in binary form must reproduce the above copyright
      notice, this list of conditions and the following disclaimer in the
      documentation and/or other materials provided with the distribution.
   3. The name of the author may not be used to endorse or promote products
      derived from this software without specific prior written permission.

THIS SOFTWARE IS PROVIDED BY THE AUTHOR ``AS IS'' AND ANY EXPRESS OR IMPLIED
WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO
EVENT SHALL THE AUTHOR BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

/* Busyboxed by Denys Vlasenko <vda.linux@googlemail.com> */
/* TODO: depends on runit_lib.c - review and reduce/eliminate */

//usage:#define runsvdir_trivial_usage
//usage:       "[-P] [-s SCRIPT] DIR"
//usage:#define runsvdir_full_usage "\n\n"
//usage:       "Start a runsv process for each subdirectory. If it exits, restart it.\n"
//usage:     "\n	-P		Put each runsv in a new session"
//usage:     "\n	-s SCRIPT	Run SCRIPT <signo> after signal is processed"

#include <sys/file.h>
#include "libbb.h"
#include "runit_lib.h"
#include "runsvdir_sigchld_policy.h"
#include "runsvdir_signal_policy.h"
#include "runsvdir_scan_policy.h"

static runsvdir_signal_flags runsvdir_pending_signals;

#define MAXSERVICES 1000

/* Should be not needed - all dirs are on same FS, right? */
#define CHECK_DEVNO_TOO 0

struct service {
#if CHECK_DEVNO_TOO
	dev_t dev;
#endif
	ino_t ino;
	pid_t pid;
	smallint isgone;
};

struct globals {
	struct service *sv;
	char *svdir;
	int svnum;
#if ENABLE_FEATURE_RUNSVDIR_LOG
	char *rplog;
	struct fd_pair logpipe;
	struct pollfd pfd[1];
	unsigned stamplog;
#endif
} FIX_ALIASING;
#define G (*(struct globals*)&bb_common_bufsiz1)
#define sv          (G.sv          )
#define svdir       (G.svdir       )
#define svnum       (G.svnum       )
#define rplog       (G.rplog       )
#define logpipe     (G.logpipe     )
#define pfd         (G.pfd         )
#define stamplog    (G.stamplog    )
#define INIT_G() do { } while (0)

static void fatal2_cannot(const char *m1, const char *m2)
{
	bb_perror_msg_and_die("%s: fatal: can't %s%s", svdir, m1, m2);
	/* was exiting 100 */
}
static void warn3x(const char *m1, const char *m2, const char *m3)
{
	bb_error_msg("%s: warning: %s%s%s", svdir, m1, m2, m3);
}
static void warn2_cannot(const char *m1, const char *m2)
{
	warn3x("can't ", m1, m2);
}
#if ENABLE_FEATURE_RUNSVDIR_LOG
static void warnx(const char *m1)
{
	warn3x(m1, "", "");
}
#endif

/* inlining + vfork -> bigger code */
static NOINLINE pid_t runsv(const char *name)
{
	pid_t pid;

	/* If we got signaled, stop spawning children at once! */
	if (runsvdir_pending_signals)
		return 0;

	pid = vfork();
	if (pid == -1) {
		warn2_cannot("vfork", "");
		return 0;
	}
	if (pid == 0) {
		/* child */
		if (option_mask32 & 1) /* -P option? */
			setsid();
/* man execv:
 * "Signals set to be caught by the calling process image
 *  shall be set to the default action in the new process image."
 * Therefore, we do not need this: */
#if 0
		bb_signals(0
			| (1 << SIGHUP)
			| (1 << SIGTERM)
			, SIG_DFL);
#endif
		execlp("runsv", "runsv", name, (char *) NULL);
		fatal2_cannot("start runsv ", name);
	}
	return pid;
}

/* gcc 4.3.0 does better with NOINLINE */
static NOINLINE int do_rescan(void)
{
	DIR *dir;
	struct dirent *d;
	int i;
	struct stat s;
	int need_rescan = 0;

	dir = opendir(".");
	if (!dir) {
		warn2_cannot("open directory ", svdir);
		return 1; /* need to rescan again soon */
	}
	for (i = 0; i < svnum; i++)
		sv[i].isgone = 1;

	while (1) {
		errno = 0;
		d = readdir(dir);
		if (!d)
			break;
		if (d->d_name[0] == '.')
			continue;
		if (stat(d->d_name, &s) == -1) {
			int stat_error = errno;

			warn2_cannot("stat ", d->d_name);
			/*
			 * ENOENT/ENOTDIR means this entry disappeared during the scan.
			 * Other errors leave the directory inventory incomplete: do not
			 * mistake an unstatable live service for a removed service.
			 */
			if (!runsvdir_stat_error_is_absent(stat_error)) {
				closedir(dir);
				errno = stat_error;
				return 1;
			}
			continue;
		}
		if (!S_ISDIR(s.st_mode))
			continue;
		/* Do we have this service listed already? */
		for (i = 0; i < svnum; i++) {
			if ((sv[i].ino == s.st_ino)
#if CHECK_DEVNO_TOO
			 && (sv[i].dev == s.st_dev)
#endif
			) {
				if (sv[i].pid == 0) /* restart if it has died */
					goto run_ith_sv;
				sv[i].isgone = 0; /* "we still see you" */
				goto next_dentry;
			}
		}
		{ /* Not found, make new service */
			struct service *svnew = realloc(sv, (i+1) * sizeof(*sv));
			if (!svnew) {
				warn2_cannot("start runsv ", d->d_name);
				need_rescan = 1;
				continue;
			}
			sv = svnew;
			svnum++;
#if CHECK_DEVNO_TOO
			sv[i].dev = s.st_dev;
#endif
			sv[i].ino = s.st_ino;
 run_ith_sv:
			sv[i].pid = runsv(d->d_name);
			sv[i].isgone = 0;
			if (runsvdir_spawn_result_needs_rescan(sv[i].pid))
				need_rescan = 1;
		}
 next_dentry: ;
	}
	i = errno;
	closedir(dir);
	if (i) { /* readdir failed */
		warn2_cannot("read directory ", svdir);
		return 1; /* need to rescan again soon */
	}

	/* Send SIGTERM to runsv whose directories
	 * were no longer found (-> must have been removed) */
	for (i = 0; i < svnum; i++) {
		if (!sv[i].isgone)
			continue;
		if (sv[i].pid) {
			int signal_status, signal_error;

			errno = 0;
			signal_status = kill(sv[i].pid, SIGTERM);
			signal_error = signal_status == 0 ? 0 :
				(errno > 0 ? errno : EIO);
			if (!runsvdir_removed_service_signal_complete(
				    signal_status, signal_error)) {
				need_rescan = 1;
				bb_error_msg(
					"%s: warning: cannot terminate runsv pid %ld for removed service (status=%d)",
					svdir, (long)sv[i].pid, signal_error);
				continue;
			}
		}
		svnum--;
		sv[i] = sv[svnum];
		i--; /* so that we don't skip new sv[i] (bug was here!) */
	}
	return need_rescan;
}

static void runsvdir_record_reaped_child(pid_t pid, int status UNUSED_PARAM,
					 void *opaque)
{
	int *need_rescan = (int *)opaque;
	int i;

	for (i = 0; i < svnum; i++) {
		if (pid == sv[i].pid) {
			/* A service child was reaped while the signal script ran. */
			sv[i].pid = 0;
			*need_rescan = 1;
			break;
		}
	}
}

static void runsvdir_record_control_signal(int signo)
{
	int saved_errno = errno;
	(void)runsvdir_record_signal_with(&runsvdir_pending_signals, signo);
	errno = saved_errno;
}
static int runsvdir_change_signal_mask(int how, const sigset_t *set,
				       sigset_t *old_set, void *context)
{
	(void)context;
	return sigprocmask(how, set, old_set);
}
static void runsvdir_install_signal_handlers(sigset_t *handled_signals,
					     int i_am_init)
{
	struct sigaction action;
	sigset_t previous_mask;
	int signals[5], count = 0, i;
	signals[count++] = SIGTERM;
	signals[count++] = SIGHUP;
	if (i_am_init) {
		signals[count++] = SIGUSR1;
		signals[count++] = SIGUSR2;
		signals[count++] = SIGINT;
	}
	if (sigemptyset(handled_signals) != 0)
		bb_perror_msg_and_die("sigemptyset");
	for (i = 0; i < count; i++)
		if (sigaddset(handled_signals, signals[i]) != 0)
			bb_perror_msg_and_die("sigaddset");
	if (sigprocmask(SIG_BLOCK, handled_signals, &previous_mask) != 0)
		bb_perror_msg_and_die("block runsvdir control signals");
	memset(&action, 0, sizeof(action));
	action.sa_handler = runsvdir_record_control_signal;
	action.sa_mask = *handled_signals;
	action.sa_flags = SA_RESTART;
	for (i = 0; i < count; i++)
		if (sigaction(signals[i], &action, NULL) != 0)
			bb_perror_msg_and_die("install runsvdir signal handler");
	if (sigprocmask(SIG_SETMASK, &previous_mask, NULL) != 0)
		bb_perror_msg_and_die("restore runsvdir signal mask");
}

int runsvdir_main(int argc, char **argv) MAIN_EXTERNALLY_VISIBLE;
int runsvdir_main(int argc UNUSED_PARAM, char **argv)
{
	struct stat s;
	dev_t last_dev = last_dev; /* for gcc */
	ino_t last_ino = last_ino; /* for gcc */
	time_t last_mtime;
	int curdir;
	unsigned stampcheck;
	int i;
	int need_rescan;
	bool i_am_init;
	char *opt_s_argv[3];
	sigset_t handled_signals;

	INIT_G();

	opt_complementary = "-1";
	opt_s_argv[0] = NULL;
	opt_s_argv[2] = NULL;
	getopt32(argv, "Ps:", &opt_s_argv[0]);
	argv += optind;

	i_am_init = (getpid() == 1);
	runsvdir_install_signal_handlers(&handled_signals, i_am_init);
	svdir = *argv++;

#if ENABLE_FEATURE_RUNSVDIR_LOG
	/* setup log */
	if (*argv) {
		rplog = *argv;
		if (strlen(rplog) < 7) {
			warnx("log must have at least seven characters");
		} else if (piped_pair(logpipe)) {
			warnx("can't create pipe for log");
		} else {
			close_on_exec_on(logpipe.rd);
			close_on_exec_on(logpipe.wr);
			ndelay_on(logpipe.rd);
			ndelay_on(logpipe.wr);
			if (dup2(logpipe.wr, 2) == -1) {
				warnx("can't set filedescriptor for log");
			} else {
				pfd[0].fd = logpipe.rd;
				pfd[0].events = POLLIN;
				stamplog = monotonic_sec();
				goto run;
			}
		}
		rplog = NULL;
		warnx("log service disabled");
	}
 run:
#endif
	curdir = open(".", O_RDONLY|O_NDELAY);
	if (curdir == -1)
		fatal2_cannot("open current directory", "");
	close_on_exec_on(curdir);

	stampcheck = monotonic_sec();
	need_rescan = 1;
	last_mtime = 0;

	for (;;) {
		unsigned now;
		unsigned sig;
		int root_access_status;

		/* collect children */
		for (;;) {
			pid_t pid = wait_any_nohang(NULL);
			if (pid <= 0)
				break;
			for (i = 0; i < svnum; i++) {
				if (pid == sv[i].pid) {
					/* runsv has died */
					sv[i].pid = 0;
					need_rescan = 1;
				}
			}
		}

		now = monotonic_sec();
		if ((int)(now - stampcheck) >= 0) {
			/* wait at least a second */
			stampcheck = now + 1;

			root_access_status = stat(svdir, &s);
			if (root_access_status == 0) {
				if (need_rescan || s.st_mtime != last_mtime
				 || s.st_ino != last_ino || s.st_dev != last_dev
				) {
					/* svdir modified */
					root_access_status = chdir(svdir);
					if (root_access_status == 0) {
						last_mtime = s.st_mtime;
						last_dev = s.st_dev;
						last_ino = s.st_ino;
						/* if the svdir changed this very second, wait until the
						 * next second, because we won't be able to detect more
						 * changes within this second */
						while (time(NULL) == last_mtime)
							usleep(100000);
						need_rescan = do_rescan();
						while (fchdir(curdir) == -1) {
							warn2_cannot("change directory, pausing", "");
							sleep(5);
						}
					} else {
						need_rescan = runsvdir_keep_rescan_pending(
							root_access_status, need_rescan);
						warn2_cannot("change directory to ", svdir);
					}
				}
			} else {
				need_rescan = runsvdir_keep_rescan_pending(
					root_access_status, need_rescan);
				warn2_cannot("stat ", svdir);
			}
		}

#if ENABLE_FEATURE_RUNSVDIR_LOG
		if (rplog) {
			if ((int)(now - stamplog) >= 0) {
				write(logpipe.wr, ".", 1);
				stamplog = now + 900;
			}
		}
		pfd[0].revents = 0;
#endif
		{
			unsigned deadline = (need_rescan ? 1 : 5);
#if ENABLE_FEATURE_RUNSVDIR_LOG
			if (rplog)
				poll(pfd, 1, deadline*1000);
			else
#endif
				sleep(deadline);
		}

#if ENABLE_FEATURE_RUNSVDIR_LOG
		if (pfd[0].revents & POLLIN) {
			char ch;
			while (read(logpipe.rd, &ch, 1) > 0) {
				if (ch < ' ')
					ch = ' ';
				for (i = 6; rplog[i] != '\0'; i++)
					rplog[i-1] = rplog[i];
				rplog[i-1] = ch;
			}
		}
#endif
		{
			sig_atomic_t received_signals;

			if (runsvdir_take_pending_signals_with(
					&runsvdir_pending_signals, &handled_signals,
					runsvdir_change_signal_mask, NULL,
					&received_signals) != 0)
				bb_perror_msg_and_die("collect runsvdir control signals");
			while (received_signals != 0) {
				if (received_signals & RUNSVDIR_PENDING_SIGTERM) {
					sig = SIGTERM;
					received_signals &= ~RUNSVDIR_PENDING_SIGTERM;
				} else if (received_signals & RUNSVDIR_PENDING_SIGHUP) {
					sig = SIGHUP;
					received_signals &= ~RUNSVDIR_PENDING_SIGHUP;
				} else if (received_signals & RUNSVDIR_PENDING_SIGUSR1) {
					sig = SIGUSR1;
					received_signals &= ~RUNSVDIR_PENDING_SIGUSR1;
				} else if (received_signals & RUNSVDIR_PENDING_SIGUSR2) {
					sig = SIGUSR2;
					received_signals &= ~RUNSVDIR_PENDING_SIGUSR2;
				} else if (received_signals & RUNSVDIR_PENDING_SIGINT) {
					sig = SIGINT;
					received_signals &= ~RUNSVDIR_PENDING_SIGINT;
				} else {
					break;
				}

				/* -s SCRIPT: useful if we are init.
		 * In this case typically script never returns,
		 * it halts/powers off/reboots the system. */
		if (opt_s_argv[0]) {
			struct runsvdir_sigchld_guard guard;
			pid_t pid;

			/*
			 * SIGCHLD may be inherited as SIG_IGN across exec. Temporarily
			 * restore waitable child semantics while the signal script runs.
			 * wait() can reap runsv children too, so report every non-script
			 * child to the service table before restoring the old disposition.
			 */
			if (runsvdir_sigchld_guard_begin(&guard) != 0) {
				warn2_cannot("prepare SIGCHLD wait", "");
			} else {
				/* Single parameter: signal# */
				opt_s_argv[1] = utoa(sig);
				pid = spawn(opt_s_argv);
				if (pid > 0 && runsvdir_wait_for_child(pid,
					runsvdir_record_reaped_child, &need_rescan) != 0)
					warn2_cannot("wait for script ", opt_s_argv[0]);
				if (runsvdir_sigchld_guard_end(&guard) != 0)
					warn2_cannot("restore SIGCHLD disposition", "");
			}
		}

		if (sig == SIGHUP) {
			for (i = 0; i < svnum; i++)
				if (sv[i].pid)
					kill(sv[i].pid, SIGTERM);
		}
		/* SIGHUP or SIGTERM (or SIGUSRn if we are init) */
		/* Exit unless we are init */
		if (!i_am_init)
			return (SIGHUP == sig) ? 111 : EXIT_SUCCESS;

				/* init continues to monitor services forever */
			}
		}
	} /* for (;;) */
}
