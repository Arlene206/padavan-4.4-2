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
#include <signal.h>
#include <errno.h>
#include <unistd.h>
#include <string.h>
#include <syslog.h>
#include <sys/types.h>
#include <sys/time.h>
#include <time.h>

#if defined (USE_USB_SUPPORT)
#include <usb_info.h>
#include <disk_initial.h>
#endif
#include <gpioutils.h>

#include "rc.h"
#include "service_start_status.h"
#include "detect_link_instance_lock_policy.h"
#include "rc_led_nvram_policy.h"
#include "usb_modem_wan_policy.h"
#include "switch.h"
#include "switch_status_policy.h"
#include "detect_link_signal_policy.h"
#include "detect_link_nvram_policy.h"
#include "wan_ifname_policy.h"
#include "detect_link_notification_policy.h"
#include "detect_link_dhcp_renew_policy.h"
#include "detect_link_modem_reconnect_policy.h"
#include "wan_ipv4_connectivity_policy.h"
#include "process_presence_start_policy.h"
#include "service_daemon_wait_policy.h"
#include "detached_daemon_start_policy.h"
#include "service_wait_policy.h"
#include <process_inventory.h>
#include <process_pidfile.h>
#include "gpio_pins.h"

#define DL_POLL_INTERVAL	2 /* every 2 seconds  */
#define DL_START_READY_ATTEMPTS	8U
#define DL_PID_FILE		"/var/run/detect_link.pid"
#define DL_LOCK_FILE		"/tmp/detect_link.lock"

static unsigned long dl_counter_total = 0;
static unsigned long dl_counter_wan_down = 0;
static unsigned long dl_counter_dhcpc_renew = 0;
static unsigned long dl_counter_modem_check = 0;
static unsigned int dl_dhcpc_renew_retries = 0;
#if defined (USE_USB_SUPPORT)
static unsigned int dl_modem_reconnect_retries = 0;
#endif

/* Signal handlers only publish pending events; the main loop owns all work. */
static volatile sig_atomic_t dl_pending_events = 0;
/* Retain the singleton lock until process exit; flock is kernel-released. */
static int dl_instance_lock_fd = -1;

static int dl_wan_status_known = 0;
/* SIGHUP LED refreshes may consume WAN state only after a current PHY sample. */
static int dl_wan_link_sample_valid = 0;
static int dl_status_wan = 0;
static int dl_status_wan_old = -1;
static int dl_status_wan_nvram_old = -1;
static int dl_status_wan_nvram_error = 0;
static int dl_post_wan_script_pending = 0;
static int dl_post_wan_pending_status = 0;
static int dl_post_wan_dispatch_error = 0;
static int dl_status_lan = 0;
static int dl_status_lan_old = 0;
static int dl_status_wisp = 0;
static int dl_status_wisp_old = 0;
#if defined (USE_USB_SUPPORT)
static int dl_status_usb = 0;
static int dl_status_usb_old = 0;
#endif
static int dl_is_ap_mode = 0;
static int dl_wan_ipv4_status_error = 0;
static int dl_led_nvram_wan_error = 0;
static int dl_led_nvram_lan_error = 0;
static int dl_led_nvram_usb_error = 0;

static int
dl_wan_ipv4_led_snapshot(int only_broadband_wan, int link_up, int *led_state)
{
	int gateway_available = 0, address_available = 0;
	int gateway_status = 0, address_status = 0;

	if (!led_state)
		return EINVAL;
	if (!link_up)
		return wan_ipv4_led_state_status(
			0, 0, 0, 0, 0, led_state);

	gateway_status = get_wan_gateway_available_status(
		&gateway_available);
	if (gateway_status == 0 && gateway_available)
		address_status = get_wan_ip4_available_status(
			only_broadband_wan, &address_available);

	return wan_ipv4_led_state_status(
		link_up, gateway_status, gateway_available,
		address_status, address_available, led_state);
}


static void
dl_note_wan_ipv4_status(int status, int link_up)
{
	if (status != 0) {
		if (dl_wan_ipv4_status_error != status)
			logmessage("detect_link",
				   "cannot verify WAN LED inputs (status=%d); retaining previous LED state",
				   status);
		dl_wan_ipv4_status_error = status;
	} else if (dl_wan_ipv4_status_error != 0) {
		logmessage("detect_link", "WAN LED inputs recovered (%s)",
			   link_up ? "link up" : "link down");
		dl_wan_ipv4_status_error = 0;
	}
}


static int
dl_read_led_mode(const char *key, int *mode, int *last_error)
{
	char *value = NULL;
	int get_result, saved_errno, status;

	if (!key || !mode || !last_error) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	get_result = nvram_get_checked(key, &value);
	saved_errno = errno;
	status = rc_led_nvram_read_int_status(
		get_result, saved_errno, value, mode);
	if (status != 0) {
		if (*last_error != status)
			logmessage("detect_link",
				   "cannot read %s LED selector; retaining previous LED state (status=%d)",
				   key, status);
		*last_error = status;
		errno = status;
	} else if (*last_error != 0) {
		logmessage("detect_link", "%s LED selector read recovered", key);
		*last_error = 0;
	}

	return status;
}


static void
dl_apply_wan_ipv4_led(int only_broadband_wan, int link_up)
{
	int led_state = 0;
	int status;

	status = dl_wan_ipv4_led_snapshot(
		only_broadband_wan, link_up, &led_state);
	dl_note_wan_ipv4_status(status, link_up);
	if (status == 0)
		LED_CONTROL(LED_WAN, led_state ? LED_ON : LED_OFF);
}


static void
dl_refresh_nonwisp_wan_led(int wan_link)
{
	int is_modem_wan = 0;
	int modem_identity_status, link_up, led_state = 0;
	int status;

	modem_identity_status = get_usb_modem_wan_status(
		0, &is_modem_wan);
	if (modem_identity_status != 0) {
		dl_note_wan_ipv4_status(modem_identity_status, wan_link);
		return;
	}

	link_up = is_modem_wan ? 1 : wan_link;
	status = dl_wan_ipv4_led_snapshot(
		is_modem_wan ? 0 : 1, link_up, &led_state);
	dl_note_wan_ipv4_status(status, link_up);
	if (status == 0)
		LED_CONTROL(LED_WAN, led_state ? LED_ON : LED_OFF);
}


static int
dl_alarmtimer(unsigned long sec)
{
	struct itimerval itv;
	int call_status, saved_errno, status;

	itv.it_value.tv_sec  = sec;
	itv.it_value.tv_usec = 0;
	itv.it_interval = itv.it_value;
	errno = 0;
	call_status = setitimer(ITIMER_REAL, &itv, NULL);
	saved_errno = errno;
	status = detect_link_alarm_timer_status(call_status, saved_errno);
	if (status != 0)
		errno = status;
	return status;
}

static int
dl_reset_state(void)
{
	int ap_mode, status;
	int previous_ap_mode = dl_is_ap_mode;

	/* Never collapse an AP/router NVRAM read error into router mode. */
	ap_mode = dl_is_ap_mode;
	status = get_ap_mode_status(&ap_mode);
	status = detect_link_apply_ap_mode_read(status, ap_mode,
						&dl_is_ap_mode);
	if (status != 0)
		return status;
	if (previous_ap_mode != dl_is_ap_mode)
		dl_wan_link_sample_valid = 0;

	dl_counter_total = 0;
	dl_counter_wan_down = 0;
	dl_counter_dhcpc_renew = 0;
	dl_counter_modem_check = 0;
	dl_dhcpc_renew_retries = 0;
#if defined (USE_USB_SUPPORT)
	dl_modem_reconnect_retries = 0;
#endif

	dl_status_wisp = 0;
	dl_status_wisp_old = 0;
	return 0;
}

static int
dl_write_wan_nvram_status(void *context, int status)
{
	(void)context;
	return nvram_set_int_temp("link_wan", status);
}


static void
dl_publish_wan_nvram_status(void)
{
	int status;

	status = detect_link_publish_wan_status(
		dl_status_wan, &dl_status_wan_nvram_old,
		dl_write_wan_nvram_status, NULL);
	if (status != 0) {
		if (dl_status_wan_nvram_error != status)
			logmessage("detect_link",
				   "cannot publish WAN link state to NVRAM (status=%d)",
				   status);
		dl_status_wan_nvram_error = status;
	} else {
		if (dl_status_wan_nvram_error != 0)
			logmessage("detect_link",
				   "WAN link state NVRAM publication recovered");
		dl_status_wan_nvram_error = 0;
	}
}


static void
dl_dispatch_post_wan_script_if_pending(void)
{
	const char *script_postw = SCRIPT_POST_WAN;
	char ifname_value[16], wan_ifname[16], wan_addr[16];
	int script_exists = 0, status, dispatch_result, dispatch_errno;

	if (!dl_post_wan_script_pending)
		return;

	/* An inspection error is not proof that the optional hook is absent. */
	status = check_if_file_exist_status(script_postw, &script_exists);
	if (status < 0)
		status = errno > 0 ? errno : EIO;
	if (status != 0) {
		status = detect_link_post_wan_script_completion_status(
			status, &dl_post_wan_script_pending);
		if (dl_post_wan_dispatch_error != status)
			logmessage("detect_link",
				   "cannot inspect post-WAN hook before dispatch (status=%d)",
				   status);
		dl_post_wan_dispatch_error = status;
		return;
	}
	if (!script_exists) {
		if (dl_post_wan_dispatch_error != 0)
			logmessage("detect_link",
				   "post-WAN hook inspection recovered; no hook is configured");
		dl_post_wan_dispatch_error = 0;
		(void)detect_link_post_wan_script_completion_status(
			0, &dl_post_wan_script_pending);
		return;
	}

	status = get_wan_unit_value_copy_status(
		0, "ifname", ifname_value, sizeof(ifname_value));
	if (status == 0)
		status = wan_ifname_snapshot_status(
			0, ifname_value, wan_ifname, sizeof(wan_ifname));
	if (status == 0)
		status = get_wan_unit_value_copy_status(
			0, "ipaddr", wan_addr, sizeof(wan_addr));
	if (status != 0) {
		status = detect_link_post_wan_script_completion_status(
			status, &dl_post_wan_script_pending);
		if (dl_post_wan_dispatch_error != status)
			logmessage("detect_link",
				   "cannot dispatch post-WAN hook: checked interface/address snapshot failed (status=%d)",
				   status);
		dl_post_wan_dispatch_error = status;
		return;
	}

	if (!is_valid_ipv4(wan_addr))
		snprintf(wan_addr, sizeof(wan_addr), "0.0.0.0");

	/* wan_ifname and wan_addr are now shell-safe argument tokens. */
	dispatch_result = doSystem("%s %s %s %s", script_postw,
				   dl_post_wan_pending_status ? "up" : "down",
				   wan_ifname, wan_addr);
	/* A negative system() result is unconfirmed; any returned wait consumes it. */
	dispatch_errno = dispatch_result < 0 ?
		(errno > 0 ? errno : EIO) : 0;
	status = detect_link_post_wan_script_dispatch_status(
		dispatch_result, dispatch_errno, &dl_post_wan_script_pending);
	if (status != 0) {
		if (dl_post_wan_dispatch_error != status)
			logmessage("detect_link",
				   "cannot start post-WAN hook (status=%d)", status);
		dl_post_wan_dispatch_error = status;
		return;
	}

	if (dl_post_wan_dispatch_error != 0)
		logmessage("detect_link", "post-WAN hook dispatch recovered");
	dl_post_wan_dispatch_error = 0;
}

static void
dl_handle_link_wan(void)
{
	int front_led_x;
	int wisp_status, is_wisp_active = 0;
	int previous_wan_status = dl_status_wan_old;

	dl_publish_wan_nvram_status();

	if (detect_link_wan_status_refresh_required(
		    dl_status_wan_old, dl_status_wan, dl_status_wan_nvram_old,
		    dl_led_nvram_wan_error, dl_led_nvram_lan_error)) {
		dl_status_wan_old = dl_status_wan;
#if defined (USE_USB_SUPPORT)
		dl_modem_reconnect_retries = 0;
#endif
		

		if (dl_read_led_mode("front_led_wan", &front_led_x,
				     &dl_led_nvram_wan_error) == 0) {
			if (front_led_x == 1) {
				LED_CONTROL(LED_WAN, (dl_status_wan) ? LED_ON : LED_OFF);
			} else if (front_led_x == 2) {
				wisp_status = get_wan_wisp_active_status(
					&is_wisp_active, NULL);
				if (wisp_status != 0)
					dl_note_wan_ipv4_status(wisp_status, dl_status_wan);
				else if (!is_wisp_active)
					dl_refresh_nonwisp_wan_led(dl_status_wan);
			}
		}

		if (dl_read_led_mode("front_led_lan", &front_led_x,
				     &dl_led_nvram_lan_error) == 0) {
			if (front_led_x == 1)
				LED_CONTROL(LED_LAN, (dl_status_wan) ? LED_ON : LED_OFF);
			else if (front_led_x == 3)
				LED_CONTROL(LED_LAN, (dl_status_lan || dl_status_wan) ? LED_ON : LED_OFF);
		}

		if (dl_status_wan) {
			dl_counter_modem_check = 0;
			dl_dhcpc_renew_retries = 0;
			
			if (dl_counter_total > 5) {
				/* link missing some time (> 10s) */
				if ((dl_counter_total - dl_counter_wan_down) > 5)
					dl_counter_dhcpc_renew = (dl_counter_total + DETECT_LINK_DHCP_RENEW_RETRY_TICKS); // 4s after link up
				
				dl_counter_modem_check = (dl_counter_total + 10); // 20s after link up
			}
		} else {
			dl_counter_wan_down = dl_counter_total;
			dl_counter_dhcpc_renew = 0;
			dl_dhcpc_renew_retries = 0;
			dl_counter_modem_check = 0;
			
			if (dl_counter_total > 5) {
				dl_counter_modem_check = (dl_counter_total + 10); // 20s after link down
			}
		}
		
		if (detect_link_wan_notification_required(
			    previous_wan_status, dl_status_wan, dl_counter_total)) {
			logmessage("detect_link", "WAN port link %s!", (dl_status_wan) ? "restored" : "down detected");
			dl_post_wan_script_pending = 1;
			dl_post_wan_pending_status = dl_status_wan;
		}
	}

	dl_dispatch_post_wan_script_if_pending();

	if ((dl_counter_dhcpc_renew > 0) && (dl_counter_total >= dl_counter_dhcpc_renew)) {
		int renew_status, retry_status;

		renew_status = dl_status_wan ? notify_on_wan_ether_link_restored() : 0;
		retry_status = detect_link_dhcp_renew_retry_status(
			renew_status, &dl_dhcpc_renew_retries,
			dl_counter_total, &dl_counter_dhcpc_renew);
		if (retry_status > 0) {
			logmessage("detect_link",
				   "WAN DHCP renewal signal failed (status=%d); retry %u/%u in %u seconds",
				   renew_status, dl_dhcpc_renew_retries,
				   (unsigned int)DETECT_LINK_DHCP_RENEW_MAX_RETRIES,
				   (unsigned int)(DL_POLL_INTERVAL * DETECT_LINK_DHCP_RENEW_RETRY_TICKS));
		} else if (retry_status < 0) {
			logmessage("detect_link",
				   "WAN DHCP renewal signal failed after %u attempts (status=%d); giving up",
				   (unsigned int)(DETECT_LINK_DHCP_RENEW_MAX_RETRIES + 1),
				   renew_status);
		}
	}

#if defined (USE_USB_SUPPORT)
	if ((dl_counter_modem_check > 0) && (dl_counter_total >= dl_counter_modem_check)) {
		int modem_status, retry_status;

		modem_status = notify_modem_on_wan_ether_link_changed(dl_status_wan);
		retry_status = detect_link_modem_reconnect_retry_status(
			modem_status, &dl_modem_reconnect_retries,
			dl_counter_total, &dl_counter_modem_check);
		if (retry_status > 0) {
			logmessage("detect_link",
				   "USB modem WAN reconnect notification failed (status=%d); retry %u/%u in %u seconds",
				   modem_status, dl_modem_reconnect_retries,
				   (unsigned int)DETECT_LINK_MODEM_RECONNECT_MAX_RETRIES,
				   (unsigned int)(DL_POLL_INTERVAL * DETECT_LINK_MODEM_RECONNECT_RETRY_TICKS));
		} else if (retry_status < 0) {
			logmessage("detect_link",
				   "USB modem WAN reconnect notification failed after %u attempts (status=%d); giving up",
				   (unsigned int)(DETECT_LINK_MODEM_RECONNECT_MAX_RETRIES + 1),
				   modem_status);
		}
	}
#endif
}

static void
dl_handle_link_lan(int wan_sample_valid)
{
	int front_led_lan;

	if (dl_status_lan_old != dl_status_lan ||
	    dl_led_nvram_lan_error != 0) {
		if (dl_read_led_mode("front_led_lan", &front_led_lan,
				     &dl_led_nvram_lan_error) != 0) {
			dl_status_lan_old = dl_status_lan;
			return;
		}
		/*
		 * Mode 3 combines LAN and WAN. Keep the old handled LAN snapshot
		 * while WAN is unknown so the composite LED is retried on recovery.
		 */
		if (!detect_link_lan_led_refresh_allowed(front_led_lan,
							wan_sample_valid))
			return;

		dl_status_lan_old = dl_status_lan;
		if (front_led_lan == 2)
			LED_CONTROL(LED_LAN, (dl_status_lan) ? LED_ON : LED_OFF);
		else if (front_led_lan == 3)
			LED_CONTROL(LED_LAN, (dl_status_lan || dl_status_wan) ? LED_ON : LED_OFF);
	}
}

static void
dl_handle_link_wisp(void)
{
	int front_led_wan;

	if (dl_status_wisp_old != dl_status_wisp ||
	    dl_wan_ipv4_status_error != 0 ||
	    dl_led_nvram_wan_error != 0) {
		dl_status_wisp_old = dl_status_wisp;

		if (dl_read_led_mode("front_led_wan", &front_led_wan,
				     &dl_led_nvram_wan_error) == 0 &&
		    front_led_wan == 2)
			dl_apply_wan_ipv4_led(1, dl_status_wisp);
	}
}

#if defined (USE_USB_SUPPORT)
static void
dl_handle_link_usb(int force_update)
{
	int front_led_usb, usb_status;

	if (dl_read_led_mode("front_led_usb", &front_led_usb,
			     &dl_led_nvram_usb_error) != 0)
		return;

	switch (front_led_usb)
	{
	case 2:
		usb_status = has_usb_devices();
		break;
	case 1:
		usb_status = is_usb_storage_mounted();
		break;
	case 0:
		usb_status = 0;
		break;
	default:
		return;
	}

	/* An unreadable inventory is UNKNOWN; keep the last successful LED state. */
	if (usb_status >= 0)
		dl_status_usb = usb_status;

	if (dl_status_usb_old != dl_status_usb || force_update) {
		dl_status_usb_old = dl_status_usb;

		LED_CONTROL(LED_USB2, (dl_status_usb & 0x2) ? LED_ON : LED_OFF);
		LED_CONTROL(LED_USB, (dl_status_usb & 0x1) ? LED_ON : LED_OFF);
	}
}
#endif

static void
dl_on_timer(void)
{
	static int dl_initialized = 0;
	static int dl_refresh_pending = 0;
	int is_ap_mode = dl_is_ap_mode;
	unsigned int is_link_changed;
	int link_changed_result;
	int wisp_active = 0, wisp_link = 0, wisp_status;
	int wan_link_result = 0;
	int wan_link_sample_attempted = 0;
	int wan_link_sample_actions_allowed;
	int front_led_wan;

	dl_counter_total++;

	is_link_changed = 0;
	link_changed_result = phy_status_port_link_changed(&is_link_changed);
	if (switch_status_link_refresh_required(dl_initialized,
	                                       dl_refresh_pending ||
	                                       !dl_wan_link_sample_valid,
	                                       link_changed_result,
	                                       is_link_changed)) {
		int phy_link;
		int lan_link_result;

		wan_link_sample_attempted = 1;
		wan_link_result = get_wan_ether_link_direct(is_ap_mode);
		dl_wan_status_known = detect_link_wan_sample_known(
			dl_wan_status_known, wan_link_result);
		if (wan_link_result >= 0)
			dl_status_wan = wan_link_result;

		phy_link = 0;
		lan_link_result = phy_status_port_link_lan_all(&phy_link);
		if (lan_link_result == 0)
			dl_status_lan = phy_link;

		if (is_ap_mode && wan_link_result >= 0)
			dl_status_lan |= dl_status_wan;

		dl_refresh_pending = switch_status_link_refresh_failed(
			link_changed_result, wan_link_result, lan_link_result);
		if (!dl_initialized)
			dl_initialized = 1;
	}

	wan_link_sample_actions_allowed = detect_link_wan_sample_actions_allowed(
		dl_wan_status_known, wan_link_sample_attempted, wan_link_result);
	dl_wan_link_sample_valid = wan_link_sample_actions_allowed;

	if (!is_ap_mode) {
		if (wan_link_sample_actions_allowed)
			dl_handle_link_wan();
		else
			dl_dispatch_post_wan_script_if_pending();

		wisp_status = get_wan_wisp_active_status(
			&wisp_active, &wisp_link);
		if (wisp_status == 0) {
			dl_status_wisp = wisp_link;
			if (wisp_active)
				dl_handle_link_wisp();
			else if ((dl_wan_ipv4_status_error != 0 ||
				  dl_led_nvram_wan_error != 0) &&
				 dl_read_led_mode("front_led_wan", &front_led_wan,
						  &dl_led_nvram_wan_error) == 0 &&
				 front_led_wan == 2 && wan_link_sample_actions_allowed)
				dl_refresh_nonwisp_wan_led(dl_status_wan);
		} else if (dl_read_led_mode("front_led_wan", &front_led_wan,
					    &dl_led_nvram_wan_error) == 0 &&
			   front_led_wan == 2) {
			dl_note_wan_ipv4_status(wisp_status, dl_status_wan);
		}
	}

	dl_handle_link_lan(wan_link_sample_actions_allowed);
#if defined (USE_USB_SUPPORT)
	dl_handle_link_usb(0);
#endif
}

static void
dl_set_usb_led_trigger(const char *trigger_name)
{
	int status = gpio_led_trig_set(LED_USB, trigger_name);

	if (status != 0)
		logmessage("detect_link",
			   "USB LED trigger update failed (%s, status=%d)",
			   trigger_name, status);
}

static void
dl_update_leds(void)
{
	int front_led_x, dl_state = 0, wan_led_known = 1;
	int modem_identity_status, is_modem_wan = 0;
	int wisp_status, is_wisp_active = 0, wisp_link = 0;
	int ipv4_status;

	LED_CONTROL(LED_PWR, LED_ON);
	LED_CONTROL(LED_WIFI, LED_ON);
	LED_CONTROL(LED_SW2G, LED_ON);
	LED_CONTROL(LED_SW5G, LED_ON);

	wan_led_known = (dl_read_led_mode("front_led_wan", &front_led_x,
					  &dl_led_nvram_wan_error) == 0);
	if (wan_led_known && !dl_is_ap_mode) {
		if (front_led_x == 1) {
			if (dl_wan_link_sample_valid)
				dl_state = dl_status_wan;
			else
				wan_led_known = 0;
		} else if (front_led_x == 2) {
			wisp_status = get_wan_wisp_active_status(
				&is_wisp_active, &wisp_link);
			if (wisp_status != 0) {
				dl_note_wan_ipv4_status(wisp_status, dl_status_wan);
				wan_led_known = 0;
			} else {
				dl_status_wisp = wisp_link;
				if (is_wisp_active) {
					ipv4_status = dl_wan_ipv4_led_snapshot(
						1, dl_status_wisp, &dl_state);
					dl_note_wan_ipv4_status(
						ipv4_status, dl_status_wisp);
					if (ipv4_status != 0)
						wan_led_known = 0;
				} else {
					modem_identity_status =
						get_usb_modem_wan_status(0, &is_modem_wan);
					if (modem_identity_status != 0) {
						dl_note_wan_ipv4_status(
							modem_identity_status, dl_status_wan);
						wan_led_known = 0;
					} else if (!is_modem_wan && !dl_wan_link_sample_valid) {
						wan_led_known = 0;
					} else {
						ipv4_status = dl_wan_ipv4_led_snapshot(
							is_modem_wan ? 0 : 1,
							is_modem_wan ? 1 : dl_status_wan,
							&dl_state);
						dl_note_wan_ipv4_status(
							ipv4_status,
							is_modem_wan ? 1 : dl_status_wan);
						if (ipv4_status != 0)
							wan_led_known = 0;
					}
				}
			}
		} else if (front_led_x == 3) {
			dl_state = get_internet_state_cached();
		}
	} else if (wan_led_known) {
		if (front_led_x == 1) {
			if (dl_wan_link_sample_valid)
				dl_state = dl_status_wan;
			else
				wan_led_known = 0;
		} else if (front_led_x == 3)
			dl_state = get_internet_state_cached();
	}
	if (wan_led_known)
		LED_CONTROL(LED_WAN, (dl_state) ? LED_ON : LED_OFF);

	if (dl_read_led_mode("front_led_lan", &front_led_x,
			     &dl_led_nvram_lan_error) == 0 &&
	    detect_link_lan_led_refresh_allowed(
		    front_led_x, dl_wan_link_sample_valid)) {
		dl_state = 0;
		if (front_led_x == 1)
			dl_state = dl_status_wan;
		else if (front_led_x == 2)
			dl_state = dl_status_lan;
		else if (front_led_x == 3)
			dl_state = (dl_status_wan | dl_status_lan);
		LED_CONTROL(LED_LAN, (dl_state) ? LED_ON : LED_OFF);
	}

#if defined (USE_USB_SUPPORT)
	if (dl_read_led_mode("front_led_usb", &front_led_x,
			     &dl_led_nvram_usb_error) == 0) {
		if (front_led_x == 3 && !(search_gpio_led() & LED_USB2)) {
			LED_CONTROL(LED_USB, LED_OFF);
			dl_set_usb_led_trigger("usb-host");
		} else {
			dl_set_usb_led_trigger("none");
			dl_handle_link_usb(1);
		}
	}
#endif

	LED_CONTROL(LED_ROUTER, (dl_is_ap_mode) ? LED_OFF : LED_ON);
}

static void
catch_sig_detect_link(int sig)
{
	detect_link_record_signal(&dl_pending_events, sig);
}

int
stop_detect_link(void)
{
	char *services[] = { "detect_link", NULL };
	const char *pidfiles[] = { DL_PID_FILE, NULL };

	return kill_services_with_pidfiles(services, pidfiles, "detect_link", 0, 3, 1);
}

static int
detect_link_pidfile_presence(void *context, const char *daemon)
{
	struct process_identity identity;

	(void)context;
	return process_pidfile_read_identity(DL_PID_FILE, daemon, &identity);
}

static int
detect_link_wait_sleep_us(void *context, unsigned int microseconds)
{
	(void)context;
	return service_wait_microseconds(microseconds);
}

/*
 * _eval() waits for the launcher, but detect_link daemonizes before publishing
 * its PID file and completing startup. Require a validated PID-file identity
 * to remain present across the bounded settling interval before reporting ready.
 */
static int
detect_link_wait_for_ready(void)
{
	static const struct service_daemon_wait_ops wait_ops = {
		detect_link_pidfile_presence,
		detect_link_wait_sleep_us
	};

	if (service_daemon_wait_for_stable_presence("detect_link",
						    DL_START_READY_ATTEMPTS,
						    &wait_ops, NULL) == 0) {
		errno = 0;
		return 0;
	}
	if (errno <= 0)
		errno = EIO;
	return errno;
}

static enum process_presence
detect_link_start_rollback_scan(void *context, int *scan_error)
{
	enum process_presence presence;

	if (!context || strcmp((const char *)context, "detect_link") != 0) {
		if (scan_error)
			*scan_error = EINVAL;
		errno = EINVAL;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	errno = 0;
	presence = detect_link_pidfile_presence(NULL, "detect_link");
	if (scan_error)
		*scan_error = presence == PROCESS_PRESENCE_UNKNOWN ?
			(errno > 0 ? errno : EIO) : 0;
	return presence;
}

static int
detect_link_start_rollback_stop(void *context)
{
	if (!context || strcmp((const char *)context, "detect_link") != 0) {
		errno = EINVAL;
		return EINVAL;
	}
	return stop_detect_link();
}

static int
detect_link_start_rollback_wait(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static int
detect_link_start_failure_recover(int start_status, int start_errno, const char *phase)
{
	int stop_status = 0;
	int scan_error = 0;
	int saved_errno;
	int result;
	enum process_presence final_state = PROCESS_PRESENCE_UNKNOWN;

	result = detached_daemon_start_rollback_with_grace_ops(
		start_status, start_errno,
		detect_link_start_rollback_stop, detect_link_start_rollback_scan, detect_link_start_rollback_wait,
		(void *)"detect_link", PROCESS_PRESENCE_START_RETRY_WAIT_SECONDS,
		3U, &stop_status, &final_state, &scan_error);
	saved_errno = errno;
	if (final_state == PROCESS_PRESENCE_ABSENT && stop_status == 0) {
		logmessage("detect_link",
			   "%s rollback confirmed daemon absent", phase);
	} else {
		logmessage("detect_link",
			   "%s rollback incomplete (primary_status=%d, stop_status=%d, process_state=%d, scan_error=%d)",
			   phase, start_status, stop_status, final_state, scan_error);
	}
	errno = saved_errno;
	return rc_service_eval_failure_errno(result, saved_errno);
}

int
start_detect_link(void)
{
	int status;
	int start_errno;

	errno = 0;
	status = eval("/sbin/detect_link");
	if (status != 0) {
		/* A positive status is the child's exit code, not an errno. */
		start_errno = errno > 0 ? errno : EIO;
		return detect_link_start_failure_recover(status, start_errno,
						 "launcher");
	}
	status = detect_link_wait_for_ready();
	if (status != 0) {
		start_errno = errno > 0 ? errno : status;
		return detect_link_start_failure_recover(status, start_errno,
						 "readiness");
	}
	return 0;
}


static int
dl_pidfile_signal(void *context, int signal_number)
{
	(void)context;
	return process_pidfile_signal(DL_PID_FILE, "detect_link", signal_number);
}

static int
dl_wait_for_pidfile_ready(void *context)
{
	(void)context;
	return detect_link_wait_for_ready();
}

static int
dl_signal_with_readiness_retry(int signal_number)
{
	return detect_link_signal_with_readiness_retry(
		signal_number, dl_pidfile_signal, dl_wait_for_pidfile_ready, NULL);
}

int
notify_reset_detect_link(void)
{
    struct process_snapshot snapshot;
    enum process_presence presence;
    enum process_presence_start_action action;
    int scan_error, status, saved_errno;

    presence = process_inventory_scan("detect_link", &snapshot);
    scan_error = snapshot.error;
    process_snapshot_release(&snapshot);
    action = process_presence_start_action_for_state(presence);

    if (action == PROCESS_PRESENCE_START_ABORT) {
        status = scan_error ? scan_error : EIO;
        saved_errno = 0;
        logmessage("detect_link",
                   "skipping start/notification because process inventory is unknown (error=%d)",
                   status);
    } else if (action == PROCESS_PRESENCE_START_NEW) {
        errno = 0;
        status = start_detect_link();
        saved_errno = errno;
    } else if (action == PROCESS_PRESENCE_START_NOTIFY) {
        errno = 0;
        status = dl_signal_with_readiness_retry(SIGUSR1);
        saved_errno = errno;
    } else {
        status = EIO;
        saved_errno = 0;
    }

    status = detect_link_notification_status(status, saved_errno);
    if (status != 0)
        logmessage("detect_link",
                   "monitor reset start/notification failed (action=%d, status=%d)",
                   action, status);
    return status;
}

int
notify_leds_detect_link(void)
{
	return dl_signal_with_readiness_retry(SIGHUP);
}

static int
dl_refresh_front_led(void *context)
{
	(void)context;
	return notify_leds_detect_link();
}

static int
dl_update_ether_leds(void *context)
{
	(void)context;
	return update_ether_leds();
}

int
show_hide_front_leds(int is_show)
{
	int status;

	status = nvram_set_int_temp("led_front_t", (is_show) ? 1 : 0);
	status = detect_link_led_publish_status(
		status, dl_refresh_front_led, NULL);
	if (status != 0)
		logmessage("detect_link",
			   "cannot publish front LED visibility (status=%d)",
			   status);
	return status;
}

int
show_hide_ether_leds(int is_show)
{
	int status;

	status = nvram_set_int_temp("led_ether_t", (is_show) ? 1 : 0);
	status = detect_link_led_publish_status(
		status, dl_update_ether_leds, NULL);
	if (status != 0)
		logmessage("detect_link",
			   "cannot update Ethernet LED visibility (status=%d)",
			   status);
	return status;
}

int
detect_link_main(int argc, char *argv[])
{
	pid_t pid;
	int saved_errno, reset_status, timer_status, lock_status;
	sig_atomic_t events;
	sigset_t managed_signals, original_mask, wait_mask;
	struct sigaction sa;

	(void)argc;
	(void)argv;

	sigemptyset(&managed_signals);
	sigaddset(&managed_signals, SIGALRM);
	sigaddset(&managed_signals, SIGHUP);
	sigaddset(&managed_signals, SIGUSR1);
	sigaddset(&managed_signals, SIGTERM);

	/*
	 * Keep monitor signals blocked while the main loop snapshots and
	 * dispatches events. sigsuspend() atomically opens the wait window.
	 */
	if (sigprocmask(SIG_BLOCK, &managed_signals, &original_mask) < 0) {
		perror("sigprocmask");
		return errno;
	}

	dl_pending_events = 0;

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = catch_sig_detect_link;
	sa.sa_mask = managed_signals;
	if (sigaction(SIGHUP, &sa, NULL) < 0 ||
	    sigaction(SIGUSR1, &sa, NULL) < 0 ||
	    sigaction(SIGALRM, &sa, NULL) < 0 ||
	    sigaction(SIGTERM, &sa, NULL) < 0) {
		saved_errno = errno;
		(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = saved_errno;
		perror("sigaction");
		return saved_errno;
	}

	memset(&sa, 0, sizeof(sa));
	sa.sa_handler = SIG_IGN;
	sigemptyset(&sa.sa_mask);
	if (sigaction(SIGPIPE, &sa, NULL) < 0 ||
	    sigaction(SIGUSR2, &sa, NULL) < 0) {
		saved_errno = errno;
		(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = saved_errno;
		perror("sigaction");
		return saved_errno;
	}

	wait_mask = original_mask;
	sigdelset(&wait_mask, SIGALRM);
	sigdelset(&wait_mask, SIGHUP);
	sigdelset(&wait_mask, SIGUSR1);
	sigdelset(&wait_mask, SIGTERM);

	if (daemon(0, 0) < 0) {
		saved_errno = errno;
		(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = saved_errno;
		perror("daemon");
		exit(saved_errno);
	}

	/*
	 * Process inventory is a snapshot, not a mutex. Concurrent LAN/WAN
	 * callbacks may both observe this monitor as absent and launch daemons.
	 * Serialize after daemonization and before topology initialization or
	 * PID-file publication; the descriptor stays open for the monitor lifetime.
	 */
	lock_status = detect_link_instance_lock_acquire(
		DL_LOCK_FILE, &dl_instance_lock_fd);
	if (lock_status != 0) {
		if (lock_status == EWOULDBLOCK || lock_status == EAGAIN) {
			logmessage("detect_link",
				   "another link monitor owns singleton lock %s",
				   DL_LOCK_FILE);
			(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
			return 0;
		}
		logmessage("detect_link",
			   "cannot acquire link monitor lock %s (status=%d)",
			   DL_LOCK_FILE, lock_status);
		(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = lock_status;
		perror("detect_link instance lock");
		return lock_status;
	}

	pid = getpid();

	/* never invoke oom killer */
	oom_score_adjust(pid, OOM_SCORE_ADJ_MIN);

	/*
	 * The PID file is the daemon-readiness marker. Do not publish it until
	 * topology initialization and the periodic timer have both succeeded.
	 * Managed signals remain blocked, so a timer expiration during publication
	 * is safely queued for the first sigsuspend() wait.
	 */
	reset_status = dl_reset_state();
	if (reset_status != 0) {
		(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = reset_status;
		perror("detect_link startup AP/router mode");
		return reset_status;
	}

	timer_status = dl_alarmtimer(DL_POLL_INTERVAL);
	if (timer_status != 0) {
		logmessage("detect_link",
			   "cannot arm periodic link-monitor timer (status=%d); stopping daemon",
			   timer_status);
		(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = timer_status;
		perror("detect_link startup timer");
		return timer_status;
	}

	/* Publish PID + start_time only after all readiness prerequisites pass. */
	if (process_pidfile_write(DL_PID_FILE, "detect_link") < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		timer_status = dl_alarmtimer(0);
		if (timer_status != 0)
			logmessage("detect_link",
				   "cannot disarm timer after PID-file publication failure (status=%d)",
				   timer_status);
		(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
		errno = saved_errno;
		perror("detect_link pid file");
		return saved_errno;
	}

	while (1) {
		/*
		 * Signals queued during dispatch remain pending while blocked.
		 * sigsuspend() both opens the signal window and waits atomically.
		 */
		if (sigsuspend(&wait_mask) < 0 && errno != EINTR) {
			saved_errno = errno;
			timer_status = dl_alarmtimer(0);
			if (timer_status != 0)
				logmessage("detect_link",
					   "cannot disarm link-monitor timer during fatal wait cleanup (status=%d)",
					   timer_status);
			if (remove(DL_PID_FILE) != 0 && errno != ENOENT)
				logmessage("detect_link", "cannot remove pid file (errno=%d)", errno);
			(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
			errno = saved_errno;
			perror("sigsuspend");
			return saved_errno;
		}

		events = detect_link_take_pending_events(&dl_pending_events);

		/* Stop wins over refresh and timer work. */
		if (events & DL_PENDING_TERMINATE) {
			timer_status = dl_alarmtimer(0);
			if (timer_status != 0)
				logmessage("detect_link",
					   "cannot disarm link-monitor timer during shutdown (status=%d)",
					   timer_status);
			if (remove(DL_PID_FILE) != 0 && errno != ENOENT)
				logmessage("detect_link", "cannot remove pid file (errno=%d)", errno);
			(void)sigprocmask(SIG_SETMASK, &original_mask, NULL);
			return 0;
		}

		/* Re-read topology before applying a queued poll to old state. */
		if (events & DL_PENDING_RESET) {
			reset_status = dl_reset_state();
			if (reset_status != 0)
				logmessage("detect_link",
					   "AP/router mode refresh failed; retaining last-known-good topology (status=%d)",
					   reset_status);
		}

		if (events & DL_PENDING_TIMER)
			dl_on_timer();

		/* Refresh LEDs from the latest cached link state. */
		if (events & DL_PENDING_LED_REFRESH)
			dl_update_leds();
	}

	return 0;
}
