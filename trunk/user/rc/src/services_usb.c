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
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>
#include <time.h>
#include <dirent.h>
#include <syslog.h>
#include <sys/fcntl.h>
#include <sys/vfs.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/stat.h>
#include <sys/mount.h>
#include <sys/ioctl.h>
#include <net/ethernet.h>
#include <linux/cdrom.h>
#include <scsi/scsi.h>
#include <scsi/scsi_ioctl.h>

#include <dev_info.h>
#include <usb_info.h>
#include <process_inventory.h>
#include <disk_initial.h>
#include <disk_share.h>

#include "rc.h"
#include "rc_child_signal_reset_policy.h"
#include "config_file_sync.h"
#include "service_start_status.h"
#include "detached_daemon_start_policy.h"
#include "service_wait_policy.h"
#include "switch.h"
#include "gpio_pins.h"
#include "storage_hotplug_name_policy.h"
#include "modem_wan_start_policy.h"
#include "usb_printer_nvram_policy.h"
#include "usb_printer_p910nd_policy.h"
#include "usb_printer_child_reap_policy.h"
#include "usb_printer_exec_pipe_policy.h"
#include "usb_printer_executable_policy.h"
#include "usb_printer_start_policy.h"
#include "usb_printer_lifecycle_lock.h"
#include "usb_printer_stop_rollback_policy.h"
#include "service_lifecycle_policy.h"

static ssize_t
usb_printer_exec_pipe_read_syscall(void *context, int fd, void *buffer,
                                   size_t count)
{
	(void)context;
	return read(fd, buffer, count);
}

static ssize_t
usb_printer_exec_pipe_write_syscall(void *context, int fd, const void *buffer,
                                    size_t count)
{
	(void)context;
	return write(fd, buffer, count);
}

static int
usb_printer_nvram_get_checked(void *context, const char *name, char **value)
{
    (void)context;
    return nvram_get_checked(name, value);
}

static int
read_usb_printer_setting_status(const char *name, char *value, size_t size)
{
    return usb_printer_nvram_copy_setting_status(
        usb_printer_nvram_get_checked, NULL, name, value, size);
}

int
safe_remove_usb_device(int port, const char *dev_name)
{
	unsigned int parsed_devnum;
	int modem_devnum = 0;

	if (port < 0 || port > BOARD_NUM_USB_PORTS) {
		errno = EINVAL;
		return -1;
	}
	if (port == 0) {
		if (dev_name && strncmp(dev_name, "sd", 2) != 0) {
			errno = EINVAL;
			return -1;
		}
		return safe_remove_stor_device(1, BOARD_NUM_USB_PORTS, dev_name, 1);
	}

	if (dev_name && strncmp(dev_name, "sd", 2) != 0) {
		if (storage_hotplug_parse_decimal_token(dev_name, 1, INT_MAX,
							&parsed_devnum) != 0) {
			errno = EINVAL;
			return -1;
		}
		modem_devnum = (int)parsed_devnum;
	}

	if (modem_devnum) {
		usb_info_t *usb_info, *follow_usb;
		int has_modem_port = 0, modem_remove_status, wan_reconnect_status;
		int modem_identity_status, is_selected_modem = 0;
		int modem_remove_errno, wan_reconnect_errno;

		usb_info = get_usb_info();
		for (follow_usb = usb_info; follow_usb != NULL; follow_usb = follow_usb->next) {
			if ((follow_usb->port_root == port) &&
			    (follow_usb->id_devnum == modem_devnum) &&
			    (follow_usb->dev_type == DEVICE_TYPE_MODEM_TTY ||
			     follow_usb->dev_type == DEVICE_TYPE_MODEM_ETH))
				has_modem_port = 1;
		}
		free_usb_info(usb_info);

		if (!has_modem_port) {
			errno = ENODEV;
			return -1;
		}

		modem_identity_status = get_usb_modem_dev_wan_status(
			0, modem_devnum, &is_selected_modem);
		if (modem_identity_status != 0) {
			errno = modem_identity_status;
			logmessage(LOGNAME,
				   "cannot verify selected USB modem identity before eject (status=%d)",
				   modem_identity_status);
			rc_service_lifecycle_restore_errno(modem_identity_status);
			return -1;
		}
		if (!is_selected_modem) {
			errno = ENODEV;
			return -1;
		}

		modem_remove_status = safe_remove_usb_modem();
		if (modem_remove_status != 0) {
			modem_remove_errno = modem_remove_status > 0 ?
				modem_remove_status : (errno > 0 ? errno : EIO);
			errno = modem_remove_errno;
			logmessage(LOGNAME,
				   "skipping WAN reconnect after incomplete USB modem removal (status=%d, errno=%d)",
				   modem_remove_status, modem_remove_errno);
			rc_service_lifecycle_restore_errno(modem_remove_errno);
			return -1;
		}
		errno = 0;
		wan_reconnect_status = try_wan_reconnect(0, 0);
		if (wan_reconnect_status != 0) {
			wan_reconnect_errno = wan_reconnect_status > 0 ?
				wan_reconnect_status : (errno > 0 ? errno : EIO);
			errno = wan_reconnect_errno;
			logmessage(LOGNAME,
				   "USB modem was removed but WAN reconnect failed (status=%d, errno=%d)",
				   wan_reconnect_status, wan_reconnect_errno);
			rc_service_lifecycle_restore_errno(wan_reconnect_errno);
			return -1;
		}
		errno = 0;
		return 0;
	}

	return safe_remove_stor_device(port, port, dev_name, 1);
}

/* A successful exec is only a launch acknowledgement; the daemon may exit
 * immediately after parsing its configuration or binding its socket. */
static int
usb_printer_daemon_identity_executable_matches(
	const char *process_name, const struct process_identity *identity,
	const char *expected_executable, int *check_error)
{
	char proc_path[64], executable_path[512];
	int path_length, saved_error, status;
	ssize_t length;
	enum process_presence identity_state;

	if (!process_name || !process_name[0] || !identity ||
	    !expected_executable || !expected_executable[0] || !check_error) {
		errno = EINVAL;
		return -1;
	}
	*check_error = 0;
	path_length = snprintf(proc_path, sizeof(proc_path), "/proc/%ld/exe",
			       (long)identity->pid);
	if (path_length < 0 || path_length >= (int)sizeof(proc_path)) {
		*check_error = ENAMETOOLONG;
		errno = *check_error;
		return -1;
	}

	errno = 0;
	length = readlink(proc_path, executable_path, sizeof(executable_path) - 1);
	if (length < 0) {
		saved_error = errno > 0 ? errno : EIO;
		identity_state = process_identity_validate(process_name, identity);
		if (identity_state == PROCESS_PRESENCE_ABSENT)
			return 0;
		*check_error = identity_state == PROCESS_PRESENCE_UNKNOWN ?
			(errno > 0 ? errno : saved_error) : saved_error;
		errno = *check_error;
		return -1;
	}
	if ((size_t)length >= sizeof(executable_path) - 1) {
		*check_error = ENAMETOOLONG;
		errno = *check_error;
		return -1;
	}
	executable_path[length] = '\0';

	/* Revalidate PID/start-time and argv identity after following /proc/PID/exe. */
	identity_state = process_identity_validate(process_name, identity);
	if (identity_state == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (identity_state != PROCESS_PRESENCE_RUNNING) {
		*check_error = errno > 0 ? errno : EIO;
		errno = *check_error;
		return -1;
	}

	status = usb_printer_executable_path_matches(expected_executable,
						      executable_path);
	if (status < 0) {
		*check_error = errno > 0 ? errno : EINVAL;
		errno = *check_error;
		return -1;
	}
	return status;
}

/* argv[0] is user-selectable at execve(); bind these dedicated printer daemons
 * to their ROMFS executable so an unrelated process cannot suppress startup. */
static enum process_presence
usb_printer_daemon_scan(void *context, int *scan_error)
{
	const char *process_name = (const char *)context;
	const char *expected_executable;
	struct process_snapshot snapshot;
	enum process_presence presence;
	int saved_error, check_error, unknown_error = 0, match, found = 0;

	if (!process_name || !process_name[0]) {
		if (scan_error)
			*scan_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	expected_executable = usb_printer_executable_path(process_name);
	if (!expected_executable) {
		saved_error = errno > 0 ? errno : EINVAL;
		if (scan_error)
			*scan_error = saved_error;
		errno = saved_error;
		return PROCESS_PRESENCE_UNKNOWN;
	}

	presence = process_inventory_scan(process_name, &snapshot);
	saved_error = snapshot.error > 0 ? snapshot.error : EIO;
	if (presence == PROCESS_PRESENCE_RUNNING) {
		size_t i;

		if (snapshot.count == 0) {
			presence = PROCESS_PRESENCE_UNKNOWN;
			saved_error = EIO;
		} else {
			for (i = 0; i < snapshot.count; i++) {
				check_error = 0;
				match = usb_printer_daemon_identity_executable_matches(
					process_name, &snapshot.items[i],
					expected_executable, &check_error);
				if (match > 0) {
					found = 1;
					break;
				}
				if (match < 0 && unknown_error == 0)
					unknown_error = check_error > 0 ?
						check_error : EIO;
			}
			if (found)
				presence = PROCESS_PRESENCE_RUNNING;
			else if (unknown_error != 0) {
				presence = PROCESS_PRESENCE_UNKNOWN;
				saved_error = unknown_error;
			} else
				presence = PROCESS_PRESENCE_ABSENT;
		}
	} else if (presence != PROCESS_PRESENCE_ABSENT &&
		   presence != PROCESS_PRESENCE_UNKNOWN) {
		presence = PROCESS_PRESENCE_UNKNOWN;
		saved_error = EIO;
	}
	process_snapshot_release(&snapshot);
	if (scan_error)
		*scan_error = presence == PROCESS_PRESENCE_UNKNOWN ?
			saved_error : 0;
	if (presence == PROCESS_PRESENCE_UNKNOWN)
		errno = saved_error;

	return presence;
}

/*
 * A legacy p910nd process is the same default TCP/9100 service as p9100d.
 * A port-zero launch must account for both executable-bound process names;
 * an unknown alias scan must never be collapsed into confirmed absence.
 */
static enum process_presence
usb_printer_p910nd_start_presence(void *context, int *scan_error)
{
	const char *process_name = (const char *)context;
	enum process_presence current_presence, legacy_presence =
		PROCESS_PRESENCE_ABSENT;
	int current_error = 0, legacy_error = 0;

	current_presence = usb_printer_daemon_scan(context, &current_error);
	if (current_presence == PROCESS_PRESENCE_ABSENT &&
	    process_name && strcmp(process_name, "p9100d") == 0)
		legacy_presence = usb_printer_daemon_scan(
			(void *)"p910nd", &legacy_error);

	return usb_printer_p910nd_presence_merge(
		current_presence, current_error, legacy_presence, legacy_error,
		scan_error);
}

/*
 * Firmware-update snapshots are part of the same process-identity boundary as
 * normal printer startup. Expose an errno-coded tri-state check so callers do
 * not mistake a same-argv0 impostor for the ROMFS printer executable.
 */
int
usb_printer_daemon_presence_status(const char *process_name, int *is_running)
{
	enum process_presence presence;
	int scan_error = 0, status;

	if (!is_running) {
		errno = EINVAL;
		return EINVAL;
	}
	*is_running = 0;
	presence = usb_printer_daemon_scan((void *)process_name, &scan_error);
	if (presence == PROCESS_PRESENCE_UNKNOWN) {
		status = scan_error > 0 ? scan_error :
			(errno > 0 ? errno : EIO);
		errno = status;
		return status;
	}
	if (presence != PROCESS_PRESENCE_RUNNING &&
	    presence != PROCESS_PRESENCE_ABSENT) {
		errno = EIO;
		return EIO;
	}
	*is_running = (presence == PROCESS_PRESENCE_RUNNING);
	errno = 0;
	return 0;
}


static int
usb_printer_service_identity_matches(void *context,
				     const struct process_identity *identity,
				     int *check_error)
{
	const char *process_name = (const char *)context;
	const char *expected_executable;

	expected_executable = usb_printer_executable_path(process_name);
	if (!expected_executable) {
		*check_error = errno > 0 ? errno : EINVAL;
		return -1;
	}
	return usb_printer_daemon_identity_executable_matches(
		process_name, identity, expected_executable, check_error);
}

static enum process_presence
usb_printer_service_scan(void *context, const char *process_name,
			 struct process_snapshot *snapshot)
{
	struct process_snapshot candidates;
	enum process_presence presence;

	(void)context;
	if (!snapshot || !process_name || !process_name[0]) {
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	presence = process_inventory_scan(process_name, &candidates);
	presence = usb_printer_filter_process_snapshot(
		&candidates, snapshot, usb_printer_service_identity_matches,
		(void *)process_name);
	process_snapshot_release(&candidates);
	if (presence == PROCESS_PRESENCE_UNKNOWN)
		errno = snapshot->error > 0 ? snapshot->error : EIO;
	return presence;
}

static enum process_presence
usb_printer_service_validate(void *context, const char *process_name,
			     const struct process_identity *identity)
{
	int check_error = 0;
	int matched;

	(void)context;
	matched = usb_printer_service_identity_matches((void *)process_name,
						       identity, &check_error);
	if (matched > 0)
		return PROCESS_PRESENCE_RUNNING;
	if (matched == 0)
		return PROCESS_PRESENCE_ABSENT;
	errno = check_error > 0 ? check_error : EIO;
	return PROCESS_PRESENCE_UNKNOWN;
}

static int
usb_printer_service_send_signal(void *context,
				const struct process_identity *identity,
				int signal_number)
{
	(void)context;
	if (!identity || identity->pid <= 0 ||
	    (signal_number != SIGTERM && signal_number != SIGKILL)) {
		errno = EINVAL;
		return -1;
	}
	/* ESRCH is revalidated by service_lifecycle_signal_targets(). */
	return kill(identity->pid, signal_number);
}

static int
usb_printer_service_sleep(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
usb_printer_kill_services(char *service_names[], int wait_timeout,
			  int forcekill)
{
	static const struct service_lifecycle_ops ops = {
		usb_printer_service_scan,
		usb_printer_service_validate,
		usb_printer_service_send_signal,
		usb_printer_service_sleep,
		NULL
	};
	int result, saved_errno;

	errno = 0;
	result = service_lifecycle_stop(service_names, wait_timeout, forcekill,
					&ops, NULL);
	saved_errno = service_lifecycle_result_errno(result, errno);
	if (result != SERVICE_LIFECYCLE_STOPPED)
		logmessage(LOGNAME,
			   "executable-bound USB printer stop incomplete (status=%d, errno=%d)",
			   result, saved_errno);
	errno = saved_errno;
	return result;
}

static int
usb_printer_daemon_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

/* Normalize the legacy -1/errno wait result to the policy's errno contract. */
static int
usb_printer_start_retry_wait(unsigned int seconds, void *context)
{
	int status = usb_printer_daemon_wait(context, seconds);

	if (status == 0)
		return 0;
	return errno > 0 ? errno : EIO;
}

static int
usb_printer_daemon_postcondition(const char *process_name)
{
	int status;

	status = detached_daemon_start_postcondition_with_ops(
		0, usb_printer_daemon_scan, usb_printer_daemon_wait,
		(void *)process_name,
		PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS,
		PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS,
		PROCESS_PRESENCE_START_PROBE_ATTEMPTS);
	if (status != 0) {
		if (status < 0)
			status = errno > 0 ? errno : EIO;
		errno = status;
		logmessage(LOGNAME,
			   "%s exec succeeded but daemon readiness was not confirmed (status=%d)",
			   process_name, status);
		errno = status;
	}
	return status;
}

static int
usb_printer_daemon_rollback_stop(void *context)
{
	char *service_names[2];

	if (!context) {
		errno = EINVAL;
		return EINVAL;
	}
	service_names[0] = (char *)context;
	service_names[1] = NULL;
	return usb_printer_kill_services(service_names, 3, 1);
}

static int
usb_printer_daemon_start_failure_recover(const char *process_name,
					 int start_status)
{
	int start_errno = errno > 0 ? errno :
		(start_status > 0 ? start_status : EIO);
	int stop_status = 0, scan_error = 0, saved_errno, result;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	result = detached_daemon_start_rollback_with_grace_ops(
		start_status, start_errno, usb_printer_daemon_rollback_stop,
		usb_printer_daemon_scan, usb_printer_daemon_wait,
		(void *)process_name, PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS,
		3U, &stop_status, &final_state, &scan_error);
	saved_errno = errno;
	if (final_state == PROCESS_PRESENCE_ABSENT) {
		logmessage(LOGNAME,
			   "%s startup rollback confirmed process absent (stop_status=%d)",
			   process_name, stop_status);
	} else {
		logmessage(LOGNAME,
			   "%s startup rollback incomplete (primary_status=%d, stop_status=%d, process_state=%d, scan_error=%d)",
			   process_name, start_status, stop_status, final_state, scan_error);
	}
	errno = saved_errno;
	return result;
}

/* Launch a detached daemon and report both execve and post-exec readiness
 * errors. The close-on-exec pipe distinguishes exec success from failure. */
static int
start_usb_printer_daemon(char *const argv[], const char *process_name,
                         const char *pid_file)
{
	int exec_pipe[2];
	int pipe_flags, exec_error = 0, read_error = 0, saved_error;
	int scan_error = 0, start_status, signal_reset_status;
	int sigchld_mask_status, mask_restore_status;
	int cleanup_status;
	sigset_t saved_sigmask;
	pid_t child;
	size_t received = 0, written = 0;
	enum process_presence presence;
	enum process_presence_start_action start_action;

	if (!argv || !argv[0] || !process_name || !process_name[0] ||
	    !pid_file || !pid_file[0]) {
		errno = EINVAL;
		return EINVAL;
	}

	/*
	 * A hotplug completion retry can arrive after a previous start succeeded
	 * but its NVRAM acknowledgement failed. Never unlink the live daemon's
	 * PID file or fork a duplicate; only a complete ABSENT scan authorizes
	 * stale PID-file cleanup and a new launch.
	 */
	if (usb_printer_start_policy_preflight(
		    usb_printer_daemon_scan, usb_printer_start_retry_wait,
		    (void *)process_name, &presence, &scan_error,
		    &start_status) != 0) {
		errno = start_status;
		logmessage(LOGNAME,
			   "%s process inventory did not stabilize; refusing duplicate-safe startup (status=%d, scan_error=%d)",
			   process_name, start_status, scan_error);
		errno = start_status;
		return start_status;
	}
	start_action = process_presence_start_action_for_state(presence);
	start_status = process_presence_start_status_for_action(
		start_action, scan_error, 0);
	if (start_status != 0) {
		errno = start_status;
		logmessage(LOGNAME,
			   "%s process inventory returned an invalid startup state (status=%d, scan_error=%d)",
			   process_name, start_status, scan_error);
		errno = start_status;
		return start_status;
	}
	if (start_action == PROCESS_PRESENCE_START_NOTIFY) {
		logmessage(LOGNAME, "%s is already running; skipping duplicate launch",
			   process_name);
		return start_status;
	}

	if (config_file_unlink_staged(pid_file) != 0) {
		saved_error = errno > 0 ? errno : EIO;
		errno = saved_error;
		logmessage(LOGNAME,
			   "cannot remove stale %s PID file %s (status=%d)",
			   process_name, pid_file, saved_error);
		errno = saved_error;
		return saved_error;
	}
	if (pipe(exec_pipe) < 0)
		return errno;

	pipe_flags = fcntl(exec_pipe[1], F_GETFD);
	if (pipe_flags < 0) {
		saved_error = errno;
		close(exec_pipe[0]);
		close(exec_pipe[1]);
		errno = saved_error;
		return saved_error;
	}
	if (fcntl(exec_pipe[1], F_SETFD, pipe_flags | FD_CLOEXEC) < 0) {
		saved_error = errno;
		close(exec_pipe[0]);
		close(exec_pipe[1]);
		errno = saved_error;
		return saved_error;
	}

	/*
	 * PID 1's SIGCHLD handler drains waitpid(-1). Keep it from reaping this
	 * direct child until the exec handshake either succeeds or its exact PID
	 * has been terminated/reaped; otherwise kill(child, SIGKILL) could race
	 * a handler reap and signal a reused, unrelated PID.
	 */
	sigchld_mask_status = usb_printer_sigchld_block_with_ops(
		&saved_sigmask, sigemptyset, sigaddset, sigprocmask);
	if (sigchld_mask_status != 0) {
		close(exec_pipe[0]);
		close(exec_pipe[1]);
		errno = sigchld_mask_status;
		return sigchld_mask_status;
	}

	child = fork();
	if (child < 0) {
		saved_error = errno > 0 ? errno : EIO;
		mask_restore_status = usb_printer_sigchld_restore_mask_with_ops(
			&saved_sigmask, sigprocmask);
		if (mask_restore_status != 0)
			logmessage(LOGNAME,
				   "cannot restore SIGCHLD mask after USB printer fork failure (fork_status=%d, mask_status=%d)",
				   saved_error, mask_restore_status);
		cleanup_status = usb_printer_exec_cleanup_status(0, mask_restore_status);
		if (cleanup_status != 0) {
			close(exec_pipe[0]);
			close(exec_pipe[1]);
			errno = cleanup_status;
			return saved_error;
		}
		close(exec_pipe[0]);
		close(exec_pipe[1]);
		errno = saved_error;
		return saved_error;
	}
	if (child == 0) {
		close(exec_pipe[0]);
		signal_reset_status = rc_child_signal_reset_status();
		if (signal_reset_status != 0) {
			exec_error = signal_reset_status;
			(void)usb_printer_exec_pipe_write_status(
				exec_pipe[1], &exec_error, sizeof(exec_error), &written,
				usb_printer_exec_pipe_write_syscall, NULL);
			_exit(127);
		}
		execv(argv[0], argv);
		exec_error = errno;
		(void)usb_printer_exec_pipe_write_status(
			exec_pipe[1], &exec_error, sizeof(exec_error), &written,
			usb_printer_exec_pipe_write_syscall, NULL);
		_exit(127);
	}

	close(exec_pipe[1]);
	read_error = usb_printer_exec_pipe_read_status(
		exec_pipe[0], &exec_error, sizeof(exec_error), &received,
		usb_printer_exec_pipe_read_syscall, NULL);
	close(exec_pipe[0]);

	if (read_error != 0) {
		int child_status, reap_status;

		/*
		 * A hard read failure does not imply that the forked child has
		 * exited: it may still be between fork() and execv(), or already
		 * running the daemon. Terminate our exact child and reap it before
		 * process-name rollback handles any daemonized descendant.
		 */
		reap_status = usb_printer_terminate_and_reap_child(
			child, &child_status, kill, waitpid);
		if (reap_status != 0)
			logmessage(LOGNAME,
				   "cannot terminate/reap USB printer exec child %ld after exec-pipe read failure (read_status=%d, cleanup_status=%d)",
				   (long)child, read_error, reap_status);
		mask_restore_status = usb_printer_sigchld_restore_mask_with_ops(
			&saved_sigmask, sigprocmask);
		if (mask_restore_status != 0)
			logmessage(LOGNAME,
				   "cannot restore SIGCHLD mask after USB printer exec-pipe read failure (read_status=%d, mask_status=%d)",
				   read_error, mask_restore_status);
		cleanup_status = usb_printer_exec_cleanup_status(
			reap_status, mask_restore_status);
		if (cleanup_status != 0) {
			/*
			 * The child may still be between fork() and execv(). A process
			 * name scan can report ABSENT before that child becomes visible,
			 * so never claim rollback until exact-child cleanup and mask
			 * restoration have both completed.
			 */
			logmessage(LOGNAME,
				   "deferring USB printer name-based rollback because exact-child cleanup is incomplete (read_status=%d, cleanup_status=%d)",
				   read_error, cleanup_status);
			errno = cleanup_status;
			return read_error;
		}
		errno = read_error;
		return usb_printer_daemon_start_failure_recover(
			process_name, read_error);
	}
	if (received == 0) {
		mask_restore_status = usb_printer_sigchld_restore_mask_with_ops(
			&saved_sigmask, sigprocmask);
		if (mask_restore_status != 0) {
			errno = mask_restore_status;
			return usb_printer_daemon_start_failure_recover(
				process_name, mask_restore_status);
		}
		start_status = usb_printer_daemon_postcondition(process_name);
		if (start_status != 0)
			return usb_printer_daemon_start_failure_recover(
				process_name, start_status);
		return 0;
	}
	if (received == sizeof(exec_error)) {
		int child_status, reap_status;
		int saved_exec_error = exec_error > 0 ? exec_error : EIO;

		/* execv() failed and the child has exited; reap it before returning. */
		reap_status = usb_printer_reap_failed_exec_child(child, &child_status, waitpid);
		if (reap_status != 0)
			logmessage(LOGNAME,
				   "cannot reap failed USB printer exec child (status=%d)",
				   reap_status);
		mask_restore_status = usb_printer_sigchld_restore_mask_with_ops(
			&saved_sigmask, sigprocmask);
		if (mask_restore_status != 0)
			logmessage(LOGNAME,
				   "cannot restore SIGCHLD mask after failed USB printer exec (exec_status=%d, mask_status=%d)",
				   saved_exec_error, mask_restore_status);
		cleanup_status = usb_printer_exec_cleanup_status(
			reap_status, mask_restore_status);
		if (cleanup_status != 0) {
			logmessage(LOGNAME,
				   "failed USB printer exec cleanup incomplete (exec_status=%d, cleanup_status=%d)",
				   saved_exec_error, cleanup_status);
			errno = cleanup_status;
			return saved_exec_error;
		}
		errno = saved_exec_error;
		return saved_exec_error;
	}

	/* A partial status write can only come from the failed-exec _exit path. */
	{
		int child_status, reap_status;
		int partial_cleanup_status;

		reap_status = usb_printer_reap_failed_exec_child(child, &child_status, waitpid);
		if (reap_status != 0)
			logmessage(LOGNAME,
				   "cannot reap partially reported USB printer exec child (status=%d)",
				   reap_status);
		mask_restore_status = usb_printer_sigchld_restore_mask_with_ops(
			&saved_sigmask, sigprocmask);
		if (mask_restore_status != 0)
			logmessage(LOGNAME,
				   "cannot restore SIGCHLD mask after partial USB printer exec error (mask_status=%d)",
				   mask_restore_status);
		partial_cleanup_status = usb_printer_exec_cleanup_status(
			reap_status, mask_restore_status);
		if (partial_cleanup_status != 0) {
			logmessage(LOGNAME,
				   "partial USB printer exec cleanup incomplete (cleanup_status=%d)",
				   partial_cleanup_status);
			errno = partial_cleanup_status;
			return EIO;
		}
	}
	errno = EIO;
	return usb_printer_daemon_start_failure_recover(process_name, EIO);
}

#if defined(SRV_U2EC)
int
start_u2ec(void)
{
	int start_status, setting_status, enable_mode;
	int marker_result, marker_errno, marker_status;
	char setting[16];
	char *argv[] = { "/usr/sbin/u2ec", NULL };

	setting_status = read_usb_printer_setting_status("u2ec_enable", setting, sizeof(setting));
	if (setting_status != 0) {
		logmessage("USB Printer", "cannot read u2ec_enable; refusing printer daemon start (status=%d)", setting_status);
		errno = setting_status;
		return setting_status;
	}
	setting_status = usb_printer_enable_mode_status(setting, 1, &enable_mode);
	if (setting_status != 0) {
		logmessage("USB Printer", "invalid u2ec_enable selector; refusing printer daemon start (status=%d)", setting_status);
		errno = setting_status;
		return setting_status;
	}
	if (enable_mode == 0)
		return 0;

	start_status = start_usb_printer_daemon(argv, "u2ec", "/var/run/u2ec.pid");
	if (start_status != 0) {
		logmessage("USB Printer", "u2ec exec failed (status=%d)", start_status);
		errno = start_status;
		return start_status;
	}

	errno = 0;
	marker_result = nvram_set("apps_u2ec_ex", "1");
	marker_errno = errno;
	marker_status = usb_printer_nvram_write_status(marker_result, marker_errno);
	if (marker_status != 0) {
		errno = marker_status;
		logmessage("USB Printer",
			   "u2ec started but runtime marker publication failed (status=%d); keeping hotplug action retryable",
			   marker_status);
		errno = marker_status;
		return marker_status;
	}
	return 0;
}

int
stop_u2ec(void)
{
	char* svcs[] = { "u2ec", NULL };
	return usb_printer_kill_services(svcs, 3, 1);
}
#endif

#if defined(SRV_LPRD)
int
start_lpd(void)
{
	int start_status, setting_status, enable_mode;
	char setting[16];
	char *argv[] = { "/usr/sbin/lpd", NULL };

	setting_status = read_usb_printer_setting_status("lprd_enable", setting, sizeof(setting));
	if (setting_status != 0) {
		logmessage("USB Printer", "cannot read lprd_enable; refusing printer daemon start (status=%d)", setting_status);
		errno = setting_status;
		return setting_status;
	}
	setting_status = usb_printer_enable_mode_status(setting, 1, &enable_mode);
	if (setting_status != 0) {
		logmessage("USB Printer", "invalid lprd_enable selector; refusing printer daemon start (status=%d)", setting_status);
		errno = setting_status;
		return setting_status;
	}
	if (enable_mode == 0)
		return 0;

	start_status = start_usb_printer_daemon(argv, "lpd", "/var/run/lpdparent.pid");
	if (start_status != 0) {
		logmessage("USB Printer", "lpd exec failed (status=%d)", start_status);
		errno = start_status;
	}

	return start_status;
}

int
stop_lpd(void)
{
	char* svcs[] = { "lpd", NULL };

	/*
	 * Keep the last PID record: LPRng validates PID/start_time/executable
	 * before treating it as a live duplicate. Unlinking here can race a
	 * freshly restarted daemon publishing its replacement record.
	 */
	return usb_printer_kill_services(svcs, 3, 1);
}
#endif

int
start_p910nd(char *devlp)
{
	int start_status, setting_status, enable_mode, scan_error = 0;
	int launch_errno;
	char setting[16], port[2], process_name[sizeof("p9100d")];
	enum process_presence presence;
	enum process_presence_start_action start_action;

	setting_status = read_usb_printer_setting_status("rawd_enable", setting, sizeof(setting));
	if (setting_status != 0) {
		logmessage("USB Printer", "cannot read rawd_enable; refusing printer daemon start for %s (status=%d)", devlp, setting_status);
		errno = setting_status;
		return setting_status;
	}
	setting_status = usb_printer_enable_mode_status(setting, 2, &enable_mode);
	if (setting_status != 0) {
		logmessage("USB Printer", "invalid rawd_enable selector for %s (status=%d)",
			   devlp ? devlp : "(null)", setting_status);
		errno = setting_status;
		return setting_status;
	}
	if (enable_mode == 0)
		return 0;

	start_status = usb_printer_p910nd_port_from_device(
		devlp, port, sizeof(port));
	if (start_status != 0) {
		logmessage("USB Printer",
			   "invalid raw printer device path %s (status=%d)",
			   devlp ? devlp : "(null)", start_status);
		errno = start_status;
		return start_status;
	}
	start_status = usb_printer_p910nd_process_name(
		port[0], process_name, sizeof(process_name));
	if (start_status != 0)
		return start_status;

	/*
	 * p910nd uses one process name per printer port. A previous hotplug
	 * completion may have launched this port already, so require a stable,
	 * executable-bound inventory before starting another daemon.
	 */
	if (usb_printer_start_policy_preflight(
		    usb_printer_p910nd_start_presence, usb_printer_start_retry_wait,
		    (void *)process_name, &presence, &scan_error,
		    &start_status) != 0) {
		errno = start_status;
		logmessage("USB Printer",
			   "%s process inventory did not stabilize; refusing duplicate launch (status=%d, scan_error=%d)",
			   process_name, start_status, scan_error);
		errno = start_status;
		return start_status;
	}
	start_action = process_presence_start_action_for_state(presence);
	start_status = process_presence_start_status_for_action(
		start_action, scan_error, 0);
	if (start_status != 0) {
		errno = start_status;
		logmessage("USB Printer",
			   "%s process inventory returned an invalid startup state (status=%d, scan_error=%d)",
			   process_name, start_status, scan_error);
		errno = start_status;
		return start_status;
	}
	if (start_action == PROCESS_PRESENCE_START_NOTIFY) {
		logmessage("USB Printer",
			   "%s is already running; skipping duplicate launch",
			   process_name);
		return 0;
	}

	errno = 0;
	if (enable_mode == 2)
		start_status = eval("/usr/sbin/p910nd", "-b", "-f", devlp, port);
	else
		start_status = eval("/usr/sbin/p910nd", "-f", devlp, port);
	launch_errno = errno;

	if (start_status != 0) {
		start_status = rc_service_eval_failure_errno(start_status, launch_errno);
		errno = start_status;
		logmessage("USB Printer",
			   "p910nd launcher failed for %s (status=%d, launch_errno=%d)",
			   devlp, start_status, launch_errno);
		errno = start_status;
		return start_status;
	}

	/*
	 * p910nd forks and reports success from the parent before the child
	 * acquires its lock and binds the printer socket. Its argv[0] becomes
	 * p9100d, so verify that detached child before acknowledging startup.
	 */
	start_status = usb_printer_daemon_postcondition(process_name);
	if (start_status != 0) {
		/* eval() observes only the daemonizing parent; stop a late child. */
		start_status = usb_printer_daemon_start_failure_recover(
			process_name, start_status);
		logmessage("USB Printer",
			   "p910nd daemon readiness failed for %s (status=%d)",
			   devlp, start_status);
		errno = start_status;
	}

	return start_status;
}

int
stop_p910nd(void)
{
	char* svcs[] = {
		"p910nd",
		"p9100d", "p9101d", "p9102d", "p9103d", "p9104d",
		"p9105d", "p9106d", "p9107d", "p9108d", "p9109d",
		NULL
	};
	return usb_printer_kill_services(svcs, 3, 1);
}

static int
exec_printer_daemons(int call_fw)
{
	int i, has_printer = 0;
	int start_status, first_status = 0, first_errno = 0;
	int script_check_status, script_exists = 0;
	int device_check_status, device_exists = 0;
	char *opt_printer_script = "/opt/bin/on_hotplug_printer.sh";
	char dev_lp[16];

	for (i = 0; i < 10; i++) {
		sprintf(dev_lp, "/dev/usb/lp%d", i);
		device_check_status = check_if_dev_exist_status(dev_lp, &device_exists);
		if (device_check_status != 0) {
			if (device_check_status < 0)
				device_check_status = errno > 0 ? errno : EIO;
			logmessage("USB Printer",
				   "cannot inspect printer device %s (status=%d); deferring device start",
				   dev_lp, device_check_status);
			rc_service_start_record_first_failure(
				&first_status, &first_errno, device_check_status, errno);
			continue;
		}
		if (device_exists) {
			has_printer = 1;
			if (call_fw) {
				script_check_status = check_if_file_exist_status(
					opt_printer_script, &script_exists);
				if (script_check_status != 0) {
					if (script_check_status < 0)
						script_check_status = errno > 0 ? errno : EIO;
					logmessage("USB Printer",
						   "cannot inspect optional printer hook for %s (status=%d)",
						   dev_lp, script_check_status);
					rc_service_start_record_first_failure(
						&first_status, &first_errno, script_check_status, errno);
				} else if (script_exists) {
					int hook_wait_status, hook_errno;

					errno = 0;
					hook_wait_status = doSystem("%s %s", opt_printer_script, dev_lp);
					hook_errno = errno;
					start_status = rc_service_system_command_status(
						hook_wait_status, hook_errno);
					if (start_status != 0) {
						errno = start_status;
						logmessage("USB Printer",
							   "optional printer hook failed for %s (status=%d, wait_status=%d, errno=%d)",
							   dev_lp, start_status, hook_wait_status, hook_errno);
					}
					rc_service_start_record_first_failure(
						&first_status, &first_errno, start_status, errno);
				}
			}
			start_status = start_p910nd(dev_lp);
			rc_service_start_record_first_failure(
				&first_status, &first_errno, start_status, errno);
		}
	}

	if (has_printer) {
#if defined(SRV_U2EC)
		start_status = start_u2ec();
		rc_service_start_record_first_failure(
			&first_status, &first_errno, start_status, errno);
#endif
#if defined(SRV_LPRD)
		start_status = start_lpd();
		rc_service_start_record_first_failure(
			&first_status, &first_errno, start_status, errno);
#endif
	}

	errno = first_status != 0 ? first_errno : 0;
	return first_status;
}

static void
record_usb_printer_stop_status(int *first_status, int *first_errno,
			       const char *daemon, int status)
{
	int operation_errno;

	if (status == 0)
		return;
	operation_errno = service_lifecycle_result_errno(status, errno);
	if (*first_status == 0) {
		*first_status = status;
		*first_errno = operation_errno;
	}
	logmessage("USB Printer",
		   "%s stop failed (status=%d, errno=%d)",
		   daemon, status, operation_errno);
	errno = *first_errno;
}

/*
 * The lock covers the complete stop-and-start transaction. A presence check
 * alone cannot serialize two callers that both observe ABSENT, nor can it
 * prevent a late stop from killing a daemon just started by another caller.
 */
static int
stop_usb_printer_spoolers_unlocked(void)
{
	int stop_status = 0, stop_errno = 0;

#if defined(SRV_U2EC)
	record_usb_printer_stop_status(&stop_status, &stop_errno, "u2ec", stop_u2ec());
#endif
#if defined(SRV_LPRD)
	record_usb_printer_stop_status(&stop_status, &stop_errno, "lpd", stop_lpd());
#endif
	record_usb_printer_stop_status(&stop_status, &stop_errno, "p910nd", stop_p910nd());
	errno = stop_status != 0 ? stop_errno : 0;
	return stop_status;
}

static int
usb_printer_lifecycle_finish(int lock_fd, int operation_status)
{
	int operation_errno = errno;
	int release_status = usb_printer_lifecycle_lock_release(lock_fd);

	if (operation_status != 0) {
		if (operation_errno <= 0)
			operation_errno = operation_status > 0 ?
				operation_status : EIO;
		errno = operation_errno;
		return operation_status;
	}
	if (release_status != 0) {
		if (errno <= 0)
			errno = EIO;
		return errno;
	}
	errno = 0;
	return 0;
}

int
usb_printer_daemon_group_presence_status(int *presence_out)
{
	static const char *const process_names[] = {
#if defined(SRV_U2EC)
		"u2ec",
#endif
#if defined(SRV_LPRD)
		"lpd",
#endif
		"p910nd",
		"p9100d", "p9101d", "p9102d", "p9103d", "p9104d",
		"p9105d", "p9106d", "p9107d", "p9108d", "p9109d"
	};
	int lock_fd, daemon_running, status, any_running = 0;
	size_t i;

	if (!presence_out) {
		errno = EINVAL;
		return EINVAL;
	}
	*presence_out = (int)PROCESS_PRESENCE_UNKNOWN;
	lock_fd = usb_printer_lifecycle_lock_acquire();
	if (lock_fd < 0)
		return errno > 0 ? errno : EIO;

	/*
	 * Snapshot every member under the same lifecycle lock as hotplug and
	 * firmware rollback start/stop transactions. Otherwise a scan could
	 * observe the group halfway through a concurrent stop or restart.
	 */
	status = 0;
	for (i = 0; i < sizeof(process_names) / sizeof(process_names[0]); i++) {
		status = usb_printer_daemon_presence_status(
			process_names[i], &daemon_running);
		if (status != 0)
			break;
		if (daemon_running)
			any_running = 1;
	}
	if (status == 0)
		*presence_out = (int)(any_running ?
			PROCESS_PRESENCE_RUNNING : PROCESS_PRESENCE_ABSENT);

	return usb_printer_lifecycle_finish(lock_fd, status);
}


int
stop_usb_printer_spoolers(void)
{
	int lock_fd, stop_status;

	lock_fd = usb_printer_lifecycle_lock_acquire();
	if (lock_fd < 0)
		return errno > 0 ? errno : EIO;
	errno = 0;
	stop_status = stop_usb_printer_spoolers_unlocked();
	return usb_printer_lifecycle_finish(lock_fd, stop_status);
}

static int
usb_printer_stop_rollback_record_daemon(unsigned int *running_mask,
					const char *process_name,
					unsigned int daemon_bit)
{
	int is_running = 0;
	int status;

	status = usb_printer_daemon_presence_status(process_name, &is_running);
	return usb_printer_stop_rollback_snapshot_record(
		running_mask, daemon_bit, status, is_running);
}

static int
usb_printer_stop_rollback_snapshot(unsigned int *running_mask)
{
	char process_name[] = "p9100d";
	int port, status;

	if (!running_mask) {
		errno = EINVAL;
		return EINVAL;
	}
	*running_mask = 0;
#if defined(SRV_U2EC)
	status = usb_printer_stop_rollback_record_daemon(
		running_mask, "u2ec", USB_PRINTER_STOP_ROLLBACK_U2EC_BIT);
	if (status != 0)
		return status;
#endif
#if defined(SRV_LPRD)
	status = usb_printer_stop_rollback_record_daemon(
		running_mask, "lpd", USB_PRINTER_STOP_ROLLBACK_LPD_BIT);
	if (status != 0)
		return status;
#endif
	/*
	 * stop_p910nd also owns the legacy, unrevised process name. It is the
	 * default port-9100 instance and shares port zero's rollback slot.
	 */
	status = usb_printer_stop_rollback_record_daemon(
		running_mask, "p910nd", USB_PRINTER_STOP_ROLLBACK_P910_BIT(0));
	if (status != 0)
		return status;

	for (port = 0; port < 10; port++) {
		process_name[4] = (char)('0' + port);
		status = usb_printer_stop_rollback_record_daemon(
			running_mask, process_name, (1U << port));
		if (status != 0)
			return status;
	}
	errno = 0;
	return 0;
}

static void
usb_printer_record_rollback_start_status(int *first_status,
					 int *first_errno,
					 const char *daemon, int status)
{
	int operation_errno;

	if (status == 0)
		return;
	operation_errno = errno > 0 ? errno :
		(status > 0 ? status : EIO);
	if (*first_status == 0) {
		*first_status = status;
		*first_errno = operation_errno;
	}
	logmessage("USB Printer",
		   "%s rollback restart failed (status=%d, errno=%d)",
		   daemon, status, operation_errno);
	errno = *first_errno;
}

static int
usb_printer_stop_rollback_restore_unlocked(unsigned int running_mask)
{
	int first_status = 0, first_errno = 0, status, port;
	char devlp[] = "/dev/usb/lp0";

#if defined(SRV_U2EC)
	if (running_mask & USB_PRINTER_STOP_ROLLBACK_U2EC_BIT) {
		errno = 0;
		status = start_u2ec();
		usb_printer_record_rollback_start_status(
			&first_status, &first_errno, "u2ec", status);
	}
#endif
#if defined(SRV_LPRD)
	if (running_mask & USB_PRINTER_STOP_ROLLBACK_LPD_BIT) {
		errno = 0;
		status = start_lpd();
		usb_printer_record_rollback_start_status(
			&first_status, &first_errno, "lpd", status);
	}
#endif
	for (port = 0; port < 10; port++) {
		if (!(running_mask & USB_PRINTER_STOP_ROLLBACK_P910_BIT(port)))
			continue;
		devlp[sizeof("/dev/usb/lp") - 1] = (char)('0' + port);
		errno = 0;
		status = start_p910nd(devlp);
		usb_printer_record_rollback_start_status(
			&first_status, &first_errno, devlp, status);
	}
	errno = first_status != 0 ? first_errno : 0;
	return first_status;
}

/*
 * The caller holds the shared printer lifecycle lock across this snapshot,
 * stop and any compensating restart. Share the same transaction with firmware
 * shutdown and reconfigure/restart so a partial stop cannot strand the group.
 */
static int
usb_printer_stop_spoolers_with_rollback_unlocked(void)
{
	int snapshot_status, stop_status, stop_errno;
	int rollback_status = 0, rollback_errno = 0, saved_errno;
	unsigned int running_mask = 0;

	snapshot_status = usb_printer_stop_rollback_snapshot(&running_mask);
	if (snapshot_status != 0) {
		errno = snapshot_status;
		return snapshot_status;
	}

	errno = 0;
	stop_status = stop_usb_printer_spoolers_unlocked();
	stop_errno = errno;
	if (usb_printer_stop_rollback_required(snapshot_status, stop_status)) {
		rollback_status = usb_printer_stop_rollback_restore_unlocked(
			running_mask);
		rollback_errno = errno;
		saved_errno = usb_printer_stop_rollback_result_errno(
			stop_status, stop_errno, rollback_status, rollback_errno);
		if (rollback_status != 0)
			logmessage("USB Printer",
				   "printer daemon stop failed and rollback was incomplete (stop_status=%d, stop_errno=%d, rollback_status=%d, rollback_errno=%d)",
				   stop_status, stop_errno, rollback_status,
				   rollback_errno);
		errno = saved_errno;
	} else {
		errno = 0;
	}

	return stop_status;
}

int
stop_usb_printer_spoolers_with_rollback(void)
{
	int lock_fd, stop_status;

	lock_fd = usb_printer_lifecycle_lock_acquire();
	if (lock_fd < 0)
		return errno > 0 ? errno : EIO;

	stop_status = usb_printer_stop_spoolers_with_rollback_unlocked();
	return usb_printer_lifecycle_finish(lock_fd, stop_status);
}
static int
usb_printer_spoolers_start_transaction(int call_fw)
{
	int lock_fd, authorization_status, stop_status, stop_errno;

	lock_fd = usb_printer_lifecycle_lock_acquire();
	if (lock_fd < 0)
		return errno > 0 ? errno : EIO;

	/*
	 * p910nd uses AI_PASSIVE and, without an explicit -i address, binds
	 * wildcard listener sockets. Recheck authorization under the lifecycle
	 * lock so a concurrent firewall revocation cannot be bypassed by a
	 * previously queued hotplug/restart notification.
	 */
	authorization_status = services_protected_listener_start_status(
		"USB printer spoolers");
	if (authorization_status != 0)
		return usb_printer_lifecycle_finish(lock_fd, authorization_status);

	errno = 0;
	stop_status = usb_printer_stop_spoolers_with_rollback_unlocked();
	if (stop_status != 0) {
		stop_errno = service_lifecycle_result_errno(stop_status, errno);
		logmessage("USB Printer",
			   "printer start aborted because an existing daemon did not stop; prior group restored where possible (status=%d, errno=%d)",
			   stop_status, stop_errno);
		errno = stop_errno;
		return usb_printer_lifecycle_finish(lock_fd, stop_status);
	}

	errno = 0;
	stop_status = exec_printer_daemons(call_fw);
	return usb_printer_lifecycle_finish(lock_fd, stop_status);
}

int
restart_usb_printer_spoolers(void)
{
	return usb_printer_spoolers_start_transaction(0);
}

int
try_start_usb_printer_spoolers(void)
{
	return usb_printer_spoolers_start_transaction(1);
}

int
try_start_usb_modem_to_wan(void)
{
	int modem_prio, modem_devnum, has_link;
	int modem_config_status, modem_identity_status, link_status, wisp_status;
	int ap_mode, ap_mode_status, should_start;
	int is_modem_wan = 0;
	const char *wisp_ifname = NULL;

	/*
	 * An unreadable router/AP selector is not proof that this is an AP.
	 * Propagate the error so PID 1 keeps the USB hotplug event queued and can
	 * retry once NVRAM becomes readable; legacy get_ap_mode() would silently
	 * classify the unknown state as AP and drop this WAN-start opportunity.
	 */
	ap_mode = 1;
	ap_mode_status = get_ap_mode_status(&ap_mode);
	ap_mode_status = modem_wan_ap_mode_start_status(
		ap_mode_status, ap_mode, &should_start);
	if (ap_mode_status != 0) {
		errno = ap_mode_status;
		logmessage("USB hotplug",
			   "cannot determine router/AP mode; preserving event for retry (status=%d)",
			   ap_mode_status);
		errno = ap_mode_status;
		return ap_mode_status;
	}
	if (!should_start)
		return 0;

	/* Read priority and modem readiness as one checked configuration snapshot. */
	modem_config_status = get_modem_wan_start_config_status(
		&modem_prio, &modem_devnum);
	if (modem_config_status != 0) {
		errno = modem_config_status;
		logmessage("USB hotplug",
			   "cannot read modem WAN startup configuration; preserving event for retry (status=%d)",
			   modem_config_status);
		errno = modem_config_status;
		return modem_config_status;
	}
	if (modem_prio < 1)
		return 0;

	/* Do not auto-start when the current modem-WAN identity is unknown. */
	modem_identity_status = get_usb_modem_wan_status(0, &is_modem_wan);
	if (!modem_wan_auto_start_allowed(modem_identity_status, is_modem_wan)) {
		if (modem_identity_status != 0) {
			errno = modem_identity_status;
			logmessage("USB hotplug",
				   "refusing modem auto-start because WAN modem identity cannot be read (status=%d)",
				   modem_identity_status);
			errno = modem_identity_status;
			return modem_identity_status;
		}
		return 0;
	}

	/* check modem enabled and ready */
	if (!modem_devnum)
		return 0;

	if (modem_prio == 2) {
		wisp_status = get_apcli_wisp_ifname_status(&wisp_ifname);
		if (wisp_status != 0) {
			errno = wisp_status;
			logmessage("USB hotplug",
				   "refusing modem auto-start because AP-client WISP configuration is unavailable (status=%d)",
				   wisp_status);
			errno = wisp_status;
			return wisp_status;
		}
		if (wisp_ifname)
			return 0;

		errno = 0;
		has_link = get_wan_ether_link_direct(0);
		link_status = modem_wan_link_probe_error(has_link, errno);
		if (link_status != 0) {
			errno = link_status;
			logmessage("USB hotplug",
				   "refusing modem auto-start because WAN Ethernet link state is unknown (status=%d)",
				   link_status);
			errno = link_status;
			return link_status;
		}

		if (has_link)
			return 0;
	}

	logmessage("USB hotplug", "try start USB Modem as WAN connection...");

	return try_wan_reconnect(1, 0);
}

