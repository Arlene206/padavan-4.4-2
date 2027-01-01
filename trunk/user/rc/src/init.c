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
#include <errno.h>
#include <paths.h>
#include <signal.h>
#include <stdarg.h>
#define __USE_GNU
#include <string.h>
#include <termios.h>
#include <unistd.h>
#include <limits.h>
#include <sys/fcntl.h>
#include <sys/ioctl.h>
#include <sys/reboot.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <sys/time.h>
#include <sys/sysmacros.h>

#include "rc.h"
#include "timezone_env_policy.h"
#include "init_router_result_policy.h"
#include "gpio_pins.h"
#include "pid1_signal_policy.h"
#include "service_wait_policy.h"
#include "pid1_sync_child_wait_policy.h"
#include "pid1_console_policy.h"
#include "init_mdev_config_file.h"
#include "init_mdev_device_regex_policy.h"
#include "init_mdev_retry_policy.h"
#include "nvram_device_node_policy.h"
#include "tun_device_node_policy.h"
#include "boot_device_node_policy.h"
#include "pid1_clock_policy.h"
#include "service_start_status.h"

#define CONSOLE_TERMINAL	"vt100"
#define INIT_HOME_PATH		"/home/root"

static pid1_signal_state_t signal_state = { 0, 0, 0, 0, 0, 0, 0 };
static pid1_signal_alarm_fallback_state_t alarm_fallback_state = { 0 };
static int pid1_sigchld_reap_polling = 0;
static int noconsole = 0;

/* Synchronous faults cannot safely return to the faulting instruction. */
static const int signals_fatal[] = {
	SIGILL,
	SIGSEGV,
	SIGABRT,
	SIGFPE,
	SIGBUS,
	SIGSYS,
	SIGTRAP
};

/* Ordinary termination requests are handled later in the main loop. */
static const int signals_shutdown[] = {
	SIGPWR,
	SIGQUIT,
	SIGTERM
};

static const int signals_event[] = {
	SIGHUP,
	SIGUSR1,
	SIGUSR2,
	SIGALRM
};

/* Only these event signals drive required PID 1 work or retries. */
static const int signals_event_required[] = {
	SIGUSR1,
	SIGALRM
};

static const char *const environment[] = {
	"PATH=" SYS_EXEC_PATH,
	"SHELL=" SYS_SHELL,
	"USER=" SYS_USER_ROOT,
	"HOME=" INIT_HOME_PATH,
	NULL
};

/* backward definition */
static int
reset_signals(void);

/* Keep SIGCHLD (and every other catchable signal) pending during the
 * emergency reboot grace interval; this path will not return to service. */
static int
pid1_emergency_shutdown_block_signals(void *context)
{
	sigset_t all_signals;

	(void)context;
	errno = 0;
	if (sigfillset(&all_signals) < 0)
		return errno > 0 ? errno : EIO;
	return pid1_signal_update_mask(sigprocmask, SIG_BLOCK,
				       &all_signals, NULL);
}

static int
pid1_emergency_shutdown_terminate_children(void *context)
{
	(void)context;
	if (kill(-1, SIGTERM) == 0 || errno == ESRCH)
		return 0;
	return errno > 0 ? errno : EIO;
}

static int
pid1_emergency_shutdown_wait_grace(void *context)
{
	(void)context;
	errno = 0;
	if (service_wait_seconds(1) < 0)
		return errno > 0 ? errno : EIO;
	return 0;
}

static void
handle_sig_fatal(int sig)
{
#ifdef MTD_FLASH_32M_REBOOT_BUG
	int mtd_unlock_status, mtd_unlock_errno;
	int mtd_unlock_wait_status;
#endif
	int reset_status;
	int shutdown_wait_status;

	printf("%s signal: %s\n", "fatal", strsignal(sig));

	if (sig == SIGQUIT) {
		shutdown_router(1);
		return;
	}

	reset_status = reset_signals();
	if (reset_status != 0)
		printf("failed to reset signal state before emergency shutdown (status=%d)\n",
		       reset_status);

	shutdown_router(0);

	shutdown_wait_status = pid1_signal_emergency_shutdown_grace_wait(
		pid1_emergency_shutdown_block_signals,
		pid1_emergency_shutdown_terminate_children,
		pid1_emergency_shutdown_wait_grace, NULL);
	if (shutdown_wait_status != 0)
		printf("emergency shutdown grace interval incomplete (status=%d)\n",
		       shutdown_wait_status);
	sync();

#ifdef MTD_FLASH_32M_REBOOT_BUG
	errno = 0;
	mtd_unlock_wait_status = system("/bin/mtd_write -r unlock mtd1");
	mtd_unlock_errno = errno;
	mtd_unlock_status = rc_service_system_command_status(
		mtd_unlock_wait_status, mtd_unlock_errno);
	if (mtd_unlock_status != 0)
		printf("MTD unlock/reboot helper failed (status=%d, wait_status=%d, errno=%d); trying reboot syscall\n",
		       mtd_unlock_status, mtd_unlock_wait_status, mtd_unlock_errno);
	/*
	 * The helper is expected to reboot after unlocking the flash. If it
	 * returns for any reason, do not strand PID 1 in the fatal-signal loop.
	 */
	reboot(RB_AUTOBOOT);
#else
	reboot(RB_AUTOBOOT);
#endif

	do {
		sleep(1);
	} while (1);
}

/*
 * Synchronous CPU faults cannot be deferred: returning would normally
 * re-enter the faulting instruction. Keep the legacy emergency shutdown
 * path for these signals; ordinary termination signals never use it.
 */
static void
catch_sig_fatal(int sig)
{
	pid1_signal_record_shutdown(&signal_state, sig);
	handle_sig_fatal(sig);
}

/* Async termination handlers only publish sig_atomic_t state. */
static void
catch_sig_shutdown(int sig)
{
	pid1_signal_record_shutdown(&signal_state, sig);
}

static void
catch_sig_event(int sig)
{
	pid1_signal_record_event(&signal_state, sig);
}

/* waitpid is async-signal-safe; stdio logging is deliberately omitted. */
static void
catch_sig_reap(int sig)
{
	(void)sig;
	pid1_signal_reap_available_children(&signal_state, waitpid);
}

/* Set terminal settings to reasonable defaults; reject partial setup. */
static int
setup_term(void)
{
	return pid1_console_configure(STDIN_FILENO, tcgetattr, tcsetattr);
}

static int
init_console_take_control(int fd, unsigned long request, int argument)
{
	return ioctl(fd, request, argument);
}

static int
init_console(int create_session)
{
	int fd;
	int ret = 0;
	int console_available = 1;
	int console_open_status = 0;
	int fallback_open_status = 0;
	int attach_status;
	int terminal_status;

	/* Clean up */
	ioctl(STDIN_FILENO, TIOCNOTTY, 0);
	close(STDIN_FILENO);
	close(STDOUT_FILENO);
	close(STDERR_FILENO);

	if (create_session) {
		errno = 0;
		if (setsid() < 0) {
			ret = errno > 0 ? errno : EIO;
			logmessage(LOGNAME, "cannot create recovery shell session (status=%d)", ret);
			return ret;
		}
	}

	/* Reopen console */
	if ((fd = open(_PATH_CONSOLE, O_RDWR)) < 0) {
		console_open_status = errno > 0 ? errno : EIO;
		console_available = 0;
		perror(_PATH_CONSOLE);
		if ((fd = open("/dev/null", O_RDWR)) < 0) {
			fallback_open_status = errno > 0 ? errno : EIO;
			perror("/dev/null");
			return pid1_console_result_from_open(console_open_status,
						     fallback_open_status);
		}
	}
	/*
	 * /dev/null keeps PID 1's stdio descriptors valid, but it is not a
	 * controlling terminal. Propagate the original console-open failure so
	 * init_main_loop disables recovery-shell respawns instead of execing an
	 * invisible interactive shell whose stdin/stdout all point at /dev/null.
	 */
	ret = pid1_console_result_from_open(console_open_status,
					    fallback_open_status);

	attach_status = pid1_console_attach(
		fd, getpgrp(), console_available, dup2,
		console_available ? init_console_take_control : NULL,
		console_available ? tcsetpgrp : NULL);
	if (fd > STDERR_FILENO)
		close(fd);
	if (attach_status != 0) {
		logmessage(LOGNAME, "cannot attach recovery shell console (status=%d)",
			   attach_status);
		if (ret == 0)
			ret = attach_status;
	}

	/* /dev/null is a deliberate fallback, not a terminal to configure. */
	if (console_available && attach_status == 0) {
		terminal_status = setup_term();
		if (terminal_status != 0) {
			logmessage(LOGNAME, "console termios setup failed (status=%d)", terminal_status);
			if (ret == 0)
				ret = terminal_status;
		}
	}

	return ret;
}
/* Reset signal handlers installed by PID 1 and release inherited masks. */
static int
reset_signals(void)
{
	int i;
	int first_status = 0;
	int status;
	sigset_t set;
	struct sigaction sa;

	/* Disable every handler installed by PID 1 except its SIGCHLD reaper. */
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = SIG_DFL;
	errno = 0;
	if (sigemptyset(&sa.sa_mask) < 0)
		return errno > 0 ? errno : EIO;

	for (i = 0; i < ARRAY_SIZE(signals_event); i++) {
		status = pid1_signal_install_action(sigaction, signals_event[i], &sa);
		first_status = pid1_signal_status_merge(first_status, status);
	}
	for (i = 0; i < ARRAY_SIZE(signals_shutdown); i++) {
		status = pid1_signal_install_action(sigaction, signals_shutdown[i], &sa);
		first_status = pid1_signal_status_merge(first_status, status);
	}
	for (i = 0; i < ARRAY_SIZE(signals_fatal); i++) {
		status = pid1_signal_install_action(sigaction, signals_fatal[i], &sa);
		first_status = pid1_signal_status_merge(first_status, status);
	}

	status = pid1_signal_reset_broken_pipe();
	first_status = pid1_signal_status_merge(first_status, status);

	/* A child or emergency path must not inherit PID 1's blocked signals. */
	errno = 0;
	if (sigfillset(&set) < 0)
		status = errno > 0 ? errno : EIO;
	else
		status = pid1_signal_update_mask(sigprocmask, SIG_UNBLOCK, &set, NULL);
	return pid1_signal_status_merge(first_status, status);
}


/*
 * Preserve a full polling interval when signals interrupt waitpid(WNOHANG).
 * The synchronous child-wait policy switches to blocking waitpid if this
 * bounded sleep cannot make progress, keeping the exact child supervised.
 */
static int
init_sync_recovery_shell_wait_backoff(void)
{
	static int warning_logged;
	int status = service_wait_seconds(1U);

	if (status == 0) {
		warning_logged = 0;
		return 0;
	}

	status = errno > 0 ? errno : EIO;
	if (!warning_logged) {
		logmessage(LOGNAME,
			   "recovery shell wait backoff failed (status=%d)",
			   status);
		warning_logged = 1;
	}
	errno = status;
	return status;
}

static pid_t
init_sync_recovery_shell_waitpid(pid_t pid, int *status, int options,
				 void *context)
{
	(void)context;
	return waitpid(pid, status, options);
}

static int
init_sync_recovery_shell_backoff(void *context)
{
	(void)context;
	return init_sync_recovery_shell_wait_backoff();
}

static int
init_sync_recovery_shell_shutdown_pending(void *context)
{
	(void)context;
	return signal_state.shutdown_pending != 0;
}

/*
 * Do not let synchronous recovery-shell supervision consume PID 1's ordinary
 * event signals. Return to the main loop while keeping the child registered.
 */
static int
init_sync_recovery_shell_queued_work_pending(void *context)
{
	(void)context;
	return signal_state.usr1_pending || signal_state.alarm_pending ||
		signal_state.reap_pending || signal_state.console_shell_reaped;
}

static void
init_sync_recovery_shell_record_reaped(void *context, pid_t pid)
{
	(void)context;
	pid1_signal_record_child_reaped(&signal_state, (sig_atomic_t)pid);
}

static void
init_sync_recovery_shell_record_reap_pending(void *context)
{
	(void)context;
	signal_state.reap_pending = 1;
}

static void
init_sync_recovery_shell_report_wait_error(void *context, int error)
{
	(void)context;
	logmessage(LOGNAME,
		   "cannot wait for synchronous recovery shell (status=%d)", error);
}

static void
init_sync_recovery_shell_report_backoff_error(void *context, int error)
{
	(void)context;
	logmessage(LOGNAME,
		   "recovery shell polling backoff failed (status=%d)",
		   error);
}

static const struct pid1_sync_child_wait_ops init_sync_recovery_shell_wait_ops = {
	init_sync_recovery_shell_waitpid,
	init_sync_recovery_shell_backoff,
	init_sync_recovery_shell_shutdown_pending,
	init_sync_recovery_shell_queued_work_pending,
	init_sync_recovery_shell_record_reaped,
	init_sync_recovery_shell_record_reap_pending,
	init_sync_recovery_shell_report_wait_error,
	init_sync_recovery_shell_report_backoff_error
};

static pid_t
run_shell(int timeout, int nowait, int sigchld_handler_status)
{
	pid_t pid;
	sigset_t child_mask, saved_mask;
	int child_mask_blocked = 0;
	int console_status;
	int tz_mapping_status, tz_read_result, tz_read_errno, tz_status;
	char *time_zone = NULL;
	char tz[128];
	char *envp[] = {
		"TERM=" CONSOLE_TERMINAL,
		"TERMINFO=/usr/share/terminfo",
		"PATH=" SYS_EXEC_PATH,
		"SHELL=" SYS_SHELL,
		"USER=" SYS_USER_ROOT,
		"HOME=" INIT_HOME_PATH,
		tz,
		NULL
	};

	/* Wait for user input */
//	if (waitfor (STDIN_FILENO, timeout) <= 0)
//		return 0;

	/*
	 * When a SIGCHLD handler is installed, block it around fork/PID
	 * publication so the handler cannot reap an untracked console child.
	 * Without that handler, PID 1 is the sole reaper and registers the child
	 * before returning to its normal-context WNOHANG drain.
	 */
	if (nowait &&
	    pid1_signal_console_shell_sigchld_mask_required(
		    sigchld_handler_status)) {
		int mask_error;

		mask_error = pid1_signal_empty_set(sigemptyset, &child_mask);
		if (mask_error == 0)
			mask_error = pid1_signal_add_set(sigaddset, &child_mask, SIGCHLD);
		if (mask_error == 0)
			mask_error = pid1_signal_update_mask(
				sigprocmask, SIG_BLOCK, &child_mask, &saved_mask);
		if (mask_error != 0) {
			logmessage(LOGNAME,
				   "cannot prepare SIGCHLD mask before starting recovery shell; using synchronous child supervision (status=%d)",
				   mask_error);
			nowait = 0;
		} else {
			child_mask_blocked = 1;
		}
	}

	switch ((pid = fork())) {
	case -1: {
		int fork_error = errno ? errno : EIO;
		int restore_status = 0;
		int unblock_status = 0;
		int mask_status = 0;
		int failure_errno;

		if (child_mask_blocked) {
			mask_status = pid1_signal_restore_child_mask_with_ops(
				sigprocmask, &saved_mask, &child_mask,
				&restore_status, &unblock_status);
			if (restore_status != 0)
				logmessage(LOGNAME,
					   "cannot restore signal mask after recovery shell fork failure (status=%d)",
					   restore_status);
			if (unblock_status != 0)
				logmessage(LOGNAME,
					   "cannot unblock SIGCHLD after recovery shell fork failure (status=%d)",
					   unblock_status);
			if (mask_status != 0) {
				/*
				 * SIGCHLD may now remain blocked indefinitely. Keep
				 * normal-context child polling active until unblocking
				 * succeeds instead of silently losing future wakeups.
				 */
				pid1_sigchld_reap_polling = 1;
				signal_state.reap_pending = 1;
				logmessage(LOGNAME,
					   "PID 1 will poll children until SIGCHLD delivery is restored (status=%d)",
					   mask_status);
			}
		}
		failure_errno = pid1_signal_console_shell_fork_failure_errno(
			fork_error, mask_status);
		errno = fork_error;
		perror("fork");
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}
	case 0:
		/* Do not enter console setup with the parent's signal state. */
		{
			int reset_status = reset_signals();

			if (reset_status != 0) {
				logmessage(LOGNAME,
					   "recovery shell aborted: cannot reset signal state (status=%d)",
					   reset_status);
				_exit(126);
			}
		}

		/* Do not execute an interactive shell without a usable console. */
		console_status = init_console(1);
		if (console_status != 0) {
			logmessage(LOGNAME,
				   "recovery shell aborted: console setup failed (status=%d)",
				   console_status);
			_exit(125);
		}

		/* Pass on TZ only when mapping and the checked NVRAM read succeed. */
		tz_mapping_status = time_zone_x_mapping();
		if (tz_mapping_status != 0) {
			envp[6] = NULL;
			logmessage(LOGNAME,
				   "recovery shell will inherit no TZ because timezone mapping failed (status=%d)",
				   tz_mapping_status);
		} else {
			errno = 0;
			tz_read_result = nvram_get_checked("time_zone_x", &time_zone);
			tz_read_errno = errno;
			tz_status = rc_timezone_env_format_status(
				tz_read_result, tz_read_errno, time_zone, tz, sizeof(tz));
			if (tz_status != 0) {
				/* Do not pass an uninitialized or fabricated timezone to the shell. */
				envp[6] = NULL;
				logmessage(LOGNAME,
					   "recovery shell will inherit no TZ because the NVRAM read or value validation failed (status=%d)",
					   tz_status);
			}
		}

		/* Now run it.  The new program will take over this PID, 
		 * so nothing further in init.c should be run. */
		execve(SYS_SHELL, (char *[]) { SYS_SHELL, NULL }, envp);

		/* Never run PID 1's inherited exit handlers in the post-fork child. */
		{
			int exec_error = errno > 0 ? errno : EIO;

			errno = exec_error;
			perror(SYS_SHELL);
			_exit(exec_error);
		}
	default:
		if (nowait) {
			pid1_signal_record_console_shell(&signal_state, (sig_atomic_t)pid);
			if (child_mask_blocked) {
				int restore_status = 0;
				int unblock_status = 0;
				int mask_status = pid1_signal_restore_child_mask_with_ops(
					sigprocmask, &saved_mask, &child_mask,
					&restore_status, &unblock_status);

				if (restore_status != 0)
					logmessage(LOGNAME,
						   "cannot restore SIGCHLD mask after recovery shell start (status=%d)",
						   restore_status);
				if (unblock_status != 0)
					logmessage(LOGNAME,
						   "cannot unblock SIGCHLD after recovery shell start (status=%d)",
						   unblock_status);
				if (mask_status != 0) {
					/*
					 * Keep the exact shell PID registered and let the
					 * normal-context WNOHANG drain service it together
					 * with every unrelated child until SIGCHLD delivery
					 * can be restored.
					 */
					pid1_sigchld_reap_polling = 1;
					signal_state.reap_pending = 1;
					logmessage(LOGNAME,
						   "recovery shell remains tracked for normal-context child polling (mask status=%d)",
						   mask_status);
					errno = mask_status;
					return pid;
				}
			}
			return pid;
		}
		/* Without SIGCHLD supervision, synchronously monitor this exact child. */
		pid1_signal_record_console_shell(&signal_state, (sig_atomic_t)pid);
		return pid1_sync_child_wait_with(
			pid, &init_sync_recovery_shell_wait_ops, NULL);
	}
}

static int
init_signal_mask_update(int how, const sigset_t *set, sigset_t *old_set,
			const char *operation)
{
	int status = pid1_signal_update_mask(sigprocmask, how, set, old_set);

	if (status != 0)
		logmessage(LOGNAME,
			   "PID 1 failed to %s (status=%d)",
			   operation, status);
	return status;
}

static int
init_signal_set_empty(sigset_t *set, const char *operation)
{
	int status = pid1_signal_empty_set(sigemptyset, set);

	if (status != 0)
		logmessage(LOGNAME, "PID 1 failed to %s (status=%d)",
			   operation, status);
	return status;
}

static int
init_signal_set_add(sigset_t *set, int signal_number, const char *operation)
{
	int status = pid1_signal_add_set(sigaddset, set, signal_number);

	if (status != 0)
		logmessage(LOGNAME,
			   "PID 1 failed to add signal %d while trying to %s (status=%d)",
			   signal_number, operation, status);
	return status;
}

static int
init_signal_mask_add_group(sigset_t *set, const int *signals, int count,
			   const char *operation)
{
	int i;
	int status;

	for (i = 0; i < count; i++) {
		status = init_signal_set_add(set, signals[i], operation);
		if (status != 0)
			return status;
	}
	return 0;
}

static int
control_signal(int sig, int how)
{
	sigset_t set;
	int status;

	status = init_signal_set_empty(&set, "initialize a control signal mask");
	if (status != 0)
		return status;
	status = init_signal_set_add(&set, sig, "initialize a control signal mask");
	if (status != 0)
		return status;

	return init_signal_mask_update(how, &set, NULL,
				       "update a control signal mask");
}

static int
init_signal_install_status(int first_status, int signal_number,
			   const struct sigaction *action)
{
	int status = pid1_signal_install_action(sigaction, signal_number, action);

	if (status != 0)
		logmessage(LOGNAME,
			   "failed to install PID 1 handler for signal %d (status=%d)",
			   signal_number, status);
	return pid1_signal_status_merge(first_status, status);
}

static int
init_signals(int *sigusr1_status, int *sigchld_handler_status,
	     int *optional_signal_status, int *sigusr2_handler_status,
	     int *sighup_handler_status)
{
	int i;
	int first_status = 0;
	int mask_status;
	int status;
	struct sigaction sa;

	if (!sigusr1_status || !sigchld_handler_status || !optional_signal_status ||
	    !sigusr2_handler_status || !sighup_handler_status)
		return EINVAL;
	/* Keep asynchronous console supervision disabled until SIGCHLD is installed. */
	*sigusr1_status = EIO;
	*sigchld_handler_status = EIO;
	*optional_signal_status = 0;
	*sigusr2_handler_status = EIO;
	*sighup_handler_status = EIO;

	/* Prevent nested lifecycle handlers from observing partial state. */
	memset(&sa, 0, sizeof(sa));
	mask_status = init_signal_set_empty(&sa.sa_mask,
					    "initialize lifecycle signal mask");
	if (mask_status == 0)
		mask_status = init_signal_mask_add_group(
			&sa.sa_mask, signals_event_required, ARRAY_SIZE(signals_event_required),
			"initialize lifecycle signal mask");
	if (mask_status == 0)
		mask_status = init_signal_mask_add_group(
			&sa.sa_mask, signals_shutdown, ARRAY_SIZE(signals_shutdown),
			"initialize lifecycle signal mask");
	if (mask_status == 0)
		mask_status = init_signal_mask_add_group(
			&sa.sa_mask, signals_fatal, ARRAY_SIZE(signals_fatal),
			"initialize lifecycle signal mask");

	if (mask_status == 0) {
		/* Synchronous faults retain the emergency path; shutdown requests defer. */
		sa.sa_handler = catch_sig_fatal;
		for (i = 0; i < ARRAY_SIZE(signals_fatal); i++)
			first_status = init_signal_install_status(
				first_status, signals_fatal[i], &sa);

		sa.sa_handler = catch_sig_shutdown;
		for (i = 0; i < ARRAY_SIZE(signals_shutdown); i++)
			first_status = init_signal_install_status(
				first_status, signals_shutdown[i], &sa);
	} else {
		first_status = pid1_signal_status_merge(first_status, mask_status);
	}

	status = pid1_signal_ignore_broken_pipe();
	if (status != 0)
		logmessage(LOGNAME,
			   "failed to ignore PID 1 SIGPIPE (status=%d)", status);
	first_status = pid1_signal_status_merge(first_status, status);

	/* SIGCHLD reaping performs waitpid only; no stdio in signal context. */
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = catch_sig_reap;
	mask_status = init_signal_set_empty(&sa.sa_mask,
					    "initialize SIGCHLD handler mask");
	if (mask_status == 0)
		*sigchld_handler_status = init_signal_install_status(0, SIGCHLD, &sa);
	else
		*sigchld_handler_status = mask_status;
	/*
	 * SIGCHLD is a recoverable supervision optimization: init_main_loop()
	 * enables bounded periodic reaping when this handler cannot be installed.
	 * Do not merge this status into first_status, which gates router startup.
	 */

	/* Event handlers only set their corresponding sig_atomic_t flags. */
	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = catch_sig_event;
	mask_status = init_signal_set_empty(&sa.sa_mask,
					    "initialize event signal mask");
	if (mask_status == 0)
		mask_status = init_signal_mask_add_group(
			&sa.sa_mask, signals_event_required, ARRAY_SIZE(signals_event_required),
			"initialize event signal mask");
	/* A shutdown handler must not interrupt the event priority check/write. */
	if (mask_status == 0)
		mask_status = init_signal_mask_add_group(
			&sa.sa_mask, signals_shutdown, ARRAY_SIZE(signals_shutdown),
			"initialize event signal mask");
	if (mask_status == 0) {
		for (i = 0; i < ARRAY_SIZE(signals_event); i++) {
			status = init_signal_install_status(0, signals_event[i], &sa);
			if (signals_event[i] == SIGUSR1)
				*sigusr1_status = status;
			if (signals_event[i] == SIGUSR2)
				*sigusr2_handler_status = status;
			if (signals_event[i] == SIGHUP)
				*sighup_handler_status = status;
			if (pid1_signal_event_failure_is_optional(signals_event[i])) {
				if (status != 0)
					logmessage(LOGNAME,
						   "optional PID 1 event handler for signal %d unavailable (status=%d)",
						   signals_event[i], status);
				*optional_signal_status = pid1_signal_status_merge(
					*optional_signal_status, status);
			} else {
				first_status = pid1_signal_status_merge(first_status, status);
			}
		}
	} else {
		/* The event mask failure prevented every event handler install. */
		*sigusr1_status = mask_status;
		*sigusr2_handler_status = mask_status;
		*sighup_handler_status = mask_status;
		first_status = pid1_signal_status_merge(first_status, mask_status);
	}

	return first_status;
}

static int
init_time(void)
{
    static const pid1_clock_ops_t pid1_clock_ops = {
        time,
        localtime_r,
        mktime,
        stime
    };
    int status;

#if defined (USE_RTC_HCTOSYS)
    status = pid1_clock_initialize(&pid1_clock_ops, 1, SYS_START_YEAR);
#else
    status = pid1_clock_initialize(&pid1_clock_ops, 0, SYS_START_YEAR);
#endif
    if (status != 0)
        logmessage(LOGNAME, "PID 1 system clock initialization failed (status=%d)",
                   status);
    return status;
}
static int
init_nvram_node(void)
{
	const dev_t nvram_device = makedev(NVRAM_DEVICE_NODE_MAJOR,
					   NVRAM_DEVICE_NODE_MINOR);
	struct stat st;
	int saved_errno;

	if (mknod(NVRAM_DEVICE_NODE_PATH,
		  S_IFCHR | NVRAM_DEVICE_NODE_MODE, nvram_device) != 0 &&
	    errno != EEXIST) {
		saved_errno = errno;
		logmessage(LOGNAME, "Failed to create NVRAM device node: %s",
			   strerror(saved_errno));
		return -saved_errno;
	}

	/* Never chmod a symlink, regular file or a different character device. */
	if (lstat(NVRAM_DEVICE_NODE_PATH, &st) != 0) {
		saved_errno = errno;
		logmessage(LOGNAME, "Failed to inspect NVRAM device node: %s",
			   strerror(saved_errno));
		return -saved_errno;
	}
	if (!S_ISCHR(st.st_mode) || st.st_rdev != nvram_device) {
		logmessage(LOGNAME,
			   "Refusing unsafe NVRAM device node (type/device mismatch)");
		return -EPERM;
	}

	if ((st.st_uid != (uid_t)0 || st.st_gid != (gid_t)0) &&
	    chown(NVRAM_DEVICE_NODE_PATH, 0, 0) != 0) {
		saved_errno = errno;
		logmessage(LOGNAME, "Failed to set NVRAM device ownership: %s",
			   strerror(saved_errno));
		return -saved_errno;
	}
	if ((st.st_mode & 07777) != NVRAM_DEVICE_NODE_MODE &&
	    chmod(NVRAM_DEVICE_NODE_PATH, NVRAM_DEVICE_NODE_MODE) != 0) {
		saved_errno = errno;
		logmessage(LOGNAME, "Failed to restrict NVRAM device permissions: %s",
			   strerror(saved_errno));
		return -saved_errno;
	}

	if (lstat(NVRAM_DEVICE_NODE_PATH, &st) != 0) {
		saved_errno = errno;
		logmessage(LOGNAME, "Failed to recheck NVRAM device node: %s",
			   strerror(saved_errno));
		return -saved_errno;
	}
	if (!nvram_device_node_is_secure(&st, nvram_device)) {
		logmessage(LOGNAME,
			   "NVRAM device node is not root:root 0600; router start blocked");
		return -EPERM;
	}

	return 0;
}

static int
init_openvpn_tun_node(void)
{
	struct stat st;
	const dev_t tun_device = makedev(TUN_DEVICE_NODE_MAJOR,
					 TUN_DEVICE_NODE_MINOR);
	int saved_errno;

	/* /dev/net must be a root-owned directory that untrusted users cannot alter. */
	if (lstat("/dev/net", &st) != 0) {
		if (errno != ENOENT)
			return -(errno ? errno : EIO);
		if (mkdir("/dev/net", 0755) != 0 && errno != EEXIST)
			return -(errno ? errno : EIO);
		if (lstat("/dev/net", &st) != 0)
			return -(errno ? errno : EIO);
	}
	if (!S_ISDIR(st.st_mode)) {
		/* Unlink a file or symlink itself; never follow it outside /dev. */
		if (unlink("/dev/net") != 0)
			return -(errno ? errno : EIO);
		if (mkdir("/dev/net", 0755) != 0)
			return -(errno ? errno : EIO);
		if (lstat("/dev/net", &st) != 0)
			return -(errno ? errno : EIO);
	}
	if (!S_ISDIR(st.st_mode))
		return -ENOTDIR;

	if (st.st_uid != (uid_t)0 || st.st_gid != (gid_t)0) {
		if (chown("/dev/net", 0, 0) != 0)
			return -(errno ? errno : EIO);
		if (lstat("/dev/net", &st) != 0)
			return -(errno ? errno : EIO);
	}
	/*
	 * OpenVPN's generated server config drops to nobody:nogroup. The path
	 * must therefore remain searchable by non-root users even after the
	 * daemon drops privileges or reopens the persistent TUN endpoint.
	 */
	if (!tun_device_directory_is_secure(&st)) {
		if (chmod("/dev/net", 0755) != 0)
			return -(errno ? errno : EIO);
	}
	if (lstat("/dev/net", &st) != 0)
		return -(errno ? errno : EIO);
	if (!tun_device_directory_is_secure(&st))
		return -EPERM;

	/* lstat is intentional: a symlink or ordinary file is not a TUN device. */
	if (lstat(TUN_DEVICE_NODE_PATH, &st) == 0) {
		if (tun_device_node_is_secure(&st, tun_device))
			return 0;
		if (S_ISDIR(st.st_mode)) {
			if (rmdir(TUN_DEVICE_NODE_PATH) != 0)
				return -(errno ? errno : EIO);
		} else if (unlink(TUN_DEVICE_NODE_PATH) != 0) {
			return -(errno ? errno : EIO);
		}
	} else if (errno != ENOENT) {
		return -(errno ? errno : EIO);
	}

	if (mknod(TUN_DEVICE_NODE_PATH, S_IFCHR | TUN_DEVICE_NODE_MODE,
		  tun_device) != 0) {
		saved_errno = errno ? errno : EIO;
		/* A concurrent root setup is acceptable only after full validation. */
		if (saved_errno == EEXIST &&
		    lstat(TUN_DEVICE_NODE_PATH, &st) == 0 &&
		    tun_device_node_is_secure(&st, tun_device))
			return 0;
		return -saved_errno;
	}
	if (chown(TUN_DEVICE_NODE_PATH, 0, 0) != 0) {
		saved_errno = errno ? errno : EIO;
		unlink(TUN_DEVICE_NODE_PATH);
		return -saved_errno;
	}
	if (chmod(TUN_DEVICE_NODE_PATH, TUN_DEVICE_NODE_MODE) != 0) {
		saved_errno = errno ? errno : EIO;
		unlink(TUN_DEVICE_NODE_PATH);
		return -saved_errno;
	}
	if (lstat(TUN_DEVICE_NODE_PATH, &st) != 0) {
		saved_errno = errno ? errno : EIO;
		unlink(TUN_DEVICE_NODE_PATH);
		return -saved_errno;
	}
	if (!tun_device_node_is_secure(&st, tun_device)) {
		unlink(TUN_DEVICE_NODE_PATH);
		return -EPERM;
	}

	return 0;
}

#if defined(USE_HW_NAT) || defined(USE_MTK_AES)
static int
init_optional_device_node(const char *path, dev_t device)
{
	struct stat st;
	int saved_errno;

	if (!path || path[0] != '/')
		return -EINVAL;

	if (mknod(path, S_IFCHR | RC_BOOT_DEVICE_NODE_MODE, device) != 0 &&
	    errno != EEXIST) {
		saved_errno = errno ? errno : EIO;
		return -saved_errno;
	}

	/* EEXIST is safe only when the existing path is the exact device. */
	if (lstat(path, &st) != 0) {
		saved_errno = errno ? errno : EIO;
		return -saved_errno;
	}
	if (!rc_boot_device_node_is_secure(&st, device))
		return -EPERM;

	return 0;
}
#endif

#if defined(USE_HW_NAT) || defined(USE_MTK_AES) || defined(APP_OPENVPN)
static int
init_nodes_record_optional_status(int first_status, const char *path,
				  int status)
{
	if (status != 0) {
		logmessage(LOGNAME,
			   "optional boot device %s is unavailable or unsafe (status=%d); dependent feature may be unavailable",
			   path, status);
		if (first_status == 0)
			first_status = status;
	}
	return first_status;
}
#endif

static int
init_nodes(int *optional_status)
{
	int nvram_result;
	int first_optional_status = 0;

	nvram_result = init_nvram_node();
#if defined (USE_HW_NAT)
	{
		int status = init_optional_device_node("/dev/hwnat0",
						      makedev(220, 0));
		first_optional_status = init_nodes_record_optional_status(
			first_optional_status, "/dev/hwnat0", status);
	}
#endif
#if defined (USE_MTK_AES)
	{
		int status = init_optional_device_node("/dev/crypto",
						      makedev(10, 60));
		first_optional_status = init_nodes_record_optional_status(
			first_optional_status, "/dev/crypto", status);
	}
#endif
#if defined (APP_OPENVPN)
	{
		int tun_status = init_openvpn_tun_node();
		first_optional_status = init_nodes_record_optional_status(
			first_optional_status, TUN_DEVICE_NODE_PATH, tun_status);
	}
#endif
	if (optional_status)
		*optional_status = first_optional_status;

	return nvram_result;
}


static int
init_mdev(void)
{
	FILE *fp = NULL;
	init_mdev_config_stage_t staged;
	const char *mdev_conf = "/etc/mdev.conf";
	int ret;
	int hotplug_result;
	int hotplug_errno;

	ret = init_mdev_config_open(mdev_conf, &staged, &fp);
	if (ret != 0) {
		if (init_mdev_config_remove_staged(&staged) != 0) {
			int cleanup_errno = errno > 0 ? errno : EIO;
			int release_status = init_mdev_config_release_parent(&staged);

			logmessage(LOGNAME,
				   "mdev configuration stage cleanup failed; orphaned stage %s (unlink status=%d, parent release=%d)",
				   staged.stage_name[0] ? staged.stage_name : "(unknown)",
				   cleanup_errno, release_status);
		}
		logmessage(LOGNAME, "Failed to stage mdev configuration: %s",
			   strerror(-ret));
		return ret;
	}

	/*
	 * BusyBox mdev applies POSIX extended regexes to the complete device
	 * name. Keep kernel indexes and partition suffixes variable-length:
	 * mmcblk0p10, sda10 and multi-letter SCSI disks must reach their handlers.
	 */
	fprintf(fp, "%s\n", "# <device regex> <uid>:<gid> <octal permissions> [<@|$|*> <command>]");
#if defined (USE_MMC_SUPPORT)
	fprintf(fp, "%s 0:0 0660 %s/sbin/%s $MDEV $ACTION\n", INIT_MDEV_REGEX_MMC_DISK,      "*", "mdev_mmc");
	fprintf(fp, "%s 0:0 0660 %s/sbin/%s $MDEV $ACTION\n", INIT_MDEV_REGEX_MMC_PARTITION, "*", "mdev_mmc");
#endif
#if defined (USE_BLK_DEV_SD)
	fprintf(fp, "%s 0:0 0660 %s/sbin/%s $MDEV $ACTION\n", INIT_MDEV_REGEX_SD_DISK,      "*", "mdev_sd");
	fprintf(fp, "%s 0:0 0660 %s/sbin/%s $MDEV $ACTION\n", INIT_MDEV_REGEX_SD_PARTITION, "*", "mdev_sd");
#endif
#if defined (USE_USB_SUPPORT)
	fprintf(fp, "%s 0:0 0660 %s/sbin/%s $MDEV $ACTION\n", INIT_MDEV_REGEX_USB_PRINTER, "*", "mdev_lp");
	fprintf(fp, "%s 0:0 0660 %s/sbin/%s $MDEV $ACTION\n", INIT_MDEV_REGEX_SG,          "@", "mdev_sg");
	fprintf(fp, "%s 0:0 0660 %s/sbin/%s $MDEV $ACTION\n", INIT_MDEV_REGEX_SR,          "@", "mdev_sr");
	fprintf(fp, "%s 0:0 0660 %s/sbin/%s $MDEV $ACTION\n", INIT_MDEV_REGEX_WETH,        "*", "mdev_net");
	fprintf(fp, "%s 0:0 0660 %s/sbin/%s $MDEV $ACTION\n", INIT_MDEV_REGEX_WWAN,        "*", "mdev_net");
	fprintf(fp, "%s 0:0 0660 %s/sbin/%s $MDEV $ACTION\n", INIT_MDEV_REGEX_CDC_WDM,     "*", "mdev_wdm");
	fprintf(fp, "%s 0:0 0660 %s/sbin/%s $MDEV $ACTION\n", INIT_MDEV_REGEX_TTY_USB,     "*", "mdev_tty");
	fprintf(fp, "%s 0:0 0660 %s/sbin/%s $MDEV $ACTION\n", INIT_MDEV_REGEX_TTY_ACM,     "*", "mdev_tty");
	fprintf(fp, "%s 0:0 %s\n", INIT_MDEV_REGEX_VIDEO, "0660");
#endif
	fprintf(fp, "%s 0:0 %s\n", "null", "0666");
	fprintf(fp, "%s 0:0 %s\n", "zero", "0666");
	fprintf(fp, "%s 0:0 %s\n", "full", "0666");
	fprintf(fp, "%s 0:0 %s\n", "random", "0666");
	fprintf(fp, "%s 0:0 %s\n", "urandom", "0444");

	ret = init_mdev_config_publish(&fp, &staged);
	if (ret != 0) {
		if (init_mdev_config_remove_staged(&staged) != 0) {
			int cleanup_errno = errno > 0 ? errno : EIO;
			int release_status = init_mdev_config_release_parent(&staged);

			logmessage(LOGNAME,
				   "mdev configuration publication cleanup failed; orphaned stage %s (unlink status=%d, parent release=%d)",
				   staged.stage_name[0] ? staged.stage_name : "(unknown)",
				   cleanup_errno, release_status);
		}
		logmessage(LOGNAME, "Failed to publish mdev configuration (%s); stage entry: %s",
			   strerror(-ret),
			   staged.stage_name[0] ? staged.stage_name : "(already renamed or cleaned)");
		return ret;
	}

	errno = 0;
	hotplug_result = fput_string("/proc/sys/kernel/hotplug", "/sbin/mdev");
	if (hotplug_result != 0) {
		hotplug_errno = (hotplug_result > 0) ? hotplug_result :
				((errno > 0) ? errno : EIO);
		logmessage(LOGNAME, "Failed to activate mdev kernel hotplug handler: %s",
			   strerror(hotplug_errno));
		return -hotplug_errno;
	}

	return 0;
}
static int
init_sysctl_record_status(int first_status, const char *setting, int status)
{
	if (status != 0) {
		logmessage(LOGNAME,
			   "early boot sysctl initialization failed for %s (status=%d)",
			   setting, status);
		if (first_status == 0)
			first_status = status;
	}
	return first_status;
}

static int
init_sysctl(void)
{
	int first_status = 0;
	int status;

	status = fput_int("/proc/sys/kernel/panic", 1);
	first_status = init_sysctl_record_status(first_status, "/proc/sys/kernel/panic", status);

	status = fput_int("/proc/sys/net/core/rmem_max", KERNEL_NET_CORE_RMEM);
	first_status = init_sysctl_record_status(first_status, "/proc/sys/net/core/rmem_max", status);
	status = fput_int("/proc/sys/net/core/wmem_max", KERNEL_NET_CORE_WMEM);
	first_status = init_sysctl_record_status(first_status, "/proc/sys/net/core/wmem_max", status);

	status = set_interface_conf_int("ipv4", "all", "rp_filter", 0);
	first_status = init_sysctl_record_status(first_status, "net.ipv4.conf.all.rp_filter", status);

	status = fput_int("/proc/sys/vm/min_free_kbytes", KERNEL_MIN_FREE_KBYTES);
	first_status = init_sysctl_record_status(first_status, "/proc/sys/vm/min_free_kbytes", status);
	status = fput_int("/proc/sys/vm/overcommit_memory", 0);
	first_status = init_sysctl_record_status(first_status, "/proc/sys/vm/overcommit_memory", status);

	status = set_tcp_tweaks();
	first_status = init_sysctl_record_status(first_status, "TCP performance sysctls", status);

#if defined (USE_IPV6)
	status = control_if_ipv6_all(0);
	first_status = init_sysctl_record_status(first_status, "net.ipv6.conf.{default,all}.disable_ipv6", status);
#else
	status = set_libc_gai(1);
	first_status = init_sysctl_record_status(first_status, "/etc/gai.conf", status);
#endif
	return first_status;
}

/* Main loop */
void
init_schedule_alarm_earliest(unsigned int seconds)
{
	int status;
	int fallback_status;

	status = pid1_signal_alarm_schedule_earliest_with_fallback(
		&alarm_fallback_state, seconds, &fallback_status);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot schedule PID 1 retry alarm (delay=%u, status=%d); bounded polling fallback %s",
			   seconds, status,
			   fallback_status == 0 ? "armed" : "failed");
		if (fallback_status != 0)
			logmessage(LOGNAME,
				   "cannot preserve PID 1 retry deadline (delay=%u, status=%d)",
				   seconds, fallback_status);
	}
}

/*
 * Restore PID 1's pre-wait signal mask. If that fails, explicitly unblock the
 * full queued-work set. If both operations fail, keep reaping children and
 * retry the unblock before the main loop can wait or re-block those signals.
 */
static int
init_main_loop_restore_work_mask(int *original_mask_ready,
				 int *wait_mask_ready,
				 int *work_mask_recovery_pending,
				 const sigset_t *original_mask,
				 const sigset_t *wait_mask,
				 const char *operation)
{
	int fallback_status = 0;
	int restore_status;

	if (!original_mask_ready || !wait_mask_ready ||
	    !work_mask_recovery_pending || !wait_mask || !operation ||
	    (*original_mask_ready && !original_mask))
		return EINVAL;
	if (!*original_mask_ready)
		return 0;

	restore_status = pid1_signal_alarm_fallback_wait_restore_mask(
		*original_mask_ready, original_mask, wait_mask,
		sigprocmask, &fallback_status);
	if (restore_status == 0)
		return 0;

	*wait_mask_ready = 0;
	signal_state.reap_pending = 1;
	if (fallback_status == 0) {
		/* The previous saved mask is no longer authoritative; capture a fresh one. */
		*original_mask_ready = 0;
		logmessage(LOGNAME,
			   "PID 1 could not %s (status=%d); queued-work signals were safely unblocked",
			   operation, restore_status);
	} else {
		*work_mask_recovery_pending = 1;
		pid1_sigchld_reap_polling = 1;
		logmessage(LOGNAME,
			   "PID 1 could not %s or unblock queued-work signals (status=%d, fallback_status=%d); bounded recovery polling active",
			   operation, restore_status, fallback_status);
	}
	return restore_status;
}


void
init_main_loop(void)
{
	int shutdown_handled = 0;
	int router_ready;
	int router_init_status = INIT_ROUTER_RESULT_FATAL;
	int nvram_node_result;
	int optional_node_status = 0;
	int dev_init_status, dev_init_errno, dev_init_wait_status;
	int early_boot_status;
	int early_sysctl_status;
	int console_status;
	int chdir_result, chdir_errno, directory_status;
	int setsid_result, setsid_errno, session_status;
	pid_t pid1_id, pid1_session;
	int session_query_errno;
	int environment_status = 0;
	int optional_environment_status = 0;
	int environment_index = 0;
	int putenv_result, putenv_errno;
	int mdev_status;
	int signal_status = 0;
	int optional_signal_status = 0;
	int mask_status;
	int usr1_handler_status = EIO;
	int sigusr2_handler_status = EIO;
	int sigusr2_safety_status;
	int sighup_handler_status = EIO;
	int sighup_safety_status;
	int fallback_status;
	struct timespec fallback_remaining, fallback_wait_request;
	int sigchld_handler_status = EIO;
	int usr1_block_status;
	int usr1_unblock_status;
	int wait_mask_build_status = 0;
	int wait_mask_ready = 0;
	int original_mask_ready = 0;
	int work_mask_recovery_pending = 0;
	init_mdev_retry_state_t mdev_retry_state = { 0 };
	int i;
	sigset_t wait_mask, original_mask;

	umask(0000);

	/* Basic initialization */
	early_boot_status = init_time();
	errno = 0;
#if BOARD_RAM_SIZE > 32
	dev_init_wait_status = system("/sbin/dev_init.sh");
#else
	dev_init_wait_status = system("/sbin/dev_init.sh -l");
#endif
	dev_init_errno = errno;
	dev_init_status = rc_service_system_command_status(
		dev_init_wait_status, dev_init_errno);
	if (dev_init_status != 0)
		logmessage(LOGNAME,
			   "required device/filesystem initialization failed (status=%d, errno=%d); router startup disabled",
			   dev_init_status, dev_init_errno);
	nvram_node_result = init_nodes(&optional_node_status);
	if (nvram_node_result != 0)
		logmessage(LOGNAME, "NVRAM device is unavailable or unsafe; router startup remains in recovery mode");
	mdev_status = init_mdev();
	init_mdev_retry_state_begin(&mdev_retry_state, dev_init_status,
				    mdev_status);
	if (mdev_status != 0) {
		if (init_mdev_retry_state_is_pending(&mdev_retry_state))
			logmessage(LOGNAME,
				   "mdev initialization failed (status=%d); deferred retry scheduled",
				   mdev_status);
		else
			logmessage(LOGNAME,
				   "mdev initialization failed (status=%d); hotplug handling may be unavailable",
				   mdev_status);
	}
	early_sysctl_status = init_sysctl();
	/*
	 * Keep the first failure in operation order: clock, optional boot nodes,
	 * mdev publication, early sysctls, then console setup. Optional-node
	 * checks run before mdev; the early sysctls run after mdev setup.
	 */
	early_boot_status = init_router_result_first_error(early_boot_status,
						       optional_node_status);
	early_boot_status = init_router_result_first_error(early_boot_status,
						       mdev_status);
	early_boot_status = init_router_result_first_error(early_boot_status,
						       early_sysctl_status);
	/* Clock, optional nodes, mdev, sysctl and console errors degrade boot; NVRAM remains fatal. */


	errno = 0;
	chdir_result = chdir("/");
	chdir_errno = errno;
	directory_status = init_router_result_from_chdir(chdir_result,
						 chdir_errno);
	if (directory_status != 0)
		logmessage(LOGNAME,
			   "PID 1 working-directory setup failed (status=%d); router startup disabled",
			   directory_status);
	errno = 0;
	setsid_result = setsid();
	setsid_errno = errno;
	if (setsid_result < 0 && setsid_errno == EPERM) {
		/* EPERM is expected only when PID 1 is already a session leader. */
		pid1_id = getpid();
		errno = 0;
		pid1_session = getsid(0);
		session_query_errno = errno;
		if (pid1_session < 0) {
			session_status = session_query_errno > 0 ?
				session_query_errno : EIO;
		} else {
			session_status = init_router_result_from_setsid(
				setsid_result, setsid_errno,
				init_router_session_identity_matches(pid1_id,
						       getpgrp(), pid1_session));
		}
	} else {
		session_status = init_router_result_from_setsid(
			setsid_result, setsid_errno, 0);
	}
	if (session_status != 0)
		logmessage(LOGNAME,
			   "PID 1 session setup failed (status=%d); router startup disabled",
			   session_status);

	/*
	 * TIOCSCTTY requires a session leader. Establish and validate PID 1's
	 * session before opening the console so the terminal can be claimed by
	 * the final session and foreground process group.
	 */
	if (session_status != 0) {
		console_status = session_status;
		noconsole = 1;
		logmessage(LOGNAME,
			   "PID 1 console setup skipped because session setup failed (status=%d); recovery shell disabled",
			   session_status);
	} else {
		console_status = init_console(0);
		if (console_status != 0) {
			noconsole = 1;
			logmessage(LOGNAME,
				   "PID 1 console setup failed (status=%d); recovery shell disabled",
				   console_status);
		}
	}
	if (console_status != 0)
		early_boot_status = init_router_result_first_error(early_boot_status,
						       console_status);

	/* Publish PATH first; optional identity variables only degrade startup. */
	{
		const char *const *e;
		for (e = environment; *e; e++) {
			errno = 0;
			putenv_result = putenv((char *) *e);
			putenv_errno = errno;
			if (environment_index < INIT_ROUTER_REQUIRED_ENVIRONMENT_COUNT)
				environment_status = init_router_result_from_putenv(
					environment_status, putenv_result, putenv_errno);
			else
				optional_environment_status = init_router_result_from_putenv(
					optional_environment_status, putenv_result, putenv_errno);
			environment_index++;
		}
		if (environment_status != 0)
			logmessage(LOGNAME,
				   "PID 1 required PATH setup failed (status=%d); router startup disabled",
				   environment_status);
		if (optional_environment_status != 0)
			logmessage(LOGNAME,
				   "PID 1 optional SHELL/USER/HOME setup incomplete (status=%d); router continues degraded",
				   optional_environment_status);
	}

	/*
	 * Block SIGUSR1 before installing its handler. Any early notification is
	 * queued until the handler is known to be safe; failed installation keeps
	 * the signal blocked rather than restoring its default terminating action.
	 */
	usr1_block_status = control_signal(SIGUSR1, SIG_BLOCK);
	signal_status = pid1_signal_status_merge(signal_status, usr1_block_status);

	/* Setup signal handlers while SIGUSR1 is blocked. */
	signal_status = pid1_signal_status_merge(
		signal_status, init_signals(&usr1_handler_status, &sigchld_handler_status,
					    &optional_signal_status, &sigusr2_handler_status,
					    &sighup_handler_status));
	if (pid1_signal_reap_polling_required(sigchld_handler_status)) {
		pid1_sigchld_reap_polling = 1;
		logmessage(LOGNAME,
			   "PID 1 SIGCHLD handler unavailable; enabling periodic child reaping (status=%d)",
			   sigchld_handler_status);
	}
	if (signal_status != 0)
		logmessage(LOGNAME,
			   "PID 1 signal setup incomplete (status=%d); router startup disabled",
			   signal_status);

	/* Schedule retry only after SIGALRM handler installation. */
	if (signal_status == 0 && init_mdev_retry_state_is_pending(&mdev_retry_state))
		init_schedule_alarm_earliest(INIT_MDEV_RETRY_DELAY_SECONDS);

	/*
	 * SIGHUP and SIGUSR2 are reserved no-op events. Each needs either its
	 * installed handler or a successful block; losing both protections would
	 * expose PID 1 to the signal's terminating default disposition.
	 */
	mask_status = control_signal(SIGUSR2, SIG_BLOCK);
	sigusr2_safety_status = pid1_signal_reserved_event_safety_status(
		sigusr2_handler_status, mask_status);
	signal_status = pid1_signal_status_merge(signal_status, sigusr2_safety_status);
	if (mask_status != 0)
		optional_signal_status = pid1_signal_status_merge(
			optional_signal_status, mask_status);
	if (sigusr2_safety_status != 0)
		logmessage(LOGNAME,
			   "PID 1 cannot safely handle reserved SIGUSR2; router startup disabled (handler=%d, block=%d)",
			   sigusr2_handler_status, mask_status);
	else if (mask_status != 0)
		logmessage(LOGNAME,
			   "PID 1 could not block reserved SIGUSR2; its installed no-op handler remains active (status=%d)",
			   mask_status);

	/* Block SIGHUP if its no-op handler could not be installed. */
	mask_status = control_signal(SIGHUP, SIG_BLOCK);
	sighup_safety_status = pid1_signal_reserved_event_safety_status(
		sighup_handler_status, mask_status);
	signal_status = pid1_signal_status_merge(signal_status, sighup_safety_status);
	if (mask_status != 0)
		optional_signal_status = pid1_signal_status_merge(
			optional_signal_status, mask_status);
	if (sighup_safety_status != 0)
		logmessage(LOGNAME,
			   "PID 1 cannot safely handle reserved SIGHUP; router startup disabled (handler=%d, block=%d)",
			   sighup_handler_status, mask_status);
	else if (mask_status != 0)
		logmessage(LOGNAME,
			   "PID 1 could not block reserved SIGHUP; its installed no-op handler remains active (status=%d)",
			   mask_status);

	/*
	 * Release SIGUSR1 before router startup. Its handler only records a
	 * sig_atomic_t flag; queued work is drained later by the main loop after
	 * router_ready is established. Treat release failure as a required host
	 * prerequisite so services never start without their notification path.
	 */
	if (pid1_signal_usr1_unblock_allowed(usr1_handler_status,
					     usr1_block_status)) {
		mask_status = control_signal(SIGUSR1, SIG_UNBLOCK);
		usr1_unblock_status = pid1_signal_usr1_unblock_status(
			usr1_handler_status, usr1_block_status, mask_status);
	} else {
		usr1_unblock_status = pid1_signal_usr1_unblock_status(
			usr1_handler_status, usr1_block_status, 0);
	}
	signal_status = pid1_signal_status_merge(signal_status,
						 usr1_unblock_status);
	if (usr1_unblock_status != 0)
		logmessage(LOGNAME,
			   "PID 1 SIGUSR1 release failed; router startup disabled (status=%d)",
			   usr1_unblock_status);

	/* Required host prerequisites gate router init; service errors are degraded, not fatal. */
	if (dev_init_status == 0 && nvram_node_result == 0 &&
	    directory_status == 0 && session_status == 0 && environment_status == 0 && signal_status == 0)
		router_init_status = init_router();
	router_init_status = init_router_result_merge_sysctl_status(
		router_init_status, early_boot_status);
	router_init_status = init_router_result_merge_boot_status(
		router_init_status, optional_environment_status);
	/* Reserved SIGHUP/SIGUSR2 protection failures are degraded only if a handler remains installed. */
	router_init_status = init_router_result_merge_boot_status(
		router_init_status, optional_signal_status);
	router_ready = (dev_init_status == 0 &&
		       nvram_node_result == 0 &&
		       directory_status == 0 && session_status == 0 &&
		       environment_status == 0 &&
		       signal_status == 0 &&
		       init_router_status_is_ready(router_init_status));
	if (!router_ready) {
		if (noconsole)
			logmessage(LOGNAME, "Router startup failed; recovery shell unavailable");
		else
			logmessage(LOGNAME, "Router startup failed; console recovery remains available");
	}
	else if (init_router_status_is_degraded(router_init_status))
		logmessage(LOGNAME,
			   "Router startup reached ready state with degraded service status; PID 1 event handling remains enabled");


	/*
	 * Build the queued-work mask before using it. A failed mask operation
	 * falls back to polling; never pass an uninitialized old mask to
	 * sigsuspend().
	 */
	errno = 0;
	if (sigemptyset(&wait_mask) < 0)
		wait_mask_build_status = errno > 0 ? errno : EIO;
	if (wait_mask_build_status == 0) {
		errno = 0;
		if (sigaddset(&wait_mask, SIGUSR1) < 0)
			wait_mask_build_status = errno > 0 ? errno : EIO;
		errno = 0;
		if (sigaddset(&wait_mask, SIGALRM) < 0 &&
		    wait_mask_build_status == 0)
			wait_mask_build_status = errno > 0 ? errno : EIO;
		for (i = 0; i < ARRAY_SIZE(signals_shutdown); i++) {
			errno = 0;
			if (sigaddset(&wait_mask, signals_shutdown[i]) < 0 &&
			    wait_mask_build_status == 0)
				wait_mask_build_status = errno > 0 ? errno : EIO;
		}
		/* Keep child exits pending until sigsuspend atomically begins its wait. */
		if (wait_mask_build_status == 0)
			wait_mask_build_status = init_signal_set_add(
				&wait_mask, SIGCHLD,
				"block child-reap notifications while waiting");
	}
	if (wait_mask_build_status == 0) {
		mask_status = init_signal_mask_update(SIG_BLOCK, &wait_mask,
						     &original_mask,
						     "block queued work signals");
		if (mask_status == 0) {
			wait_mask_ready = 1;
			original_mask_ready = 1;
		}
	} else {
		logmessage(LOGNAME,
			   "PID 1 could not build queued-work signal mask; using recovery polling (status=%d)",
			   wait_mask_build_status);
	}

	/* Loop forever */
	for (;;) {
		/*
		 * A failed SIG_SETMASK plus failed SIG_UNBLOCK must never strand PID 1
		 * with notifications and child-exit signals permanently blocked.
		 * Retry outside the wait loop, with one-second pacing and child polling.
		 */
		if (work_mask_recovery_pending) {
			mask_status = init_signal_mask_update(
				SIG_UNBLOCK, &wait_mask, NULL,
				"retry unblocking queued work signals after mask recovery failure");
			if (mask_status == 0) {
				work_mask_recovery_pending = 0;
				original_mask_ready = 0;
				wait_mask_ready = 0;
				signal_state.reap_pending = 1;
				logmessage(LOGNAME,
					   "PID 1 restored queued-work signal delivery; normal event waiting may resume");
			} else {
				pid1_sigchld_reap_polling = 1;
				signal_state.reap_pending = 1;
				logmessage(LOGNAME,
					   "PID 1 queued-work signal unblock retry failed (status=%d); continuing bounded recovery polling",
					   mask_status);
				if (pid1_signal_mask_recovery_retry_required(
					    work_mask_recovery_pending, mask_status,
					    signal_state.shutdown_pending)) {
					pid1_signal_reap_available_children(&signal_state, waitpid);
					sleep(1U);
					continue;
				}
			}
		}

		/* Wait until an event or a deferred shutdown request is pending. */
		while (!work_mask_recovery_pending &&
		       !signal_state.usr1_pending &&
		       !signal_state.alarm_pending &&
		       !signal_state.reap_pending &&
		       (!signal_state.shutdown_pending || shutdown_handled)) {
			/* Poll while children exist; otherwise still launch a recovery shell. */
			if (pid1_signal_reap_polling_should_yield(
				    pid1_sigchld_reap_polling, noconsole,
				    signal_state.console_shell_pid))
				break;
			if (pid1_signal_take_console_shell_reaped(&signal_state) &&
			    !signal_state.shutdown_pending) {
				unsigned int console_shell_retry_delay =
					pid1_console_retry_delay_seconds();

				/* A broken/missing shell must not spin PID 1 through fork/exec. */
				while (pid1_console_retry_should_wait(
					       console_shell_retry_delay,
					       signal_state.shutdown_pending))
					console_shell_retry_delay = sleep(console_shell_retry_delay);
				if (signal_state.shutdown_pending)
					break;
			}
			/*
			 * A failed getitimer()/setitimer() must not strand deferred mdev
			 * or hotplug work while PID 1 waits for signals. Keep the exact
			 * nanosleep remainder across EINTR so unrelated signals cannot
			 * postpone the retry indefinitely by restarting a full interval.
			 */
			if (alarm_fallback_state.remaining.tv_sec != 0 ||
			    alarm_fallback_state.remaining.tv_nsec != 0L) {
				/*
				 * The queued-work wait mask blocks SIGTERM, SIGUSR1, SIGALRM and
				 * SIGCHLD. Restore the original mask while polling so shutdown,
				 * notifications and child exits can interrupt the fallback wait.
				 * One-second slices bound the check-to-sleep race; elapsed time is
				 * subtracted from the original deadline across every interruption.
				 */
				if (original_mask_ready) {
					mask_status = init_main_loop_restore_work_mask(
						&original_mask_ready, &wait_mask_ready,
						&work_mask_recovery_pending,
						&original_mask, &wait_mask,
						"restore the original mask for retry polling");
					if (mask_status != 0) {
						sleep(1U);
						continue;
					}
					wait_mask_ready = 0;
				}

				/* A queued signal may have arrived as the original mask was restored. */
				if (!signal_state.usr1_pending &&
				    !signal_state.alarm_pending &&
				    !signal_state.reap_pending &&
				    !signal_state.shutdown_pending) {
					fallback_status =
						pid1_signal_alarm_fallback_wait_slice(
							&alarm_fallback_state,
							&fallback_wait_request);
					if (fallback_status != 0) {
						logmessage(LOGNAME,
							   "invalid PID 1 retry polling deadline (status=%d)",
							   fallback_status);
						pid1_signal_alarm_fallback_clear(
							&alarm_fallback_state);
						signal_state.alarm_pending = 1;
					} else {
						fallback_remaining.tv_sec = 0;
						fallback_remaining.tv_nsec = 0L;
						errno = 0;
						if (nanosleep(&fallback_wait_request,
							      &fallback_remaining) == 0 ||
						    errno == EINTR) {
							fallback_status =
								pid1_signal_alarm_fallback_advance(
									&alarm_fallback_state,
									&fallback_wait_request,
									&fallback_remaining);
							if (fallback_status != 0) {
								logmessage(LOGNAME,
									   "cannot retain PID 1 retry polling deadline (status=%d)",
									   fallback_status);
								pid1_signal_alarm_fallback_clear(
									&alarm_fallback_state);
								signal_state.alarm_pending = 1;
							} else if (pid1_signal_alarm_fallback_remaining_expired(
								   &alarm_fallback_state.remaining)) {
								pid1_signal_alarm_fallback_clear(
									&alarm_fallback_state);
								signal_state.alarm_pending = 1;
							}
						} else {
							fallback_status = errno > 0 ? errno : EIO;
							logmessage(LOGNAME,
								   "PID 1 retry nanosleep failed (status=%d); using one-second recovery wait",
								   fallback_status);
							if (sleep(1U) == 0) {
								pid1_signal_alarm_fallback_clear(
									&alarm_fallback_state);
								signal_state.alarm_pending = 1;
							}
						}
					}
				}

				if (original_mask_ready) {
					mask_status =
						pid1_signal_alarm_fallback_wait_block_mask(
							original_mask_ready, &wait_mask,
							sigprocmask);
					if (mask_status == 0) {
						wait_mask_ready = 1;
					} else {
						wait_mask_ready = 0;
						logmessage(LOGNAME,
							   "cannot reblock PID 1 work signals after retry polling (status=%d)",
							   mask_status);
					}
				}
				if (pid1_sigchld_reap_polling)
					break;
				continue;
			}
			if (!wait_mask_ready && !signal_state.shutdown_pending) {
				if (wait_mask_build_status != 0) {
					if (pid1_signal_console_shell_recovery_start_allowed(
						    wait_mask_build_status, noconsole,
						    signal_state.shutdown_pending,
						    signal_state.console_shell_pid)) {
						/*
						 * Keep the recovery console interactive while the
						 * normal-context reaper services every child. When
						 * SIGCHLD delivery works, run_shell() still blocks
						 * it around fork/PID publication.
						 */
						if (run_shell(0,
							      pid1_signal_console_shell_async_allowed(
								      sigchld_handler_status,
								      pid1_sigchld_reap_polling),
							      sigchld_handler_status) < 0)
							sleep(1);
					} else {
						sleep(1);
					}
					/*
					 * If SIGCHLD delivery is unavailable and the recovery-shell
					 * fork failed, let the outer loop drain unrelated children.
					 */
					if (pid1_signal_reap_polling_after_shell_start_failure_should_yield(
						    pid1_sigchld_reap_polling,
						    signal_state.console_shell_pid))
						break;
					continue;
				}
				mask_status = init_signal_mask_update(
					SIG_BLOCK, &wait_mask,
					original_mask_ready ? NULL : &original_mask,
					"retry blocking queued work signals");
				if (mask_status != 0) {
					if (pid1_sigchld_reap_polling)
						break;
					sleep(1);
					continue;
				}
				original_mask_ready = 1;
				wait_mask_ready = 1;
			}
			if (!noconsole && !signal_state.shutdown_pending &&
			    !signal_state.console_shell_pid) {
				/* Keep console setup from starving a signal that arrives now. */
				mask_status = init_main_loop_restore_work_mask(
					&original_mask_ready, &wait_mask_ready,
					&work_mask_recovery_pending,
					&original_mask, &wait_mask,
					"restore the original mask before console shell startup");
				if (mask_status != 0) {
					sleep(1U);
					continue;
				}
				wait_mask_ready = 0;
				if (run_shell(0, pid1_signal_console_shell_async_allowed(
					    sigchld_handler_status,
					    pid1_sigchld_reap_polling),
					    sigchld_handler_status) < 0)
					sleep(1);
				mask_status = init_signal_mask_update(
					SIG_BLOCK, &wait_mask, NULL,
					"reblock queued work signals after console shell");
				if (mask_status == 0)
					wait_mask_ready = 1;
				else {
					sleep(1);
					if (pid1_sigchld_reap_polling)
						break;
				}
				/* A failed shell start must not starve the periodic child drain. */
				if (pid1_sigchld_reap_polling &&
				    !signal_state.console_shell_pid)
					break;
			} else if (!signal_state.shutdown_pending) {
				errno = 0;
				if (sigsuspend(&original_mask) < 0 && errno != EINTR) {
					int suspend_error_status = errno > 0 ? errno : EIO;

					wait_mask_ready = 0;
					(void)init_main_loop_restore_work_mask(
						&original_mask_ready, &wait_mask_ready,
						&work_mask_recovery_pending,
						&original_mask, &wait_mask,
						"recover the queued-work mask after sigsuspend failure");
					logmessage(LOGNAME,
						   "PID 1 sigsuspend failed; retrying mask setup (status=%d)",
						   suspend_error_status);
					sleep(1U);
				}
			}
		}

		/*
		 * SIGCHLD handlers have finite child-count and EINTR budgets.
		 * Continue a deferred WNOHANG drain here, outside signal context,
		 * and pace persistent interruption so PID 1 cannot spin.
		 */
		if ((signal_state.reap_pending || pid1_sigchld_reap_polling) &&
		    !signal_state.shutdown_pending) {
			pid1_signal_reap_available_children(&signal_state, waitpid);
			if (pid1_sigchld_reap_polling) {
				sigset_t child_reap_mask;
				int mask_recovery_status;

				mask_recovery_status = init_signal_set_empty(
					&child_reap_mask, "prepare SIGCHLD delivery recovery");
				if (mask_recovery_status == 0)
					mask_recovery_status = init_signal_set_add(
						&child_reap_mask, SIGCHLD,
						"recover SIGCHLD delivery");
				if (mask_recovery_status == 0)
					mask_recovery_status = init_signal_mask_update(
						SIG_UNBLOCK, &child_reap_mask, NULL,
						"restore SIGCHLD delivery for child reaping");
				if (pid1_signal_reap_polling_can_resume(
					    sigchld_handler_status, mask_recovery_status)) {
					pid1_sigchld_reap_polling = 0;
					logmessage(LOGNAME,
						   "PID 1 restored SIGCHLD delivery; normal child supervision resumed");
				} else if (sigchld_handler_status == 0) {
					logmessage(LOGNAME,
						   "PID 1 child polling remains active until SIGCHLD delivery can be restored (status=%d)",
						   mask_recovery_status);
				}
			}
			if (signal_state.reap_pending || pid1_sigchld_reap_polling)
				sleep(1);
		}

		/* Ordinary termination signals are handled outside signal context. */
		if (signal_state.shutdown_pending && !shutdown_handled) {
			shutdown_handled = 1;
			handle_sig_fatal((int)signal_state.shutdown_signal);
		}
		if (pid1_signal_shutdown_quiesce_required(
			    signal_state.shutdown_pending, shutdown_handled)) {
			/*
			 * SIGQUIT's halt path returns after service teardown. Keep PID 1
			 * alive, but do not spin or restart router work after shutdown.
			 */
			for (;;)
				sleep(1);
		}

		/* Handle SIGUSR1 signal */
		if (signal_state.usr1_pending) {
			signal_state.usr1_pending = 0;
			if (router_ready)
				handle_notifications();
		}

		/* Handle SIGALRM signal */
		if (signal_state.alarm_pending) {
			signal_state.alarm_pending = 0;
			/* Any delivered alarm services the shared deferred-work queue. */
			pid1_signal_alarm_fallback_clear(&alarm_fallback_state);
			if (init_mdev_retry_state_is_pending(&mdev_retry_state)) {
				/*
				 * dev_init.sh already completed mdev -s. Retry only
				 * policy/handler publication; do not replay coldplug adds.
				 */
				mdev_status = init_mdev();
				if (init_mdev_retry_state_record_result(&mdev_retry_state,
								mdev_status)) {
					logmessage(LOGNAME,
						   "deferred mdev initialization failed (status=%d); retrying",
						   mdev_status);
					init_schedule_alarm_earliest(INIT_MDEV_RETRY_DELAY_SECONDS);
				} else {
					logmessage(LOGNAME,
						   "mdev kernel hotplug handler restored by deferred retry");
				}
			}
#if defined (USE_NAND_FLASH)
			if (router_ready && retry_rwfs_optware() != 0)
				init_schedule_alarm_earliest(5U);
#endif
#if defined (USE_USB_SUPPORT) || defined (USE_STORAGE)
			if (router_ready)
				rc_notify_retry_deferred_hotplug_events();
			if (router_ready)
				on_deferred_hotplug_dev();
#endif
			if (router_ready)
				rc_notify_retry_deferred_read_error();
		}
	}
}

int
sys_exit(void)
{
	return kill(1, SIGTERM);
}

int
sys_stop(void)
{
	return kill(1, SIGQUIT);
}
