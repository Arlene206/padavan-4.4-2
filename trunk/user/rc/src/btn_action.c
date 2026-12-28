#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <net/if.h>

#include "rc.h"
#include "factory_reset_policy.h"
#include "wan_button_toggle_policy.h"
#include "gpio_pins.h"
#include <gpioutils.h>

static void
ez_action_toggle_wifi2(void)
{

	int status;

	status = manual_toggle_radio_rt(-1);
	if (status < 0)
		logmessage("gpio_btn",
			   "2.4GHz radio toggle failed (status=%d)", status);

}

static void
ez_action_toggle_wifi5(void)
{

#if BOARD_HAS_5G_RADIO
	int status;

	status = manual_toggle_radio_wl(-1);
	if (status < 0)
		logmessage("gpio_btn",
			   "5GHz radio toggle failed (status=%d)", status);
#endif

}

static void
ez_action_change_wifi2(void)
{

	int status;

	status = manual_change_radio_rt(-1);
	if (status < 0)
		logmessage("gpio_btn",
			   "2.4GHz radio setting toggle failed (status=%d)", status);

}

static void
ez_action_change_wifi5(void)
{

#if BOARD_HAS_5G_RADIO
	int status;

	status = manual_change_radio_wl(-1);
	if (status < 0)
		logmessage("gpio_btn",
			   "5GHz radio setting toggle failed (status=%d)", status);
#endif

}

static void
ez_action_change_guest_wifi2(void)
{

	int status;

	status = manual_change_guest_rt(-1);
	if (status < 0)
		logmessage("gpio_btn",
			   "2.4GHz guest AP toggle failed (status=%d)", status);

}

static void
ez_action_change_guest_wifi5(void)
{

#if BOARD_HAS_5G_RADIO
	int status;

	status = manual_change_guest_wl(-1);
	if (status < 0)
		logmessage("gpio_btn",
			   "5GHz guest AP toggle failed (status=%d)", status);
#endif

}

static void
ez_action_log_failure(const char *action, int status)
{
	if (status != 0)
		logmessage("gpio_btn", "Button action %s failed (status=%d)",
			   action, status);
}

static void
ez_action_usb_saferemoval(int port)
{
#if defined (USE_USB_SUPPORT)
	char ez_name[24];
	int status;

	strcpy(ez_name, "safe-removal USB");
#if (BOARD_NUM_USB_PORTS > 1)
	if (port == 1)
		strcat(ez_name, " #1");
	else if (port == 2)
		strcat(ez_name, " #2");
#else
	port = 0;
#endif
	logmessage("gpio_btn", "Perform ez-button %s...", ez_name);

	status = safe_remove_usb_device(port, NULL);
	ez_action_log_failure("USB safe removal", status);
#endif
}

static int
ez_action_router_mode_allowed(const char *action)
{
	int is_ap_mode = 0, allowed = 0;
	int status;

	status = get_ap_mode_status(&is_ap_mode);
	status = wan_button_router_action_status(status, is_ap_mode, &allowed);
	if (status != 0) {
		logmessage("gpio_btn",
			   "cannot determine router/AP mode; skipping WAN button action %s (status=%d)",
			   action, status);
		return 0;
	}
	return allowed;
}

static void
ez_action_wan_down(void)
{
	int status;

	if (!ez_action_router_mode_allowed("WAN disconnect"))
		return;

	logmessage("gpio_btn", "Perform ez-button %s...", "WAN disconnect");

	status = stop_wan();
	ez_action_log_failure("WAN disconnect", status);
}

static void
ez_action_wan_reconnect(void)
{
	int status;

	if (!ez_action_router_mode_allowed("WAN reconnect"))
		return;

	logmessage("gpio_btn", "Perform ez-button %s...", "WAN reconnect");

	status = full_restart_wan();
	ez_action_log_failure("WAN reconnect", status);
}

static void
ez_action_wan_toggle(void)
{
	char wan_ifname[IFNAMSIZ];
	int interface_flags = -1;
	int ifname_read_status;
	int probe_status = 0;
	int should_disconnect;
	int status;

	if (!ez_action_router_mode_allowed("WAN toggle"))
		return;

	/*
	 * An empty MAN interface is a valid missing-optional-interface state,
	 * not an NVRAM read error. Use the checked getter so a backend failure
	 * cannot be mistaken for "WAN down" and trigger a reconnect.
	 */
	ifname_read_status = get_wan_unit_value_copy_status(
		0, "ifname", wan_ifname, sizeof(wan_ifname));
	if (ifname_read_status == 0 && wan_ifname[0]) {
		errno = 0;
		interface_flags = get_interface_flags(wan_ifname);
		probe_status = interface_flags < 0 ?
			(errno ? errno : EIO) : 0;
	}

	status = wan_button_toggle_decide_checked_interface(
		ifname_read_status, wan_ifname, probe_status,
		interface_flags >= 0 && (interface_flags & IFF_UP),
		&should_disconnect);
	if (status != 0) {
		errno = status;
		logmessage("gpio_btn",
			   "WAN interface state probe failed; button toggle skipped (status=%d)",
			   status);
		return;
	}

	if (should_disconnect) {
		logmessage("gpio_btn", "Perform ez-button %s...", "WAN disconnect");
		status = stop_wan();
		ez_action_log_failure("WAN disconnect", status);
	} else {
		logmessage("gpio_btn", "Perform ez-button %s...", "WAN reconnect");
		status = full_restart_wan();
		ez_action_log_failure("WAN reconnect", status);
	}
}

static void
ez_action_shutdown(void)
{
	int status;

	logmessage("gpio_btn", "Perform ez-button %s...", "shutdown");

	status = sys_stop();
	ez_action_log_failure("shutdown", status);
}

static void
ez_action_user_script(int script_param)
{
	const char *ez_script = "/etc/storage/ez_buttons_script.sh";
	int script_exists = 0;
	int status;

	status = check_if_file_exist_status(ez_script, &script_exists);
	if (status != 0) {
		ez_action_log_failure("user button script inspection", status);
		return;
	}
	if (!script_exists)
		return;

	logmessage("gpio_btn", "Execute %s %d", ez_script, script_param);

	status = doSystem("%s %d", ez_script, script_param);
	ez_action_log_failure("user button script", status);
}

static void
ez_action_led_toggle(void)
{
	int is_show = (nvram_get_int("led_front_t")) ? 0 : 1;

	show_hide_front_leds(is_show);
}

void
btn_event_short(int btn_id)
{
	int ez_action = 0;
	int ez_param = 1;

	if (btn_id == BTN_FN1) {
		ez_action = nvram_get_int("fn1_action_short");
		ez_param = 3;
	} else if (btn_id == BTN_FN2) {
		ez_action = nvram_get_int("fn2_action_short");
		ez_param = 5;
	} else if (btn_id == BTN_WPS) {
		ez_action = nvram_get_int("ez_action_short");
	} else {
		return;
	}

	if (LED_PWR & search_gpio_led())
	{
		gpio_led_set(LED_PWR, get_state_led_pwr());
		if (ez_action != 10) {
			usleep(90000);
			LED_CONTROL(LED_PWR, LED_ON);
		}
	}

	switch (ez_action)
	{
	case 1: // WiFi radio ON/OFF trigger
		ez_action_toggle_wifi2();
		ez_action_toggle_wifi5();
		break;
	case 2: // WiFi 2.4GHz force Enable/Disable trigger
		ez_action_change_wifi2();
		break;
	case 3: // WiFi 5GHz force Enable/Disable trigger
		ez_action_change_wifi5();
		break;
	case 4: // WiFi 2.4 & 5GHz force Enable/Disable trigger
		ez_action_change_wifi2();
		ez_action_change_wifi5();
		break;
	case 5: // Safe removal all USB
		ez_action_usb_saferemoval(0);
		break;
	case 6: // WAN down
		ez_action_wan_down();
		break;
	case 7: // WAN reconnect
		ez_action_wan_reconnect();
		break;
	case 8: // WAN up/down toggle
		ez_action_wan_toggle();
		break;
	case 9: // Run user script
		ez_action_user_script(ez_param);
		break;
	case 10: // Front LED toggle
		ez_action_led_toggle();
		break;
	case 11: // WiFi AP Guest 2.4GHz Enable/Disable trigger
		ez_action_change_guest_wifi2();
		break;
	case 12: // WiFi AP Guest 5GHz Enable/Disable trigger
		ez_action_change_guest_wifi5();
		break;
	case 13: // WiFi AP Guest 2.4 & 5GHz Enable/Disable trigger
		ez_action_change_guest_wifi2();
		ez_action_change_guest_wifi5();
		break;
#if (BOARD_NUM_USB_PORTS > 1)
	case 21: // Safe removal USB #1
		ez_action_usb_saferemoval(1);
		break;
	case 22: // Safe removal USB #2
		ez_action_usb_saferemoval(2);
		break;
#endif
	}
}

void
btn_event_long(int btn_id)
{
	int ez_action = 0;
	int ez_param = 2;

	if (btn_id == BTN_FN1) {
		ez_action = nvram_get_int("fn1_action_long");
		ez_param = 4;
	} else if (btn_id == BTN_FN2) {
		ez_action = nvram_get_int("fn2_action_long");
		ez_param = 6;
	} else if (btn_id == BTN_WPS) {
		ez_action = nvram_get_int("ez_action_long");
	}

	if (LED_PWR & search_gpio_led())
	{
		if (ez_action == 7 || ez_action == 8)
			LED_CONTROL(LED_PWR, LED_OFF);
		else if (ez_action != 11)
			LED_CONTROL(LED_PWR, LED_ON);
	}

	switch (ez_action)
	{
	case 1: // WiFi 2.4GHz force Enable/Disable trigger
		ez_action_change_wifi2();
		break;
	case 2: // WiFi 5GHz force Enable/Disable trigger
		ez_action_change_wifi5();
		break;
	case 3: // WiFi 2.4 & 5GHz force Enable/Disable trigger
		ez_action_change_wifi2();
		ez_action_change_wifi5();
		break;
	case 4: // Safe removal all USB
		ez_action_usb_saferemoval(0);
		break;
	case 5: // WAN down
		ez_action_wan_down();
		break;
	case 6: // WAN reconnect
		ez_action_wan_reconnect();
		break;
	case 7: // Router reboot
		sys_exit();
		break;
	case 8: // Router shutdown
		ez_action_shutdown();
		break;
	case 9: // WAN up/down toggle
		ez_action_wan_toggle();
		break;
	case 10: // Run user script
		ez_action_user_script(ez_param);
		break;
	case 11: // Front LED toggle
		ez_action_led_toggle();
		break;
	case 12: // WiFi AP Guest 2.4GHz Enable/Disable trigger
		ez_action_change_guest_wifi2();
		break;
	case 13: // WiFi AP Guest 5GHz Enable/Disable trigger
		ez_action_change_guest_wifi5();
		break;
	case 14: // WiFi AP Guest 2.4 & 5GHz Enable/Disable trigger
		ez_action_change_guest_wifi2();
		ez_action_change_guest_wifi5();
		break;
	case 15: // Reset settings
		btn_reset_action();
		break;
#if (BOARD_NUM_USB_PORTS > 1)
	case 21: // Safe removal USB #1
		ez_action_usb_saferemoval(1);
		break;
	case 22: // Safe removal USB #2
		ez_action_usb_saferemoval(2);
		break;
#endif
	}
}

static void
btn_reset_restore_rstats(void)
{
	int start_status;

	/*
	 * start_rstats() performs its own checked rstats_enable read. Do not
	 * pre-gate recovery with nvram_match(): that legacy Boolean API turns a
	 * transient NVRAM backend error into "disabled" and hides the recovery
	 * failure after erase_storage() has already stopped the daemon.
	 */
	start_status = start_rstats();
	if (start_status != 0)
		logmessage("gpio_btn",
			   "factory reset aborted but rstats could not be restored (status=%d)",
			   start_status);
}

int
btn_reset_action(void)
{
	int storage_status;
	int nvram_status;
	int exit_status;

	/* Do not persist the NVRAM reset marker until the storage erase succeeds. */
	storage_status = erase_storage();
	if (!factory_reset_storage_allows_nvram(storage_status)) {
		logmessage("gpio_btn",
			   "factory reset aborted: storage erase failed (status=%d)",
			   storage_status);
		btn_reset_restore_rstats();
		return storage_status;
	}

	nvram_status = erase_nvram();
	if (!factory_reset_results_allow_reboot(storage_status, nvram_status)) {
		logmessage("gpio_btn",
			   "factory reset aborted: NVRAM reset flag commit failed (status=%d)",
			   nvram_status);
		btn_reset_restore_rstats();
		return nvram_status;
	}

	exit_status = sys_exit();
	if (exit_status != 0) {
		logmessage("gpio_btn",
			   "factory reset completed but PID 1 shutdown request failed (status=%d)",
			   exit_status);
		btn_reset_restore_rstats();
	}
	return exit_status;
}
