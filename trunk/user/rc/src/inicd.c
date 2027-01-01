#include <stdio.h>
#include <signal.h>
#include <time.h>
#include <errno.h>
#include <sys/time.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <stdarg.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <string.h>

#include "rc.h"
#include <process_pidfile.h>
#include "inicd_signal_policy.h"
#include "inicd_start_policy.h"
#include "inicd_lifecycle_lock.h"
#include "service_start_status.h"
#include "service_wait_policy.h"

#define INICD_POLL_INTERVAL 15
#define INICD_PID_FILE "/var/run/inicd.pid"

static volatile sig_atomic_t pending_events;

static int
inicd_alarmtimer(unsigned long sec)
{
	struct itimerval itv;

	itv.it_value.tv_sec = sec;
	itv.it_value.tv_usec = 0;
	itv.it_interval = itv.it_value;
	if (setitimer(ITIMER_REAL, &itv, NULL) < 0)
		return -errno;
	return 0;
}

static void
catch_sig_inicd(int sig)
{
	/*
	 * Defer all work: this handler can interrupt libc, NVRAM or driver
	 * operations, so it only records a sig_atomic_t event.
	 */
	inicd_record_signal(&pending_events, sig);
}

static void
inicd_cleanup(void)
{
	if (inicd_alarmtimer(0) < 0)
		logmessage("inicd", "Failed to disable health-check timer: %s", strerror(errno));
	/*
	 * Keep the last identity record instead of unlinking by pathname: a
	 * replacement daemon may already have atomically published a newer one.
	 * A stale PID/start-time pair is rejected by the stop preflight and is
	 * replaced atomically by process_pidfile_write() on the next start.
	 */
}

static int
stop_inicd_unlocked(void)
{
	char *services[] = { "inicd", NULL };
	const char *pidfiles[] = { INICD_PID_FILE, NULL };

	return kill_services_with_pidfiles(services, pidfiles, "inicd", 0, 3, 1);
}

int
start_inicd(void)
{
	int lock_fd, status, saved_errno, release_errno;

	lock_fd = inicd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		status = errno > 0 ? errno : EIO;
		errno = status;
		logmessage("inicd",
			   "Startup refused: cannot acquire lifecycle lock (status=%d)",
			   status);
		return status;
	}

	status = start_inicd_unlocked();
	saved_errno = status > 0 ? status : errno;
	if (inicd_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			errno = release_errno;
			logmessage("inicd",
				   "Startup failed: cannot release lifecycle lock (status=%d)",
				   release_errno);
			return release_errno;
		}
	}
	errno = saved_errno;
	return status;
}

int
stop_inicd(void)
{
	int lock_fd, status, saved_errno, release_errno;

	lock_fd = inicd_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		int lock_status = errno > 0 ? errno : EIO;

		logmessage("inicd",
			   "Stop refused: cannot acquire lifecycle lock (status=%d)",
			   lock_status);
		rc_service_lifecycle_restore_errno(lock_status);
		return -1;
	}

	status = stop_inicd_unlocked();
	saved_errno = errno;
	if (inicd_lifecycle_lock_release(lock_fd) != 0) {
		release_errno = errno > 0 ? errno : EIO;
		if (status == 0) {
			logmessage("inicd",
				   "Stop failed: cannot release lifecycle lock (status=%d)",
				   release_errno);
			rc_service_lifecycle_restore_errno(release_errno);
			return -1;
		}
	}
	errno = saved_errno;
	return status;
}

static int
start_inicd_unlocked(void)
{
	struct process_snapshot snapshot;
	struct process_identity identity;
	enum process_presence presence;
	size_t process_count;
	int scan_error, status, launch_status, launch_errno;
	unsigned int inventory_attempt, attempt;

	/*
	 * Never start a second monitor when inventory is unknown or an older
	 * instance is running without a matching identity PID file.
	 */
	for (inventory_attempt = 0; ; ++inventory_attempt) {
		presence = process_inventory_scan("inicd", &snapshot);
		scan_error = snapshot.error;
		process_count = snapshot.count;
		process_snapshot_release(&snapshot);
		if (presence != PROCESS_PRESENCE_UNKNOWN ||
		    !inicd_start_should_retry(
			    presence, scan_error, inventory_attempt))
			break;
		if (service_wait_seconds(INICD_START_RETRY_WAIT_SECONDS) != 0) {
			status = errno > 0 ? errno : EIO;
			errno = status;
			logmessage("inicd",
				   "Startup inventory retry wait failed (status=%d)",
				   status);
			return status;
		}
	}
	if (presence == PROCESS_PRESENCE_UNKNOWN) {
		status = inicd_start_presence_status(presence, scan_error);
		errno = status;
		logmessage("inicd",
			   "Startup refused: process inventory is unknown (status=%d)",
			   status);
		return status;
	}
	if (presence == PROCESS_PRESENCE_RUNNING) {
		if (process_count != 1) {
			errno = EBUSY;
			logmessage("inicd",
				   "Startup refused: %lu existing monitor processes are present",
				   (unsigned long)process_count);
			return EBUSY;
		}
		presence = process_pidfile_read_identity(
			INICD_PID_FILE, "inicd", &identity);
		if (presence == PROCESS_PRESENCE_RUNNING)
			return 0;
		status = presence == PROCESS_PRESENCE_UNKNOWN ?
			inicd_start_presence_status(presence, errno) : EBUSY;
		errno = status;
		logmessage("inicd",
			   "Startup refused: existing process has no verified PID identity (status=%d)",
			   status);
		return status;
	}

	if (!inicd_start_presence_allows_launch(presence)) {
		status = inicd_start_presence_status(presence, scan_error);
		errno = status;
		logmessage("inicd",
			   "Startup refused: process inventory is not confirmed absent (status=%d)",
			   status);
		return status;
	}

	errno = 0;
	launch_status = eval("/sbin/inicd");
	launch_errno = errno;
	if (launch_status != 0) {
		status = rc_service_eval_failure_errno(launch_status, launch_errno);
		errno = status;
		logmessage("inicd",
			   "Startup launcher failed (status=%d, errno=%d)",
			   launch_status, status);
		return status;
	}

	for (attempt = 0; attempt < INICD_START_PROBE_ATTEMPTS; ++attempt) {
		int saved_errno;

		errno = 0;
		presence = process_pidfile_read_identity(
			INICD_PID_FILE, "inicd", &identity);
		saved_errno = errno;
		status = inicd_start_presence_status(presence, saved_errno);
		if (status == 0)
			return 0;
		if (!inicd_start_should_retry(presence, saved_errno, attempt)) {
			if (presence != PROCESS_PRESENCE_ABSENT) {
				errno = status;
				logmessage("inicd",
					   "Startup readiness is unknown or invalid (status=%d)",
					   status);
				return status;
			}
			break;
		}
		if (service_wait_seconds(INICD_START_RETRY_WAIT_SECONDS) != 0) {
			status = errno > 0 ? errno : EIO;
			errno = status;
			logmessage("inicd",
				   "Startup readiness wait failed (status=%d)",
				   status);
			return status;
		}
	}

	errno = ETIMEDOUT;
	logmessage("inicd",
		   "Startup failed: detached health monitor did not publish a verified PID identity");
	return ETIMEDOUT;
}

int
inicd_main(int argc, char *argv[])
{
	struct sigaction sa;
	sigset_t managed_signals, previous_mask, wait_mask, pending_signals;
	sig_atomic_t events;
	int timer_status;
	int poll_status;
	int saved_errno;
	int exit_status = EXIT_SUCCESS;

	(void)argc;
	(void)argv;

	/*
	 * Block managed signals before installing handlers. The main loop
	 * snapshots flags while blocked; sigsuspend() atomically unmasks while
	 * waiting, preventing a check-then-sleep lost wakeup.
	 */
	sigemptyset(&managed_signals);
	sigaddset(&managed_signals, SIGALRM);
	sigaddset(&managed_signals, SIGTERM);
	if (sigprocmask(SIG_BLOCK, &managed_signals, &previous_mask) < 0) {
		int saved_errno = errno;
		logmessage("inicd", "Failed to block managed signals: %s", strerror(saved_errno));
		return saved_errno;
	}

	wait_mask = previous_mask;
	sigdelset(&wait_mask, SIGALRM);
	sigdelset(&wait_mask, SIGTERM);
	pending_events = 0;

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = catch_sig_inicd;
	sa.sa_mask = managed_signals;
	if (sigaction(SIGALRM, &sa, NULL) < 0) {
		int saved_errno = errno;
		(void)sigprocmask(SIG_SETMASK, &previous_mask, NULL);
		logmessage("inicd", "Failed to install SIGALRM handler: %s", strerror(saved_errno));
		return saved_errno;
	}
	if (sigaction(SIGTERM, &sa, NULL) < 0) {
		int saved_errno = errno;
		(void)sigprocmask(SIG_SETMASK, &previous_mask, NULL);
		logmessage("inicd", "Failed to install SIGTERM handler: %s", strerror(saved_errno));
		return saved_errno;
	}

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = SIG_IGN;
	sigemptyset(&sa.sa_mask);
	if (sigaction(SIGPIPE, &sa, NULL) < 0 ||
	    sigaction(SIGHUP, &sa, NULL) < 0 ||
	    sigaction(SIGUSR1, &sa, NULL) < 0 ||
	    sigaction(SIGUSR2, &sa, NULL) < 0) {
		saved_errno = inicd_signal_action_error(-1, errno);
		(void)sigprocmask(SIG_SETMASK, &previous_mask, NULL);
		logmessage("inicd", "Failed to install auxiliary signal dispositions: %s",
			   strerror(saved_errno));
		return saved_errno;
	}

	if (daemon(0, 0) < 0) {
		int saved_errno = errno;
		(void)sigprocmask(SIG_SETMASK, &previous_mask, NULL);
		errno = saved_errno;
		perror("daemon");
		return saved_errno;
	}

	/* Enable the monitor before publishing readiness to its parent. */
	timer_status = inicd_alarmtimer(INICD_POLL_INTERVAL);
	if (timer_status < 0) {
		logmessage("inicd", "Failed to start health-check timer: %s", strerror(-timer_status));
		inicd_cleanup();
		(void)sigprocmask(SIG_SETMASK, &previous_mask, NULL);
		return -timer_status;
	}

	if (process_pidfile_write(INICD_PID_FILE, "inicd") != 0) {
		int saved_errno = errno ? errno : EIO;
		logmessage("inicd", "Failed to publish identity PID file: %s", strerror(saved_errno));
		inicd_cleanup();
		(void)sigprocmask(SIG_SETMASK, &previous_mask, NULL);
		return saved_errno;
	}

	/*
	 * Execute wireless/NVRAM/ioctl work in normal process context. SIGTERM
	 * takes precedence over a coincident poll.
	 */
	for (;;) {
		events = inicd_take_pending_events(&pending_events);
		if (sigpending(&pending_signals) < 0) {
			logmessage("inicd", "Failed to inspect pending signals: %s", strerror(errno));
			exit_status = EXIT_FAILURE;
			break;
		}
		/*
		 * The two standard signals are delivered one at a time. If SIGALRM
		 * woke sigsuspend() while SIGTERM remained kernel-pending, observe
		 * that stop request before dispatching the poll callback.
		 */
		if (sigismember(&pending_signals, SIGTERM) == 1)
			events |= INICD_EVENT_STOP;
		if (inicd_event_should_stop(events))
			break;

		if (events & INICD_EVENT_POLL) {
			poll_status = check_inic_mii_rebooted();
			if (poll_status != 0)
				logmessage("inicd",
					   "iNIC health check incomplete (status=%d); retrying at next poll",
					   poll_status);
		}

		if (events == 0 &&
		    sigsuspend(&wait_mask) < 0 && errno != EINTR) {
			logmessage("inicd", "Signal wait failed: %s", strerror(errno));
			exit_status = EXIT_FAILURE;
			break;
		}
	}

	inicd_cleanup();
	(void)sigprocmask(SIG_SETMASK, &previous_mask, NULL);
	return exit_status;
}
