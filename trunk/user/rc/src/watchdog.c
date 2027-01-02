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
#include <signal.h>
#include <time.h>
#include <errno.h>
#include <sys/time.h>
#include <unistd.h>
#include <stdlib.h>
#include <sys/types.h>
#include <stdarg.h>

#include <syslog.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <math.h>
#include <string.h>
#include <sys/wait.h>
#include <linux/limits.h>

#include "rc.h"
#include "service_start_status.h"
#include "rc_io_retry_policy.h"
#include <process_inventory.h>
#include <process_pidfile.h>
#include "process_presence_start_policy.h"
#include "detached_daemon_start_policy.h"
#include "watchdog_signal_policy.h"
#include "watchdog_instance_lock_policy.h"
#include "watchdog_ntp_policy.h"
#include "watchdog_wireless_state_policy.h"
#include "timezone_env_policy.h"
#include "watchdog_httpd_probe_policy.h"
#include "ap_mode_read_policy.h"
#include "wan_nvram_status_policy.h"

#include "service_wait_policy.h"

#include "watchdog_process_executable_policy.h"

#define WD_NORMAL_PERIOD	10		/* 10s */

#define WD_PID_FILE		"/var/run/watchdog.pid"
#define WD_LOCK_FILE		"/tmp/watchdog.lock"

enum
{
	RADIO5_ACTIVE = 0,
	GUEST5_ACTIVE,
	RADIO2_ACTIVE,
	GUEST2_ACTIVE,
	ACTIVEITEMS
};

static int svcStatus[ACTIVEITEMS] = {-1, -1, -1, -1};
/* Shared by manual wireless refresh and the scheduled cache reconciler. */
static int watchdog_wireless_reload_reset_pending[2] = { 0, 0 };
static int wd_ap_mode_read_error = 0;

static int ntpc_timer = -1;
static int ntpc_server_idx = 0;
static int ntpc_tries = 0;
static int ntp_ready_publish_error = 0;

static int httpd_missing = 0;
static int dnsmasq_missing = 0;

static struct itimerval wd_itv;

/* Signal handlers only record events; the watchdog loop owns all work. */
static volatile sig_atomic_t wd_pending_events = 0;

/* Held for the entire daemon lifetime to serialize watchdog instances. */
static int watchdog_instance_lock_fd = -1;

static int
wd_alarmtimer(unsigned long sec, unsigned long usec)
{
	wd_itv.it_value.tv_sec  = sec;
	wd_itv.it_value.tv_usec = usec;
	wd_itv.it_interval = wd_itv.it_value;
	return setitimer(ITIMER_REAL, &wd_itv, NULL);
}

#ifdef HTTPD_CHECK
static int
watchdog_checked_nvram_get(void *context, const char *name, char **value)
{
    (void)context;
    return nvram_get_checked(name, value);
}

static int
watchdog_httpd_read_int(const char *name, int missing_value, int *result)
{
    return watchdog_nvram_read_int_status(name, missing_value, result);
}
static int
httpd_check_v2()
{
    FILE *fp = NULL;
    int i, httpd_live, http_port, http_proto = 0, current_port, status;
    int probe_open_errno, probe_read_error, probe_read_errno;
    int probe_close_result, probe_close_errno;
    int probe_result = 1, probe_path_length;
    int probe_command_result, probe_command_errno;
    char line[80], login_timestamp[32];
    char probe_directory[] = "/tmp/watchdog-httpd-probe.XXXXXX";
    char probe_file[PATH_MAX];
    unsigned long login_uptime;
    long now;
    static int check_count_down = 3;
    static int httpd_timer = 0;

    /* skip 30 seconds after start watchdog */
    if (check_count_down) {
        check_count_down--;
        return 1;
    }

    /* check every 30 seconds */
    httpd_timer = (httpd_timer + 1) % 3;
    if (httpd_timer)
        return 1;

    /* A backend failure is not evidence that the web server is dead. */
    status = rc_wan_nvram_copy_value(
        watchdog_checked_nvram_get, NULL, "login_timestamp",
        login_timestamp, sizeof(login_timestamp));
    if (status != 0) {
        logmessage("watchdog",
                   "cannot read HTTPD login timestamp; skipping liveness probe (status=%d)",
                   status);
        return 1;
    }
    if (!login_timestamp[0])
        return 1;
    status = watchdog_httpd_login_timestamp_parse(login_timestamp,
                                                  &login_uptime);
    if (status != 0) {
        logmessage("watchdog",
                   "invalid HTTPD login timestamp; skipping liveness probe (status=%d)",
                   status);
        return 1;
    }

    now = uptime();
    if (now < 0 || (unsigned long)now < login_uptime ||
        (unsigned long)now - login_uptime < 60UL)
        return 1;

#if defined (SUPPORT_HTTPS)
    status = watchdog_httpd_read_int("http_proto", 0, &http_proto);
    if (status != 0) {
        logmessage("watchdog",
                   "cannot read HTTPD protocol; skipping liveness probe (status=%d)",
                   status);
        return 1;
    }
#endif

    status = watchdog_httpd_read_int("http_lanport", 0, &http_port);
    if (status != 0) {
        logmessage("watchdog",
                   "cannot read HTTPD LAN port; skipping liveness probe (status=%d)",
                   status);
        return 1;
    }
    if (!watchdog_httpd_probe_config_usable(
            0, 1, http_port, http_proto))
        return 1;

    /*
     * mkdtemp() atomically creates an owner-only directory under sticky /tmp.
     * A shared predictable output path can be replaced with a symlink between
     * unlink() and wget's open(), letting this root watchdog overwrite the target.
     * Keep the result below the private directory and wait for wget to exit
     * before cleanup so no detached writer can recreate or race the path.
     */
    probe_file[0] = '\0';
    if (!mkdtemp(probe_directory)) {
        status = errno > 0 ? errno : EIO;
        logmessage("watchdog",
                   "cannot create private HTTPD probe directory; skipping liveness decision (status=%d)",
                   status);
        return 1;
    }
    probe_path_length = snprintf(probe_file, sizeof(probe_file),
                                 "%s/result", probe_directory);
    if (probe_path_length < 0 ||
        (size_t)probe_path_length >= sizeof(probe_file)) {
        status = ENAMETOOLONG;
        logmessage("watchdog",
                   "private HTTPD probe path is too long; skipping liveness decision");
        goto probe_cleanup;
    }

    /*
     * httpd will not count 127.0.0.1; the private output path is shell-safe.
     * A system()/shell execution failure is not evidence that HTTPD is down.
     * Ordinary wget exit statuses (including connection failure) remain part
     * of the existing liveness decision.
     */
    errno = 0;
    probe_command_result = doSystem(
        "wget -q -T 1 http://127.0.0.1:%d/httpd_check.htm -O %s",
        http_port, probe_file);
    probe_command_errno = errno;
    status = watchdog_httpd_probe_command_status(
        probe_command_result, probe_command_errno);
    if (status != 0) {
        logmessage("watchdog",
                   "cannot execute or wait for HTTPD probe; skipping liveness decision (status=%d)",
                   status);
        goto probe_cleanup;
    }

    httpd_live = 0;
    for (i = 0; i < 3; i++) {
        errno = 0;
        fp = fopen(probe_file, "r");
        if (fp == NULL) {
            probe_open_errno = errno > 0 ? errno : EIO;
            status = watchdog_httpd_probe_file_io_status(
                probe_open_errno, 0, 0, 0, 0);
        } else {
            errno = 0;
            if (fgets(line, sizeof(line), fp) != NULL &&
                !ferror(fp) && strstr(line, "ASUSTeK"))
                httpd_live = 1;
            probe_read_error = ferror(fp);
            probe_read_errno = errno;
            errno = 0;
            probe_close_result = fclose(fp);
            probe_close_errno = errno;
            status = watchdog_httpd_probe_file_io_status(
                0, probe_read_error, probe_read_errno,
                probe_close_result, probe_close_errno);
        }
        if (status != 0) {
            logmessage("watchdog",
                       "cannot read HTTPD probe result; skipping liveness decision (status=%d)",
                       status);
            goto probe_cleanup;
        }

        if (httpd_live)
            break;

        /* A failed or changed port read cancels this probe, never the service. */
        status = watchdog_httpd_read_int("http_lanport", 0, &current_port);
        if (!watchdog_httpd_probe_port_unchanged(status, current_port,
                                                 http_port)) {
            if (status != 0)
                logmessage("watchdog",
                           "cannot recheck HTTPD LAN port; skipping restart decision (status=%d)",
                           status);
            goto probe_cleanup;
        }

        if (i + 1 < 3 && service_wait_seconds(1) != 0) {
            status = errno > 0 ? errno : EIO;
            logmessage("watchdog",
                       "HTTPD probe wait failed; skipping liveness decision (status=%d)",
                       status);
            probe_result = 1;
            goto probe_cleanup;
        }
    }

    if (!httpd_live) {
        dbg("httpd is so dead!!!\n");
        probe_result = 0;
    }

probe_cleanup:
    if (probe_file[0] && unlink(probe_file) != 0 && errno != ENOENT) {
        status = errno > 0 ? errno : EIO;
        logmessage("watchdog",
                   "cannot remove private HTTPD probe result (status=%d); skipping liveness decision",
                   status);
        probe_result = 1;
    }
    errno = 0;
    if (rmdir(probe_directory) != 0 && errno != ENOENT) {
        status = errno > 0 ? errno : EIO;
        logmessage("watchdog",
                   "cannot remove private HTTPD probe directory (status=%d); skipping liveness decision",
                   status);
        probe_result = 1;
    }

    return probe_result;
}
#endif

static int
watchdog_nvram_read_int_status(const char *name, int missing_value, int *value)
{
	char *text = NULL;
	int api_result, saved_errno;

	if (!name || !value)
		return EINVAL;
	errno = 0;
	api_result = nvram_get_checked(name, &text);
	saved_errno = errno;
	return rc_wan_nvram_read_int_status(
		api_result, saved_errno, text, missing_value, value);
}


static int
watchdog_ntp_transaction_get(void *context, const char *name, char **value)
{
	if (!context || !name || !value) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get((struct nvram_transaction *)context,
				     name, value);
}



static int
watchdog_read_schedule_snapshot(struct watchdog_ntp_schedule_snapshot *snapshot)
{
	struct nvram_transaction transaction;
	int snapshot_status, end_status, end_errno;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if (nvram_transaction_begin(&transaction) != 0)
		return errno > 0 ? errno : EIO;
	snapshot_status = watchdog_ntp_schedule_snapshot_read(
		watchdog_ntp_transaction_get, &transaction, snapshot);
	errno = 0;
	end_status = nvram_transaction_end(&transaction);
	end_errno = errno;
	if (snapshot_status == 0 && end_status != 0)
		snapshot_status = end_errno > 0 ? end_errno : EIO;
	if (snapshot_status != 0)
		memset(snapshot, 0, sizeof(*snapshot));
	return snapshot_status;
}

static int
refresh_ntp(void)
{
	struct nvram_transaction transaction;
	int result = 0;
	int stop_status, snapshot_status, end_status, end_errno, saved_errno;
	int next_ntpc_server_idx;
	char *svcs[] = { "ntpd", NULL };
	char ntp_addr[WATCHDOG_NTP_SERVER_COUNT][WATCHDOG_NTP_SERVER_MAX];
	char *ntp_server;

	if (nvram_transaction_begin(&transaction) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage("NTP Client",
			   "Cannot begin NVRAM snapshot before refresh (status %d)",
			   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return saved_errno;
	}

	snapshot_status = watchdog_ntp_read_server_pair(
		watchdog_ntp_transaction_get, &transaction,
		ntp_addr[0], sizeof(ntp_addr[0]),
		ntp_addr[1], sizeof(ntp_addr[1]));
	errno = 0;
	end_status = nvram_transaction_end(&transaction);
	end_errno = errno;
	if (snapshot_status == 0 && end_status != 0)
		snapshot_status = end_errno ? end_errno : EIO;
	if (snapshot_status != 0) {
		logmessage("NTP Client",
			   "Cannot read a complete NTP server snapshot; preserving the running ntpd (status %d)",
			   snapshot_status);
		rc_service_lifecycle_restore_errno(snapshot_status);
		return snapshot_status;
	}

	snapshot_status = watchdog_ntp_resolve_server_pair(
		ntp_addr[0], sizeof(ntp_addr[0]), ntp_addr[1], sizeof(ntp_addr[1]));
	if (snapshot_status != 0) {
		logmessage("NTP Client",
			   "NTP server configuration is invalid; preserving the running ntpd (status %d)",
			   snapshot_status);
		rc_service_lifecycle_restore_errno(snapshot_status);
		return snapshot_status;
	}

	stop_status = kill_services(svcs, 3, 1);
	if (!watchdog_ntp_refresh_should_launch(stop_status)) {
		saved_errno = rc_service_start_failure_errno(stop_status, errno);
		logmessage("NTP Client",
			   "Previous ntpd instance did not stop (status %d); refusing overlapping synchronization",
			   stop_status);
		rc_service_lifecycle_restore_errno(saved_errno);
		return stop_status;
	}

	if (watchdog_ntp_next_server_index(ntpc_server_idx,
					   &next_ntpc_server_idx) != 0) {
		logmessage("NTP Client",
			   "Invalid NTP server selector %d; resetting to the first configured server",
			   ntpc_server_idx);
		ntpc_server_idx = 0;
		if (watchdog_ntp_next_server_index(ntpc_server_idx,
						   &next_ntpc_server_idx) != 0) {
			errno = EINVAL;
			return EINVAL;
		}
	}
	ntp_server = ntp_addr[ntpc_server_idx];
	/* Preserve this command's errno, not a previous stop/snapshot operation. */
	errno = 0;
	result = eval("/usr/sbin/ntpd", "-qt", "-S", NTPC_DONE_SCRIPT, "-p", ntp_server);
	saved_errno = errno;
	/* Rotate after failures too; otherwise an offline primary starves its backup. */
	ntpc_server_idx = next_ntpc_server_idx;

	logmessage("NTP Client", "Synchronizing time to %s (status %d).", ntp_server, result);
	errno = saved_errno;
	return result;
}

int
is_ntpc_updated(void)
{
	int ntpc_counter, status;

	status = watchdog_nvram_read_int_status("ntpc_counter", 0,
					       &ntpc_counter);
	if (status != 0) {
		logmessage("NTP Client",
			   "cannot read NTP step counter; treating synchronization state as unknown (status=%d)",
			   status);
		return 0;
	}
	return ntpc_counter > 0;
}

static void
ntpc_handler(void)
{
	int ntp_period, status;

	status = watchdog_nvram_read_int_status("ntp_period", 0, &ntp_period);
	if (status != 0) {
		logmessage("NTP Client",
			   "cannot read NTP refresh interval; skipping this refresh cycle (status=%d)",
			   status);
		return;
	}
	if (ntp_period < 1)
		return;

	if (ntp_period > 336)
		ntp_period = 336; // max two weeks

	ntp_period = ntp_period * 360;

	// update ntp every period time
	ntpc_timer = (ntpc_timer + 1) % ntp_period;
	if (ntpc_timer == 0) {
		setenv_tz();
		refresh_ntp();
	} else if (!is_ntpc_updated()) {
		int ntp_skip = 3;	// update every 30s
		
		ntpc_tries++;
		if (ntpc_tries > 60)
			ntp_skip = 30;	// update every 5m
		else if (ntpc_tries > 9)
			ntp_skip = 6;	// update every 60s
		
		if (!(ntpc_tries % ntp_skip))
			refresh_ntp();
	}
}

static void
ntpc_ready_handler(void)
{
	int ntpc_counter = 0, ntp_ready = 0, retry_required = 0;
	int counter_status, ready_status, status;

	counter_status = watchdog_nvram_read_int_status(
		"ntpc_counter", 0, &ntpc_counter);
	ready_status = watchdog_nvram_read_int_status(
		"ntp_ready", 0, &ntp_ready);
	status = watchdog_ntp_ready_decision(
		counter_status, ntpc_counter, ready_status, ntp_ready,
		&retry_required);
	if (status != 0) {
		if (ntp_ready_publish_error != status)
			logmessage("NTP Client",
				   "cannot read NTP readiness state; retaining it until a checked retry (status=%d)",
				   status);
		ntp_ready_publish_error = status;
		return;
	}
	if (!retry_required) {
		if (ntp_ready_publish_error != 0)
			logmessage("NTP Client", "NTP readiness state read recovered");
		ntp_ready_publish_error = 0;
		return;
	}

	/*
	 * ntpc_updated_main() may have been interrupted before its settle wait
	 * completed. This daemon-side retry is the durable path: never publish
	 * ntp_ready until a complete bounded settle interval has elapsed.
	 */
	status = service_wait_seconds(5);
	if (status != 0) {
		status = errno > 0 ? errno : EIO;
		if (ntp_ready_publish_error != status)
			logmessage("NTP Client",
				   "NTP readiness settle retry failed; retaining ntp_ready clear (status=%d)",
				   status);
		ntp_ready_publish_error = status;
		return;
	}

	status = nvram_set_int("ntp_ready", 1);
	if (status != 0) {
		if (ntp_ready_publish_error != status)
			logmessage("NTP Client",
				   "cannot persist NTP readiness (status=%d)", status);
	} else if (ntp_ready_publish_error != 0) {
		logmessage("NTP Client", "NTP readiness publication recovered");
	}
	ntp_ready_publish_error = status;
}



static int wd_wan_gateway_read_error = 0;
static int wd_lan_gateway_read_error = 0;


static int wd_wan_ip_read_error = 0;
static int wd_lan_ip_read_error = 0;

static int
watchdog_wan_ip_available(int *available)
{
	in_addr_t address;
	int lookup_status;

	if (!available)
		return EINVAL;
	*available = 0;
	errno = 0;
	address = get_wan_ip4(0);
	lookup_status = (address == INADDR_ANY && errno > 0) ? errno : 0;
	return watchdog_ntp_ip_lookup_status(
		lookup_status, address != INADDR_ANY, available);
}


static int
watchdog_lan_ip_available(int *available)
{
	in_addr_t address;
	int lookup_status;

	if (!available)
		return EINVAL;
	*available = 0;
	errno = 0;
	address = get_lan_ip4();
	lookup_status = (address == INADDR_ANY && errno > 0) ? errno : 0;
	return watchdog_ntp_ip_lookup_status(
		lookup_status, address != INADDR_ANY, available);
}


static int
watchdog_wan_gateway_available(int *available)
{
	char gateway[16];
	int read_status;

	if (!available)
		return EINVAL;
	*available = 0;
	gateway[0] = '\0';
	read_status = get_wan_unit_value_copy_status(
		0, "gateway", gateway, sizeof(gateway));
	return watchdog_ntp_gateway_status(
		read_status,
		read_status == 0 ? is_valid_ipv4(gateway) : 0,
		available);
}


static int
watchdog_lan_gateway_available(int *available)
{
	char *gateway = NULL;
	int api_result, saved_errno, read_status, valid_gateway = 0;

	if (!available)
		return EINVAL;
	*available = 0;

	errno = 0;
	api_result = nvram_get_checked("lan_gateway_t", &gateway);
	saved_errno = errno;
	read_status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (read_status == 0 && api_result == 1 && !gateway)
		read_status = EIO;
	if (read_status == 0 && api_result == 1)
		valid_gateway = is_valid_ipv4(gateway);

	return watchdog_ntp_gateway_status(
		read_status, valid_gateway, available);
}


static void
inet_handler(int is_ap_mode)
{
	int ip_available, ip_status;
	int gateway_available, gateway_status;

	if (!is_ap_mode)
	{
		int deferred_wanup = 0, deferred_wanup_due = 0;
		int deferred_wanup_status;

		deferred_wanup_status = watchdog_nvram_read_int_status(
			"deferred_wanup_t", 0, &deferred_wanup);
		if (deferred_wanup_status == 0)
			deferred_wanup_status = watchdog_deferred_wanup_due(
				0, deferred_wanup, uptime(), &deferred_wanup_due);
		if (deferred_wanup_status != 0)
			logmessage("watchdog",
				   "cannot check deferred WAN-up deadline; retrying next timer cycle (status=%d)",
				   deferred_wanup_status);
		else if (deferred_wanup_due) {
			notify_rc("deferred_wan_connect");
			return;
		}
		
		ip_status = watchdog_wan_ip_available(&ip_available);
		if (ip_status != 0) {
			if (wd_wan_ip_read_error != ip_status)
				logmessage("NTP Client",
					   "cannot determine WAN IPv4 address; retrying next watchdog cycle (status=%d)",
					   ip_status);
			wd_wan_ip_read_error = ip_status;
		} else {
			if (wd_wan_ip_read_error != 0)
				logmessage("NTP Client", "WAN IPv4 address lookup recovered");
			wd_wan_ip_read_error = 0;
		}
		if (ip_status == 0 && ip_available) {
			gateway_status = watchdog_wan_gateway_available(
				&gateway_available);
			if (gateway_status != 0) {
				if (wd_wan_gateway_read_error != gateway_status)
					logmessage("NTP Client",
						   "cannot read WAN gateway; retrying next watchdog cycle (status=%d)",
						   gateway_status);
				wd_wan_gateway_read_error = gateway_status;
			} else {
				if (wd_wan_gateway_read_error != 0)
					logmessage("NTP Client", "WAN gateway read recovered");
				wd_wan_gateway_read_error = 0;
				if (gateway_available) {
					/* sync time to ntp server if necessary */
					ntpc_handler();
				}
			}
		}
	}
	else
	{
		ip_status = watchdog_lan_ip_available(&ip_available);
		if (ip_status != 0) {
			if (wd_lan_ip_read_error != ip_status)
				logmessage("NTP Client",
					   "cannot determine LAN IPv4 address; retrying next watchdog cycle (status=%d)",
					   ip_status);
			wd_lan_ip_read_error = ip_status;
		} else {
			if (wd_lan_ip_read_error != 0)
				logmessage("NTP Client", "LAN IPv4 address lookup recovered");
			wd_lan_ip_read_error = 0;
		}
		if (ip_status == 0 && ip_available) {
			gateway_status = watchdog_lan_gateway_available(
				&gateway_available);
			if (gateway_status != 0) {
				if (wd_lan_gateway_read_error != gateway_status)
					logmessage("NTP Client",
						   "cannot read LAN gateway; retrying next watchdog cycle (status=%d)",
						   gateway_status);
				wd_lan_gateway_read_error = gateway_status;
			} else {
				if (wd_lan_gateway_read_error != 0)
					logmessage("NTP Client", "LAN gateway read recovered");
				wd_lan_gateway_read_error = 0;
				if (gateway_available)
					ntpc_handler();
			}
		}
	}
}

int timecheck_reboot(char *activeSchedule)
{
	int active, current_time, current_date, Time2Active, Date2Active;
	int hour, minute, i;
	int read_result, read_errno, timezone_status;
	char *time_zone = NULL;
	char timezone_env[64];
	static int previous_timezone_error;
	time_t now;
	struct tm *tm;

	if (!activeSchedule || strlen(activeSchedule) != 11)
		return 0;

	for (i = 0; i < 7; i++) {
		if (activeSchedule[i] != '0' && activeSchedule[i] != '1')
			return 0;
	}
	for (i = 7; i < 11; i++) {
		if (activeSchedule[i] < '0' || activeSchedule[i] > '9')
			return 0;
	}

	hour = (activeSchedule[7] - '0') * 10 + activeSchedule[8] - '0';
	minute = (activeSchedule[9] - '0') * 10 + activeSchedule[10] - '0';
	if (hour > 23 || minute > 59)
		return 0;

	errno = 0;
	read_result = nvram_get_checked("time_zone_x", &time_zone);
	read_errno = errno;
	timezone_status = rc_timezone_env_format_status(
		read_result, read_errno, time_zone,
		timezone_env, sizeof(timezone_env));
	if (timezone_status != 0) {
		if (previous_timezone_error != timezone_status)
			logmessage("reboot scheduler",
				   "cannot evaluate scheduled action because timezone is unavailable (status=%d)",
				   timezone_status);
		previous_timezone_error = timezone_status;
		errno = timezone_status;
		return 0;
	}
	if (setenv("TZ", timezone_env + 3, 1) != 0) {
		timezone_status = errno ? errno : EIO;
		if (previous_timezone_error != timezone_status)
			logmessage("reboot scheduler",
				   "cannot publish timezone for scheduled action (status=%d)",
				   timezone_status);
		previous_timezone_error = timezone_status;
		errno = timezone_status;
		return 0;
	}
	tzset();
	if (previous_timezone_error != 0)
		logmessage("reboot scheduler", "timezone read recovered");
	previous_timezone_error = 0;

	if (time(&now) == (time_t)-1) {
		int time_error = errno ? errno : EIO;
		logmessage("reboot scheduler",
			   "cannot read current time for scheduled action (status=%d)",
			   time_error);
		errno = time_error;
		return 0;
	}
	tm = localtime(&now);
	if (!tm)
		return 0;
	current_time = tm->tm_hour * 60 + tm->tm_min;
	current_date = 1 << (6 - tm->tm_wday);
	active = 0;
	Time2Active = hour * 60 + minute;
	Date2Active = 0;

	for (i = 0; i <= 6; i++)
		Date2Active |= (activeSchedule[i] - '0') << (6 - i);

	if ((current_time == Time2Active) && (Date2Active & current_date))
		active = 1;

	//dbG("[watchdog] current_time=%d, ActiveTime=%d, current_date=%d, ActiveDate=%d, active=%d\n",
	//	current_time, Time2Active, current_date, Date2Active, active);

	return active;
}

/*
 * Commit the scheduler's cached state only after PID 1 accepts the event.
 * A failed queue operation leaves the old state intact so the next watchdog
 * tick retries rather than silently losing a radio/guest schedule transition.
 */
static void
watchdog_queue_state_notification(int *current_state, int requested_state,
                                  const char *event_name)
{
	int queue_status, saved_errno;

	if (!current_state || !event_name)
		return;

	errno = 0;
	queue_status = notify_rc_status(event_name);
	saved_errno = errno;
	*current_state = watchdog_notification_state_commit(
		*current_state, requested_state, queue_status);
	if (queue_status != 0) {
		if (saved_errno <= 0)
			saved_errno = EIO;
		logmessage("watchdog",
			   "cannot queue scheduled wireless event %s (status=%d errno=%d); will retry",
			   event_name, queue_status, saved_errno);
	}
}

/*
 * Resolve one band's checked scheduler state. Read failures must preserve the
 * prior notification cache so the next watchdog tick can retry the transition.
 */
static void
watchdog_wireless_band_timecheck(int is_5g, int radio_item, int guest_item)
{
	static int previous_radio_error[2] = { 0, 0 };
	static int previous_reload_error[2] = { 0, 0 };
	static int previous_guest_error[2] = { 0, 0 };
	int band_index = is_5g ? 1 : 0;
	const char *band = is_5g ? "5GHz" : "2.4GHz";
	const char *reload_key = is_5g ? "reload_svc_wl" : "reload_svc_rt";
	const char *radio_on_event = is_5g ? "control_wifi_radio_wl_on" : "control_wifi_radio_rt_on";
	const char *radio_off_event = is_5g ? "control_wifi_radio_wl_off" : "control_wifi_radio_rt_off";
	const char *guest_on_event = is_5g ? "control_wifi_guest_wl_on" : "control_wifi_guest_rt_on";
	const char *guest_off_event = is_5g ? "control_wifi_guest_wl_off" : "control_wifi_guest_rt_off";
	int enabled = 0, radio_on = 0, guest_on = 0;
	int reload_marker = 0, reload_required = 0;
	int main_ap_is_up = 0, main_ap_status = 0;
	int status, radio_status = 0, guest_status = 0;
	int requested_state, changed;

	status = wireless_watchdog_schedule_snapshot_status(
		is_5g, &enabled, &radio_on, &guest_on,
		&radio_status, &guest_status);
	if (status == 0)
		status = radio_status;
	if (watchdog_wireless_schedule_config_error_requires_shutdown(status)) {
		int shutdown_status = watchdog_wireless_state_change(
			0, svcStatus[radio_item], 0, &requested_state, &changed);

		if (shutdown_status == 0) {
			if (changed)
				watchdog_queue_state_notification(&svcStatus[radio_item],
								  requested_state, radio_off_event);
			if (svcStatus[radio_item] == 0) {
				/* Radio OFF also tears down every guest VIF in this band. */
				svcStatus[guest_item] = -1;
				previous_guest_error[band_index] = 0;
			}
		}
		if (previous_radio_error[band_index] != status)
			logmessage("watchdog",
				   "%s radio schedule configuration is invalid; retrying fail-closed OFF (status=%d)",
				   band, status);
		previous_radio_error[band_index] = status;
		return;
	}
	status = watchdog_wireless_state_change(
		status, svcStatus[radio_item], radio_on, &requested_state, &changed);
	if (status != 0) {
		if (previous_radio_error[band_index] != status)
			logmessage("watchdog",
				   "%s radio scheduler state is unknown; preserving cached state (status=%d)",
				   band, status);
		previous_radio_error[band_index] = status;
		return;
	}
	if (previous_radio_error[band_index] != 0)
		logmessage("watchdog", "%s radio scheduler state recovered", band);
	previous_radio_error[band_index] = 0;

	/*
	 * A disabled band cannot have a live guest VIF. Clear the guest cache after
	 * resolving radio state so a stale ON notification cannot survive
	 * disablement and suppress a later guest activation after re-enable.
	 */
	if (!enabled) {
		if (watchdog_wireless_disabled_band_guest_cache_reset_required(
			    enabled, radio_on)) {
			svcStatus[guest_item] = -1;
			previous_guest_error[band_index] = 0;
		}
		return;
	}
	status = watchdog_nvram_read_int_status(reload_key, 0, &reload_marker);
	status = watchdog_wireless_reload_marker_status(
		status, reload_marker, &reload_required);
	watchdog_wireless_reload_reset_pending[band_index] =
		watchdog_wireless_reload_marker_reset_pending_after_read(
			status, reload_marker, watchdog_wireless_reload_reset_pending[band_index]);
	if (status != 0) {
		if (previous_reload_error[band_index] != status)
			logmessage("watchdog",
				   "%s scheduler reload marker is unknown; preserving cached state (status=%d)",
				   band, status);
		previous_reload_error[band_index] = status;
		return;
	}
	if (previous_reload_error[band_index] != 0)
		logmessage("watchdog", "%s scheduler reload marker recovered", band);
	previous_reload_error[band_index] = 0;

	if (watchdog_wireless_reload_reset_pending[band_index]) {
		/*
		 * A previous clear may have committed even when its immediate
		 * readback failed. A later successful marker read of zero confirms
		 * that pending clear and must still invalidate both caches.
		 */
		if (reload_required) {
			int reset_status, reset_errno;
			errno = 0;
			reset_status = nvram_set_int_temp(reload_key, 0);
			reset_errno = errno;
			if (reset_status != 0) {
				int readback_status, persisted_marker = -1;

				readback_status = watchdog_nvram_read_int_status(
					reload_key, 0, &persisted_marker);
				if (!watchdog_wireless_reload_marker_write_allows_cache_reset(
					    reset_status, readback_status, persisted_marker)) {
					logmessage("watchdog",
						   "%s scheduler cache reset failed; preserving previous state (write=%d errno=%d readback=%d marker=%d)",
						   band, reset_status, reset_errno,
						   readback_status, persisted_marker);
					return;
				}
				logmessage("watchdog",
					   "%s scheduler cache reset reported failure after zero readback; invalidating cached state (status=%d errno=%d)",
					   band, reset_status, reset_errno);
			}
		}
		watchdog_wireless_reload_reset_pending[band_index] = 0;
		svcStatus[radio_item] = -1;
		svcStatus[guest_item] = -1;
	}

	status = watchdog_wireless_state_change(
		0, svcStatus[radio_item], radio_on, &requested_state, &changed);
	if (status != 0) {
		logmessage("watchdog",
			   "%s radio scheduler state is invalid; preserving cached state (status=%d)",
			   band, status);
		return;
	}
	if (changed)
		watchdog_queue_state_notification(&svcStatus[radio_item],
						  requested_state,
						  radio_on ? radio_on_event : radio_off_event);

	if (!radio_on) {
		svcStatus[guest_item] = -1;
		previous_guest_error[band_index] = 0;
		return;
	}
	status = guest_status;
	if (watchdog_wireless_schedule_config_error_requires_shutdown(status)) {
		int shutdown_status = watchdog_wireless_state_change(
			0, svcStatus[guest_item], 0, &requested_state, &changed);

		if (shutdown_status == 0 && changed)
			watchdog_queue_state_notification(&svcStatus[guest_item],
							  requested_state, guest_off_event);
		if (previous_guest_error[band_index] != status)
			logmessage("watchdog",
				   "%s guest schedule configuration is invalid; retrying fail-closed OFF (status=%d)",
				   band, status);
		previous_guest_error[band_index] = status;
		return;
	}
	if (status == 0 && guest_on)
		main_ap_status = wireless_guest_main_ap_state_status(is_5g, &main_ap_is_up);
	if (status == 0)
		status = watchdog_wireless_guest_main_ready_status(
			guest_on, main_ap_status, main_ap_is_up);
	status = watchdog_wireless_state_change(
		status, svcStatus[guest_item], guest_on, &requested_state, &changed);
	if (status != 0) {
		if (previous_guest_error[band_index] != status) {
			if (status == -ENETDOWN)
				logmessage("watchdog",
					   "%s guest ON deferred until the main AP is up; preserving cached state",
					   band);
			else
				logmessage("watchdog",
					   "%s guest scheduler state is unknown; preserving cached state (status=%d)",
					   band, status);
		}
		previous_guest_error[band_index] = status;
		return;
	}
	if (previous_guest_error[band_index] != 0)
		logmessage("watchdog", "%s guest scheduler state recovered", band);
	previous_guest_error[band_index] = 0;
	if (changed)
		watchdog_queue_state_notification(&svcStatus[guest_item],
						  requested_state,
						  guest_on ? guest_on_event : guest_off_event);
}

/* Check for time-dependent service. */
static int
svc_timecheck(void)
{
#if BOARD_HAS_5G_RADIO
	watchdog_wireless_band_timecheck(1, RADIO5_ACTIVE, GUEST5_ACTIVE);
#endif
	watchdog_wireless_band_timecheck(0, RADIO2_ACTIVE, GUEST2_ACTIVE);
	{
		static int previous_schedule_snapshot_error;
		struct watchdog_ntp_schedule_snapshot schedule;
		int schedule_status;
		schedule_status = watchdog_read_schedule_snapshot(&schedule);
		if (schedule_status != 0) {
			if (previous_schedule_snapshot_error != schedule_status)
				logmessage("watchdog",
					   "cannot read scheduled-action NVRAM snapshot; deferring both actions (status=%d)",
					   schedule_status);
			previous_schedule_snapshot_error = schedule_status;
			return 0;
		}
		if (previous_schedule_snapshot_error != 0)
			logmessage("watchdog", "scheduled-action NVRAM snapshot recovered");
		previous_schedule_snapshot_error = 0;
		if (schedule.reboot_enabled && schedule.ntp_ready &&
		    strlen(schedule.reboot_schedule) == WATCHDOG_SCHEDULE_LENGTH &&
		    timecheck_reboot(schedule.reboot_schedule)) {
			logmessage("reboot scheduler", "[%s] The system is going down for reboot\\n", __FUNCTION__);
			sys_exit();
		}
		if (schedule.ss_enabled && schedule.ntp_ready &&
		    strlen(schedule.ss_schedule) == WATCHDOG_SCHEDULE_LENGTH &&
		    timecheck_reboot(schedule.ss_schedule)) {
			/*logmessage("reboot scheduler", "[%s] The system is going down for reboot\\n", __FUNCTION__);*/
			doSystem("/usr/bin/update_dlink.sh %s", "update");
			if (!(wd_pending_events & WD_PENDING_TERMINATE))
				sleep(70);
		}
	}
	return 0;
}

static int
watchdog_update_wireless_cache(int is_5g, int radio_item, int guest_item)
{
	const char *band = is_5g ? "5GHz" : "2.4GHz";
	int band_index = is_5g ? 1 : 0;
	const char *reload_key = is_5g ? "reload_svc_wl" : "reload_svc_rt";
	int enabled = 0, radio_on = 0, guest_on = 0;
	int radio_state = -1, guest_state = -1;
	int status, radio_status = 0, guest_status = 0, reset_errno;
	status = wireless_watchdog_schedule_snapshot_status(
		is_5g, &enabled, &radio_on, &guest_on,
		&radio_status, &guest_status);
	if (status == 0)
		status = radio_status;
	if (status == 0 && enabled && radio_on)
		status = guest_status;
	if (status == 0)
		status = watchdog_wireless_state_snapshot(0, radio_on, &radio_state);
	if (status == 0 && radio_on)
		status = watchdog_wireless_state_snapshot(0, guest_on, &guest_state);
	if (status != 0) {
		logmessage("watchdog",
			   "%s scheduler cache refresh deferred; preserving previous state (status=%d)",
			   band, status);
		return status;
	}
	errno = 0;
	status = nvram_set_int_temp(reload_key, 0);
	reset_errno = errno;
	if (status != 0) {
		int readback_status, persisted_marker = -1;

		readback_status = watchdog_nvram_read_int_status(
			reload_key, 0, &persisted_marker);
		if (watchdog_wireless_reload_marker_retry_pending_after_write(
			    status, readback_status, persisted_marker)) {
			watchdog_wireless_reload_reset_pending[band_index] = 1;
			logmessage("watchdog",
				   "%s scheduler reload marker could not be cleared; preserving previous state (write=%d errno=%d readback=%d marker=%d)",
				   band, status, reset_errno,
				   readback_status, persisted_marker);
			errno = reset_errno;
			return status;
		}
		logmessage("watchdog",
			   "%s scheduler reload marker clear confirmed after setter error; refreshing cached state (status=%d errno=%d)",
			   band, status, reset_errno);
		errno = 0;
	}
	/* This fresh cache snapshot supersedes any earlier pending invalidation. */
	watchdog_wireless_reload_reset_pending[band_index] = 0;
	svcStatus[radio_item] = radio_state;
	svcStatus[guest_item] = radio_on ? guest_state : -1;
	return 0;
}

static void
update_svc_status_wifi2(void)
{
	(void)watchdog_update_wireless_cache(0, RADIO2_ACTIVE, GUEST2_ACTIVE);
}

static void
update_svc_status_wifi5(void)
{
#if BOARD_HAS_5G_RADIO
	(void)watchdog_update_wireless_cache(1, RADIO5_ACTIVE, GUEST5_ACTIVE);
#endif
}

/* Sometimes, httpd becomes inaccessible, try to re-run it */
static void httpd_process_check(void)
{
	struct process_snapshot snapshot;
	enum process_presence presence;
	enum process_presence_start_action action;
	int scan_error, restart_status;
	int httpd_is_run, state_read_result, state_read_errno, state_status;
	char *httpd_started_value = NULL;

	presence = process_inventory_scan("httpd", &snapshot);
	scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	action = process_presence_start_action_for_state(presence);
	httpd_missing = process_presence_absence_streak_update(
		httpd_missing, presence);
	if (action == PROCESS_PRESENCE_START_ABORT) {
		logmessage("watchdog",
			   "skipping HTTPD recovery because process inventory is unknown (error=%d)",
			   scan_error ? scan_error : EIO);
		return;
	}
	httpd_is_run = (action == PROCESS_PRESENCE_START_NOTIFY);

	if (httpd_missing == 1)
		return;

	if (!httpd_is_run
#ifdef HTTPD_CHECK
	    || !httpd_check_v2()
#endif
	    ) {
		errno = 0;
		state_read_result = nvram_get_checked("httpd_started", &httpd_started_value);
		state_read_errno = errno;
		if (state_read_result != 0) {
			state_status = state_read_errno > 0 ? state_read_errno : EIO;
			logmessage("watchdog",
				   "cannot read HTTPD startup state; skipping recovery (status=%d)",
				   state_status);
			return;
		}
		if (!watchdog_httpd_recovery_enabled(0, httpd_started_value))
			return;

		printf("## restart httpd ##\n");
		httpd_missing = 0;
		restart_status = restart_httpd();
		if (restart_status != 0)
			logmessage("watchdog", "HTTPD recovery restart failed (status=%d)", restart_status);
	}
}

/* Sometimes, dnsmasq crashed, try to re-run it */
static void
dnsmasq_process_check(void)
{
	struct process_snapshot snapshot;
	enum process_presence presence;
	enum process_presence_start_action action;
	int scan_error, start_status;

	presence = process_inventory_scan("dnsmasq", &snapshot);
	scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	action = process_presence_start_action_for_state(presence);
	dnsmasq_missing = process_presence_absence_streak_update(
		dnsmasq_missing, presence);
	if (action == PROCESS_PRESENCE_START_ABORT) {
		logmessage("watchdog",
			   "skipping DNSMasq recovery because process inventory is unknown (error=%d)",
			   scan_error ? scan_error : EIO);
		return;
	}

	if (dnsmasq_missing >= PROCESS_PRESENCE_ABSENCE_CONFIRMATIONS) {
		dnsmasq_missing = 0;
		logmessage("watchdog", "dnsmasq is missing, start again!");
		start_status = start_dns_dhcpd(0);
		if (start_status != 0)
			logmessage("watchdog",
				   "DNSMasq recovery start failed (status=%d)",
				   start_status);
	}
}

int
ntpc_updated_main(int argc, char *argv[])
{
	char *offset;
	int ntpc_counter, next_counter, counter_status, ready_status;

	if (argc < 2)
		return -1;

	if (strcmp(argv[1], "step") != 0)
		return 0;

	offset = getenv("offset");
	if (!watchdog_ntp_step_has_offset(offset))
		return 0;

	counter_status = watchdog_nvram_read_int_status(
		"ntpc_counter", 0, &ntpc_counter);
	if (counter_status != 0) {
		logmessage("NTP Client",
			   "cannot read NTP step counter; refusing to overwrite it with a guessed value (status=%d)",
			   counter_status);
		return counter_status;
	}
	counter_status = watchdog_ntp_counter_advance(
		ntpc_counter, &next_counter);
	if (counter_status != 0) {
		logmessage("NTP Client",
			   "refusing invalid NTP step counter value (status=%d)",
			   counter_status);
		return counter_status;
	}
	counter_status = nvram_set_int_temp("ntpc_counter", next_counter);
	if (counter_status != 0)
		logmessage("NTP Client",
			   "cannot record NTP step counter (status=%d)",
			   counter_status);

#if defined (USE_RTC_HCTOSYS)
	/* update current system time to RTC chip */
	system("hwclock -w");
#endif
	logmessage("NTP Client", "System time changed, offset: %ss", offset);
	ready_status = service_wait_seconds(5);
	if (ready_status != 0) {
		ready_status = errno > 0 ? errno : EIO;
		logmessage("NTP Client",
			   "NTP readiness settle wait failed; leaving ntp_ready clear (status=%d)",
			   ready_status);
		return watchdog_ntp_step_publish_status(counter_status, ready_status);
	}
	ready_status = nvram_set_int("ntp_ready", 1);
	if (ready_status != 0)
		logmessage("NTP Client",
			   "cannot persist NTP readiness (status=%d)",
			   ready_status);

	return watchdog_ntp_step_publish_status(counter_status, ready_status);
}

int
ntpc_syncnow_main(int argc, char *argv[])
{
	return refresh_ntp();
}

static void
watchdog_on_sighup(void)
{
	setenv_tz();

	if (!is_ntpc_updated()) {
		ntpc_tries = 0;
		ntpc_timer = -1; // want call now
	}
}

static void
watchdog_on_wifi2_signal(void)
{
	update_svc_status_wifi2();
}

static void
watchdog_on_wifi5_signal(void)
{
	update_svc_status_wifi5();
}

static void
watchdog_on_timer(void)
{
	int is_ap_mode = 0, timezone_status, ap_mode_status;

	if (wd_pending_events & WD_PENDING_TERMINATE)
		return;
	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		is_ap_mode = rc_ap_mode_read_legacy_fallback(
			ap_mode_status, is_ap_mode);
		if (wd_ap_mode_read_error != ap_mode_status)
			logmessage("watchdog",
				   "cannot determine router/AP mode; using conservative AP behavior for this cycle (status=%d)",
				   ap_mode_status);
		wd_ap_mode_read_error = ap_mode_status;
	} else {
		if (wd_ap_mode_read_error != 0)
			logmessage("watchdog", "router/AP mode read recovered");
		wd_ap_mode_read_error = 0;
	}

	/* Retry readiness persistence even while WAN connectivity is down. */
	ntpc_ready_handler();

	/* check for time-dependent services */
	svc_timecheck();
	if (wd_pending_events & WD_PENDING_TERMINATE)
		return;

	/* http server check */
	httpd_process_check();
	if (wd_pending_events & WD_PENDING_TERMINATE)
		return;

	/* DNS/DHCP server check */
	if (!is_ap_mode)
		dnsmasq_process_check();
	if (wd_pending_events & WD_PENDING_TERMINATE)
		return;

	inet_handler(is_ap_mode);
	if (wd_pending_events & WD_PENDING_TERMINATE)
		return;

	/*
	 * The kernel offset is derived through localtime_r(). Refresh libc's TZ
	 * from checked NVRAM first, and never publish an offset based on stale
	 * inherited timezone state when the read or environment update fails.
	 */
	timezone_status = setenv_tz();
	timezone_status = rc_timezone_kernel_update_after_env(
		timezone_status, setkernel_tz);
	if (timezone_status != 0)
		logmessage("watchdog",
			   "cannot refresh kernel timezone; preserving previous offset (status=%d)",
			   timezone_status);
	if (wd_pending_events & WD_PENDING_TERMINATE)
		return;

	storage_save_time(10);
}

static void
catch_sig_watchdog(int sig)
{
	watchdog_record_signal(&wd_pending_events, sig);
}

static int
watchdog_start_probe_wait(unsigned int seconds)
{
	int status;

	if (service_wait_seconds(seconds) == 0)
		return 0;
	status = errno > 0 ? errno : EIO;
	errno = status;
	logmessage("watchdog", "watchdog startup probe wait failed (status=%d)",
		   status);
	errno = status;
	return status;
}


static int
watchdog_process_identity_read_failure(const struct process_identity *identity,
				       int saved_error, int *check_error)
{
	enum process_presence state;

	state = process_identity_validate("watchdog", identity);
	if (state == PROCESS_PRESENCE_ABSENT)
		return 0;
	*check_error = state == PROCESS_PRESENCE_UNKNOWN && errno > 0 ?
		errno : (saved_error > 0 ? saved_error : EIO);
	errno = *check_error;
	return -1;
}

/* A stable empty/overlong/non-watchdog argv0 cannot be the watchdog applet. */
static int
watchdog_process_identity_not_candidate(const struct process_identity *identity,
					int *check_error)
{
	enum process_presence state;

	state = process_identity_validate("watchdog", identity);
	if (state == PROCESS_PRESENCE_ABSENT ||
	    state == PROCESS_PRESENCE_RUNNING)
		return 0;
	*check_error = errno > 0 ? errno : EIO;
	errno = *check_error;
	return -1;
}

/*
 * Generic process inventory must retain BusyBox/legacy argv0 aliases. The
 * watchdog is security/reliability critical, so additionally bind a candidate
 * to its exact applet argv0 and the executable installed by the ROMFS link.
 */
static int
watchdog_process_identity_matches(const struct process_identity *identity,
				  int *check_error)
{
	char path[64], cmdline[4096], executable_path[512];
	char executable_path_final[512];
	char *argv0_end = NULL;
	int path_length, fd, read_error = 0;
	size_t used = 0;
	ssize_t count, exe_length, final_exe_length;
	unsigned int read_interruptions = 0;
	enum process_presence state;
	int argv0_match, executable_match;

	if (!identity || !check_error) {
		errno = EINVAL;
		return -1;
	}
	*check_error = 0;
	path_length = snprintf(path, sizeof(path), "/proc/%ld/cmdline",
			       (long)identity->pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		*check_error = ENAMETOOLONG;
		errno = *check_error;
		return -1;
	}

	fd = open(path, O_RDONLY);
	if (fd < 0)
		return watchdog_process_identity_read_failure(
			identity, errno > 0 ? errno : EIO, check_error);
	while (used < sizeof(cmdline) - 1) {
		count = read(fd, cmdline + used, sizeof(cmdline) - 1 - used);
		if (count > 0) {
			used += (size_t)count;
			rc_io_retry_progress(&read_interruptions);
			argv0_end = (char *)memchr(cmdline, '\0', used);
			if (argv0_end)
				break;
			continue;
		}
		if (count < 0 &&
		    rc_io_retry_on_eintr(errno, &read_interruptions))
			continue;
		if (count < 0)
			read_error = errno > 0 ? errno : EIO;
		break;
	}
	if (close(fd) != 0 && read_error == 0)
		read_error = errno > 0 ? errno : EIO;
	if (read_error != 0)
		return watchdog_process_identity_read_failure(
			identity, read_error, check_error);
	if (!argv0_end)
		return watchdog_process_identity_not_candidate(identity,
							       check_error);

	*argv0_end = '\0';
	argv0_match = watchdog_process_argv0_matches(cmdline);
	if (argv0_match < 0) {
		*check_error = errno > 0 ? errno : EINVAL;
		return -1;
	}
	if (!argv0_match)
		return watchdog_process_identity_not_candidate(identity,
							       check_error);

	path_length = snprintf(path, sizeof(path), "/proc/%ld/exe",
			       (long)identity->pid);
	if (path_length < 0 || path_length >= (int)sizeof(path)) {
		*check_error = ENAMETOOLONG;
		errno = *check_error;
		return -1;
	}
	errno = 0;
	exe_length = readlink(path, executable_path,
			      sizeof(executable_path) - 1);
	if (exe_length < 0)
		return watchdog_process_identity_read_failure(
			identity, errno > 0 ? errno : EIO, check_error);
	if ((size_t)exe_length >= sizeof(executable_path) - 1)
		return watchdog_process_identity_read_failure(
			identity, ENAMETOOLONG, check_error);
	executable_path[exe_length] = '\0';

	/* Revalidate PID/start-time/argv after both independent procfs reads. */
	state = process_identity_validate("watchdog", identity);
	if (state == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (state != PROCESS_PRESENCE_RUNNING) {
		*check_error = errno > 0 ? errno : EIO;
		errno = *check_error;
		return -1;
	}
	/*
	 * process_identity_validate() rechecks the PID generation and argv, but
	 * an execve can preserve both while changing /proc/PID/exe. Sample the
	 * executable link again after that validation so a same-PID exec cannot
	 * pair an old watchdog argv0 with a different executable image.
	 */
	errno = 0;
	final_exe_length = readlink(path, executable_path_final,
				   sizeof(executable_path_final) - 1);
	if (final_exe_length < 0)
		return watchdog_process_identity_read_failure(
			identity, errno > 0 ? errno : EIO, check_error);
	if ((size_t)final_exe_length >= sizeof(executable_path_final) - 1)
		return watchdog_process_identity_read_failure(
			identity, ENAMETOOLONG, check_error);
	executable_path_final[final_exe_length] = '\0';
	executable_match = watchdog_process_executable_path_samples_match(
		executable_path, executable_path_final);
	if (executable_match < 0) {
		*check_error = errno > 0 ? errno : EAGAIN;
		errno = *check_error;
		return -1;
	}
	if (!executable_match)
		return 0;

	/* Fence PID reuse that may have occurred during the second exe read. */
	state = process_identity_validate("watchdog", identity);
	if (state == PROCESS_PRESENCE_ABSENT)
		return 0;
	if (state != PROCESS_PRESENCE_RUNNING) {
		*check_error = errno > 0 ? errno : EIO;
		errno = *check_error;
		return -1;
	}
	return executable_match;
}

static enum process_presence
watchdog_process_scan(struct process_snapshot *snapshot, int *scan_error)
{
	enum process_presence presence;
	int saved_error = 0, check_error, match, found = 0;
	size_t i;

	if (!snapshot) {
		errno = EINVAL;
		if (scan_error)
			*scan_error = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	presence = process_inventory_scan("watchdog", snapshot);
	if (presence == PROCESS_PRESENCE_RUNNING) {
		if (snapshot->count == 0) {
			presence = PROCESS_PRESENCE_UNKNOWN;
			saved_error = EIO;
		} else {
			for (i = 0; i < snapshot->count; i++) {
				check_error = 0;
				match = watchdog_process_identity_matches(
					&snapshot->items[i], &check_error);
				if (match > 0) {
					found = 1;
					break;
				}
				if (match < 0 && saved_error == 0)
					saved_error = check_error > 0 ?
						check_error : EIO;
			}
			if (found)
				presence = PROCESS_PRESENCE_RUNNING;
			else if (saved_error != 0)
				presence = PROCESS_PRESENCE_UNKNOWN;
			else
				presence = PROCESS_PRESENCE_ABSENT;
		}
	} else if (presence != PROCESS_PRESENCE_ABSENT &&
		   presence != PROCESS_PRESENCE_UNKNOWN) {
		presence = PROCESS_PRESENCE_UNKNOWN;
		saved_error = EIO;
	} else if (presence == PROCESS_PRESENCE_UNKNOWN) {
		saved_error = snapshot->error > 0 ? snapshot->error : EIO;
	}
	snapshot->state = presence;
	snapshot->error = presence == PROCESS_PRESENCE_UNKNOWN ?
		(saved_error > 0 ? saved_error : EIO) : 0;
	if (scan_error)
		*scan_error = snapshot->error;
	if (presence == PROCESS_PRESENCE_UNKNOWN)
		errno = snapshot->error;
	else
		errno = 0;
	return presence;
}

/*
 * Process presence precedes watchdog initialization: daemon() exposes the
 * executable before the singleton lock, PID file and timer are committed.
 * Treat only a start-time-bound PID file plus the exact executable identity
 * as readiness; a visible but unpublished child must remain in the retry path.
 */
static enum process_presence
watchdog_process_ready_scan(int *scan_error)
{
	struct process_identity identity;
	enum process_presence state, identity_state;
	int check_error = 0;
	int match;
	int saved_error = 0;

	if (scan_error)
		*scan_error = 0;

	state = process_pidfile_read_identity(
		WD_PID_FILE, "watchdog", &identity);
	if (state == PROCESS_PRESENCE_ABSENT) {
		errno = 0;
		return PROCESS_PRESENCE_ABSENT;
	}
	if (state != PROCESS_PRESENCE_RUNNING) {
		saved_error = (state == PROCESS_PRESENCE_UNKNOWN && errno > 0) ?
			errno : EIO;
		goto unknown;
	}

	match = watchdog_process_identity_matches(&identity, &check_error);
	if (process_presence_start_pidfile_ready(state, match)) {
		errno = 0;
		return PROCESS_PRESENCE_RUNNING;
	}
	if (match == 0) {
		/* Distinguish an exited generation from a live, wrong executable. */
		identity_state = process_identity_validate("watchdog", &identity);
		if (identity_state == PROCESS_PRESENCE_ABSENT) {
			errno = 0;
			return PROCESS_PRESENCE_ABSENT;
		}
		saved_error = (identity_state == PROCESS_PRESENCE_UNKNOWN &&
			       errno > 0) ? errno : EAGAIN;
	} else {
		saved_error = check_error > 0 ? check_error :
			(errno > 0 ? errno : EIO);
	}

unknown:
	if (saved_error <= 0)
		saved_error = EIO;
	if (scan_error)
		*scan_error = saved_error;
	errno = saved_error;
	return PROCESS_PRESENCE_UNKNOWN;
}

/* Signal only processes that pass the same executable/argv0 identity gate. */
static int
watchdog_process_signal_instances(int signal_number, int *signalled,
				  int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;
	int saved_error = 0, check_error, match;
	size_t i;

	if (!signalled || (signal_number != SIGTERM && signal_number != SIGKILL)) {
		errno = EINVAL;
		if (scan_error)
			*scan_error = EINVAL;
		return -1;
	}
	*signalled = 0;
	presence = watchdog_process_scan(&snapshot, &saved_error);
	if (presence == PROCESS_PRESENCE_UNKNOWN) {
		process_snapshot_release(&snapshot);
		if (scan_error)
			*scan_error = saved_error;
		errno = saved_error > 0 ? saved_error : EIO;
		return -1;
	}
	if (presence == PROCESS_PRESENCE_ABSENT) {
		process_snapshot_release(&snapshot);
		if (scan_error)
			*scan_error = 0;
		return 0;
	}

	for (i = 0; i < snapshot.count; i++) {
		check_error = 0;
		match = watchdog_process_identity_matches(&snapshot.items[i],
							  &check_error);
		if (match == 0)
			continue;
		if (match < 0) {
			if (saved_error == 0)
				saved_error = check_error > 0 ? check_error : EIO;
			continue;
		}
		/*
		 * watchdog_process_identity_matches() has just re-read /proc/PID/exe
		 * around PID/argv validation. Do not add another stat/argv-only check
		 * here: it cannot verify the executable and widens the interval between
		 * the final executable sample and kill(2). Keep signalling adjacent to
		 * the complete executable-aware identity check.
		 */
		if (kill(snapshot.items[i].pid, signal_number) != 0) {
			if (errno != ESRCH && saved_error == 0)
				saved_error = errno > 0 ? errno : EIO;
		} else {
			*signalled = 1;
		}
	}
	process_snapshot_release(&snapshot);
	if (scan_error)
		*scan_error = saved_error;
	if (saved_error != 0) {
		errno = saved_error;
		return -1;
	}
	return 0;
}

static int
watchdog_start_rollback_stop(void *context)
{
	int scan_error = 0, signalled = 0, status;
	struct process_snapshot snapshot;
	enum process_presence presence;

	if (!context || strcmp((const char *)context, "watchdog") != 0) {
		errno = EINVAL;
		return EINVAL;
	}
	status = watchdog_process_signal_instances(SIGTERM, &signalled,
						    &scan_error);
	if (status != 0 || !signalled)
		return status;
	if (service_wait_seconds(3) != 0) {
		errno = errno > 0 ? errno : EIO;
		return -1;
	}
	status = watchdog_process_signal_instances(SIGKILL, &signalled,
						    &scan_error);
	if (status != 0 || !signalled)
		return status;
	if (service_wait_seconds(1) != 0) {
		errno = errno > 0 ? errno : EIO;
		return -1;
	}
	presence = watchdog_process_scan(&snapshot, &scan_error);
	process_snapshot_release(&snapshot);
	if (presence == PROCESS_PRESENCE_ABSENT)
		return 0;
	errno = presence == PROCESS_PRESENCE_UNKNOWN ?
		(scan_error > 0 ? scan_error : EIO) : EBUSY;
	return -1;
}

static enum process_presence
watchdog_start_rollback_scan(void *context, int *scan_error)
{
	struct process_snapshot snapshot;
	enum process_presence presence;

	if (!context || strcmp((const char *)context, "watchdog") != 0) {
		if (scan_error)
			*scan_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	presence = watchdog_process_scan(&snapshot, scan_error);
	process_snapshot_release(&snapshot);
	return presence;
}

static int
watchdog_start_rollback_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
watchdog_rollback_failed_start(int start_status, int start_errno,
			       const char *operation)
{
	int stop_status = 0;
	int scan_error = 0;
	int saved_errno;
	int result;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	if (start_status == 0)
		start_status = -1;
	if (start_errno <= 0)
		start_errno = start_status > 0 ? start_status : EIO;
result = detached_daemon_start_rollback_with_grace_ops(
		start_status, start_errno, watchdog_start_rollback_stop,
		watchdog_start_rollback_scan, watchdog_start_rollback_wait,
		(void *)"watchdog", PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS,
		3U, &stop_status, &final_state, &scan_error);
	saved_errno = errno;
	if (final_state == PROCESS_PRESENCE_ABSENT && stop_status == 0) {
		logmessage("watchdog",
			   "startup rollback after %s confirmed watchdog absent",
			   operation);
	} else {
		logmessage("watchdog",
			   "startup rollback after %s incomplete (primary_status=%d, stop_status=%d, process_state=%d, scan_error=%d)",
			   operation, start_status, stop_status, final_state, scan_error);
	}
	errno = saved_errno;
	return result;
}
int
start_watchdog(void)
{
	struct process_snapshot snapshot;
	enum process_presence presence;
	enum process_presence_start_action action;
	int scan_error, launch_status, launch_errno, wait_status, wait_errno, attempt;
	int already_running;

	presence = watchdog_process_scan(&snapshot, &scan_error);
	scan_error = snapshot.error;
	process_snapshot_release(&snapshot);
	action = process_presence_start_action_for_state(presence);
	if (action == PROCESS_PRESENCE_START_ABORT) {
		scan_error = scan_error > 0 ? scan_error : EIO;
		logmessage("watchdog",
			   "refusing watchdog start because process inventory is unknown (error=%d)",
			   scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	already_running = (action == PROCESS_PRESENCE_START_NOTIFY);
	launch_status = 0;

	if (!already_running) {
		/*
		 * watchdog_main() daemonizes before its PID file is published. A
		 * successful launcher exit is not a readiness postcondition.
		 */
		errno = 0;
		launch_status = eval("/sbin/watchdog");
		launch_errno = errno;
		if (launch_status != 0) {
			launch_errno = rc_service_eval_failure_errno(launch_status, launch_errno);
			logmessage("watchdog", "watchdog launcher failed (status=%d)",
				   launch_status);
			return watchdog_rollback_failed_start(
				launch_errno, launch_errno, "launcher");
		}
	}

	/*
	 * Existing and newly spawned instances use the same readiness gate.
	 * Do not report success just because /proc saw a child that has not
	 * acquired the singleton lock or published its PID.
	 */
	wait_status = watchdog_start_probe_wait(
		PROCESS_PRESENCE_START_INITIAL_WAIT_SECONDS);
	if (wait_status != 0) {
		wait_errno = errno > 0 ? errno : wait_status;
		if (already_running) {
			logmessage("watchdog",
				   "existing watchdog readiness wait failed (status=%d)",
				   wait_status);
			rc_service_lifecycle_restore_errno(wait_errno);
			return -1;
		}
		return watchdog_rollback_failed_start(
			wait_status, wait_errno, "initial readiness wait");
	}

	for (attempt = 0; attempt < PROCESS_PRESENCE_START_PROBE_ATTEMPTS; attempt++) {
		presence = watchdog_process_ready_scan(&scan_error);
		if (process_presence_start_postcondition(launch_status, presence) == 0)
			return 0;
		if (presence == PROCESS_PRESENCE_UNKNOWN) {
			scan_error = scan_error > 0 ? scan_error : EIO;
			logmessage("watchdog",
				   "cannot verify watchdog PID-file readiness (errno=%d)",
				   scan_error);
			if (already_running) {
				rc_service_lifecycle_restore_errno(scan_error);
				return -1;
			}
			return watchdog_rollback_failed_start(
				-1, scan_error, "process inventory");
		}
		if (presence != PROCESS_PRESENCE_ABSENT) {
			if (already_running) {
				logmessage("watchdog",
					   "existing watchdog readiness state is invalid");
				rc_service_lifecycle_restore_errno(EIO);
				return -1;
			}
			return watchdog_rollback_failed_start(
				-1, EIO, "invalid process inventory state");
		}
		if (attempt + 1 < PROCESS_PRESENCE_START_PROBE_ATTEMPTS) {
			wait_status = watchdog_start_probe_wait(
				PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS);
			if (wait_status != 0) {
				wait_errno = errno > 0 ? errno : wait_status;
				if (already_running) {
					logmessage("watchdog",
						   "existing watchdog readiness retry wait failed (status=%d)",
						   wait_status);
					rc_service_lifecycle_restore_errno(wait_errno);
					return -1;
				}
				return watchdog_rollback_failed_start(
					wait_status, wait_errno, "retry readiness wait");
			}
		}
	}

	if (already_running) {
		logmessage("watchdog",
			   "existing watchdog daemon did not publish a valid PID identity");
		rc_service_lifecycle_restore_errno(ETIMEDOUT);
		return -1;
	}
	logmessage("watchdog", "watchdog daemon did not remain ready after launch");
	return watchdog_rollback_failed_start(
		-1, ETIMEDOUT, "readiness timeout");
}
int
notify_watchdog_time(void)
{
	int signal_status, signal_errno;
	int start_status = 0, start_errno = 0;
	int operation_error;

	errno = 0;
	signal_status = process_pidfile_signal(WD_PID_FILE, "watchdog", SIGHUP);
	signal_errno = errno;
	if (signal_status != 0 &&
	    (signal_errno == ENOENT || signal_errno == ESRCH)) {
		errno = 0;
		start_status = start_watchdog();
		start_errno = errno;
		if (start_status != 0)
			logmessage("watchdog", "cannot recover time-refresh notification by starting daemon (status=%d, errno=%d)",
				   start_status, start_errno ? start_errno : EIO);
	} else if (signal_status != 0) {
		logmessage("watchdog", "cannot signal time refresh (status=%d, errno=%d)",
			   signal_status, signal_errno ? signal_errno : EIO);
	}

	operation_error = watchdog_time_notification_error(
		signal_status, signal_errno, start_status, start_errno);
	return operation_error;
}

int
notify_watchdog_wifi(int is_5ghz)
{
	int signal_number, signal_status, signal_errno;
	int start_status = 0, start_errno = 0;
	int retry_status = 0, retry_errno = 0;
	int operation_error;

	if (is_5ghz != 0 && is_5ghz != 1) {
		errno = EINVAL;
		return EINVAL;
	}
	signal_number = watchdog_wifi_signal_number(is_5ghz);
	if (signal_number == 0) {
		errno = EINVAL;
		return EINVAL;
	}

	/* First try the current PID-file identity; never signal by PID alone. */
	errno = 0;
	signal_status = process_pidfile_signal(WD_PID_FILE, "watchdog",
						signal_number);
	signal_errno = errno;
	if (signal_status != 0 &&
	    (signal_errno == ENOENT || signal_errno == ESRCH)) {
		/*
		 * A stale PID-file record is not a notification target. Re-establish
		 * the daemon through its normal inventory/readiness gate, then retry
		 * the same band event against the new published PID/start-time pair.
		 */
		errno = 0;
		start_status = start_watchdog();
		start_errno = errno;
		if (start_status == 0) {
			errno = 0;
			retry_status = process_pidfile_signal(
				WD_PID_FILE, "watchdog", signal_number);
			retry_errno = errno;
		}
	}

	operation_error = watchdog_wifi_notification_error(
		signal_status, signal_errno, start_status, start_errno,
		retry_status, retry_errno);
	if (operation_error != 0) {
		logmessage("watchdog",
			   "cannot ensure %s Wi-Fi update notification (signal=%d errno=%d start=%d start_errno=%d retry=%d retry_errno=%d status=%d)",
			   is_5ghz ? "5 GHz" : "2.4 GHz", signal_status,
			   signal_errno, start_status, start_errno,
			   retry_status, retry_errno, operation_error);
		errno = operation_error;
		return operation_error;
	}
	errno = 0;
	return 0;
}

int
watchdog_main(int argc, char *argv[])
{
	int saved_errno = 0;
	sig_atomic_t events;
	sigset_t managed_signals, original_mask, dispatch_mask;
	struct sigaction sa;

	(void)argc;
	(void)argv;

	sigemptyset(&managed_signals);
	sigaddset(&managed_signals, SIGALRM);
	sigaddset(&managed_signals, SIGHUP);
	sigaddset(&managed_signals, SIGUSR1);
	sigaddset(&managed_signals, SIGUSR2);
	sigaddset(&managed_signals, SIGTERM);

	/* Block managed signals before installing handlers or publishing state. */
	if (sigprocmask(SIG_BLOCK, &managed_signals, &original_mask) < 0) {
		saved_errno = errno;
		errno = saved_errno;
		perror("sigprocmask");
		return saved_errno;
	}

	wd_pending_events = 0;

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = catch_sig_watchdog;
	sa.sa_mask = managed_signals;
	if (sigaction(SIGHUP, &sa, NULL) < 0 ||
	    sigaction(SIGUSR1, &sa, NULL) < 0 ||
	    sigaction(SIGUSR2, &sa, NULL) < 0 ||
	    sigaction(SIGTERM, &sa, NULL) < 0 ||
	    sigaction(SIGALRM, &sa, NULL) < 0) {
		saved_errno = errno;
		(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = saved_errno;
		perror("sigaction");
		return saved_errno;
	}

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = SIG_IGN;
	sigemptyset(&sa.sa_mask);
	if (sigaction(SIGPIPE, &sa, NULL) < 0) {
		saved_errno = errno;
		(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = saved_errno;
		perror("sigaction");
		return saved_errno;
	}

	/* Preserve unrelated inherited mask bits while making watchdog signals live. */
	dispatch_mask = original_mask;
	sigdelset(&dispatch_mask, SIGALRM);
	sigdelset(&dispatch_mask, SIGHUP);
	sigdelset(&dispatch_mask, SIGUSR1);
	sigdelset(&dispatch_mask, SIGUSR2);
	sigdelset(&dispatch_mask, SIGTERM);

	if (daemon(0, 0) < 0) {
		saved_errno = errno;
		(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = saved_errno;
		perror("daemon");
		return saved_errno;
	}

	/*
	 * start_watchdog() checks process inventory before launch, but that is
	 * only a snapshot: concurrent rc callers can both observe ABSENT. Acquire
	 * a kernel-held lock before publishing the PID and keep its descriptor
	 * open for the daemon's complete lifetime.
	 */
	saved_errno = watchdog_instance_lock_acquire(
		WD_LOCK_FILE, &watchdog_instance_lock_fd);
	if (saved_errno != 0) {
		if (saved_errno == EWOULDBLOCK || saved_errno == EAGAIN)
			logmessage("watchdog",
				   "another instance owns singleton lock %s; exiting",
				   WD_LOCK_FILE);
		else
			logmessage("watchdog",
				   "cannot acquire singleton lock %s (status=%d)",
				   WD_LOCK_FILE, saved_errno);
		errno = saved_errno;
		return saved_errno;
	}

	/* never invoke oom killer */
	oom_score_adjust(getpid(), OOM_SCORE_ADJ_MIN);

	/* Arm the monitor before publishing its PID-file readiness authority. */
	if (wd_alarmtimer(WD_NORMAL_PERIOD, 0) < 0) {
		saved_errno = errno;
		goto watchdog_cleanup;
	}

	/* Publish PID + start_time only after all startup prerequisites succeed. */
	if (process_pidfile_write(WD_PID_FILE, "watchdog") < 0) {
		saved_errno = errno;
		goto watchdog_cleanup;
	}

	/*
	 * Signals wake this loop but never perform watchdog work themselves.
	 * The blocked snapshot plus sigsuspend closes the check/wait race.
	 */
	while (1) {
		events = watchdog_take_pending_events(&wd_pending_events);
		if (events & WD_PENDING_TERMINATE)
			break;

		if (events == 0) {
			if (sigsuspend(&dispatch_mask) < 0 && errno != EINTR) {
				saved_errno = errno;
				break;
			}
			continue;
		}

		/* Work runs in ordinary context; handlers may only queue more events. */
		if (sigprocmask(SIG_SETMASK, &dispatch_mask, NULL) < 0) {
			saved_errno = errno;
			break;
		}

		/* Apply control updates before a timer poll in the same batch. */
		if (watchdog_should_dispatch_pending_event(
			    &wd_pending_events, events, WD_PENDING_TIME_REFRESH))
			watchdog_on_sighup();
		if (watchdog_should_dispatch_pending_event(
			    &wd_pending_events, events, WD_PENDING_WIFI2_STATE))
			watchdog_on_wifi2_signal();
		if (watchdog_should_dispatch_pending_event(
			    &wd_pending_events, events, WD_PENDING_WIFI5_STATE))
			watchdog_on_wifi5_signal();
		if (watchdog_should_dispatch_pending_event(
			    &wd_pending_events, events, WD_PENDING_TIMER))
			watchdog_on_timer();

		if (sigprocmask(SIG_BLOCK, &managed_signals, NULL) < 0) {
			saved_errno = errno;
			break;
		}
	}

watchdog_cleanup:
	(void)wd_alarmtimer(0, 0);
	/*
	 * Keep the last identity record. Unlinking by pathname can delete a
	 * replacement watchdog's freshly published record after a fast restart;
	 * stale PID/start_time pairs are rejected by process_pidfile_signal().
	 */
	if (sigprocmask(SIG_SETMASK, &original_mask, NULL) < 0 && saved_errno == 0)
		saved_errno = errno;

	if (saved_errno != 0) {
		errno = saved_errno;
		perror("watchdog");
		return saved_errno;
	}

	return 0;
}