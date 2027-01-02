#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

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

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <time.h>
#include <unistd.h>
#include <errno.h>
#include <syslog.h>
#include <signal.h>
#include <string.h>
#include <fcntl.h>
#include <sys/klog.h>
#include <sys/types.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <sys/wait.h>
#include <dirent.h>

#include <rstats.h>
#include <flash_mtd.h>
#if defined (USE_STORAGE)
#include <disk_initial.h>
#endif

#include "rc.h"
#if defined(USE_STORAGE) || defined(USE_STORAGE_FILE_OPS)
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include "storage_file_ops.h"
#endif
#if defined(USE_STORAGE)
#include <pwd.h>
#include "storage_tree_permissions.h"
#endif
#include "rc_eeprom_mac_cli_policy.h"
#include "rc_led_cli_policy.h"
#include "rc_led_nvram_policy.h"
#include "rc_led_boot_policy.h"
#include "storage_ata_eject_cli_policy.h"
#include "storage_bulk_eject_cli_policy.h"
#include "rc_factory_reset_cli_policy.h"
extern int rtl8367_node_status(void);
extern int mtk_esw_node_status(void);
#include "char_to_ascii_policy.h"
#include "modem_module_reload_policy.h"
#include "modem_wan_start_policy.h"
#include "storage_hotplug_name_policy.h"
#include "firewall_startup_policy.h"
#include "firewall_nvram_match_policy.h"
#include "rc_nvram_policy.h"
#include "wan_nvram_status_policy.h"
#include "router_mode_nvram_policy.h"
#include "rc_nvram_legacy_migration_policy.h"
#include "rc_integer_parse_policy.h"
#include "storage_persistence_policy.h"
#include "rc_io_retry_policy.h"
#include "service_start_status.h"
#include "crontab_update_status.h"
#include "wireless_module_load_policy.h"
#include "vpn_server_lifecycle_lock.h"
#include "rc_notify_batch_policy.h"
#include "pid1_signal_policy.h"
#include "detached_exec_start.h"
#include "conntrack_flush_policy.h"
#include "firmware_update_stop_policy.h"
#include "firmware_update_service_snapshot_policy.h"
#include "firmware_update_vpn_service.h"
#include "service_wait_policy.h"
#include <process_inventory.h>
#include "init_router_result_policy.h"
#include "ipv6_boot_policy.h"
#include "router_runtime_nvram_reset_policy.h"
#include "wireless_radio_policy.h"
#include "wireless_auth_start_rollback_policy.h"
#include "logger_start_policy.h"
#include "timezone_env_policy.h"
#include "storage_time_file_policy.h"
#include "config_file_sync.h"
#include "console_loglevel_policy.h"
#if defined (USE_IPV6)
#include "ipv6_restart_policy.h"
#endif
#include <rc_notify_queue.h>
#include "gpio_pins.h"
#include "switch.h"
#include <ralink_priv.h>
#include <gpioutils.h>

extern struct nvram_pair router_defaults[];

/* Keep NVRAM device operations injectable for the host-side policy test. */
static int
rc_nvram_policy_clear(void *context)
{
    (void)context;
    return nvram_clear();
}

static int
rc_nvram_policy_get(void *context, const char *name, char **value)
{
    (void)context;
    return nvram_get_checked(name, value);
}

static int
rc_nvram_policy_set(void *context, const char *name, const char *value)
{
    (void)context;
    return nvram_set(name, value);
}

static int
rc_nvram_policy_commit(void *context)
{
    (void)context;
    return nvram_commit();
}

static int
rc_router_runtime_nvram_set(void *context, const char *name,
			    const char *string_value, int integer_value,
			    int is_integer)
{
	(void)context;
	if (is_integer)
		return nvram_set_int_temp(name, integer_value);
	return nvram_set_temp(name, string_value);
}

static int
reset_router_runtime_nvram_state(int sw_mode)
{
#define ROUTER_RUNTIME_STRING(name, value) { name, value, 0, 0 }
#define ROUTER_RUNTIME_INTEGER(name, value) { name, NULL, value, 1 }
	const struct router_runtime_nvram_entry entries[] = {
		ROUTER_RUNTIME_STRING("login_timestamp", "0000000000"),
		ROUTER_RUNTIME_INTEGER("networkmap_fullscan", 0),
		ROUTER_RUNTIME_INTEGER("link_internet", 2),
		ROUTER_RUNTIME_INTEGER("link_wan", 0),
		ROUTER_RUNTIME_INTEGER("led_front_t", 1),
		ROUTER_RUNTIME_INTEGER("led_ether_t", 1),
		ROUTER_RUNTIME_INTEGER("reload_svc_wl", 0),
		ROUTER_RUNTIME_INTEGER("reload_svc_rt", 0),
		ROUTER_RUNTIME_INTEGER("usb_hotplug_ms", 0),
		ROUTER_RUNTIME_INTEGER("usb_hotplug_lp", 0),
		ROUTER_RUNTIME_INTEGER("usb_hotplug_md", 0),
		ROUTER_RUNTIME_INTEGER("usb_unplug_lp", 0),
		ROUTER_RUNTIME_INTEGER("usb_unplug_md", 0),
		ROUTER_RUNTIME_INTEGER("usb_opt_start", 0),
		ROUTER_RUNTIME_INTEGER("l2tp_wan_t", 0),
		ROUTER_RUNTIME_INTEGER("l2tp_cli_t", 0),
		ROUTER_RUNTIME_INTEGER("l2tp_srv_t", 0),
		ROUTER_RUNTIME_INTEGER("vpnc_state_t", 0),
		ROUTER_RUNTIME_STRING("deferred_wanup_t", "0000000000"),
		ROUTER_RUNTIME_STRING("vpnc_dns_t", ""),
		ROUTER_RUNTIME_STRING("vpnc_dom_t", ""),
		ROUTER_RUNTIME_STRING("viptv_ifname", ""),
		ROUTER_RUNTIME_STRING(RSTATS_NVKEY_24,
				      (sw_mode != 3) ? IFDESC_WAN : IFDESC_LAN),
		ROUTER_RUNTIME_STRING(RSTATS_NVKEY_DM, IFDESC_WAN)
	};
#undef ROUTER_RUNTIME_STRING
#undef ROUTER_RUNTIME_INTEGER

	return router_runtime_nvram_reset_apply(
		entries, sizeof(entries) / sizeof(entries[0]),
		rc_router_runtime_nvram_set, NULL);
}

static const struct rc_nvram_policy_ops rc_nvram_ops = {
    rc_nvram_policy_clear,
    rc_nvram_policy_get,
    rc_nvram_policy_set,
    rc_nvram_policy_commit
};

/* static values */

static int nvram_modem_type = 0;
static int nvram_modem_rule = 0;

#if defined (USE_USB_SUPPORT)
static int rc_boot_nvram_read_int_status(const char *name,
					 int missing_value, int *value);
#endif
static int nvram_ipv6_type = 0;
static unsigned int rc_deferred_hotplug_retry_mask = 0;

static int
nvram_restore_defaults(int *optional_status)
{
	int restore_defaults;
	int need_commit, ipv6_type_status;
	int failure_errno;
	int console_loglevel_api_result, console_loglevel_read_errno;
	int console_loglevel_status, console_loglevel = 0;
	char *console_loglevel_text = NULL;
#if defined (USE_USB_SUPPORT)
	int modem_settings_status, modem_rule = 0, modem_type = 0;
#endif
	char lan_mac[] = "FFFF";
	unsigned char buffer[2] = {0};
	int i_offset = get_wired_mac_e2p_offset(0) + 4;

	if (!optional_status) {
		errno = EINVAL;
		return -1;
	}
	*optional_status = 0;

	if (flash_mtd_read(MTD_PART_NAME_FACTORY, i_offset, buffer, 2) == 0)
		snprintf(lan_mac, sizeof(lan_mac), "%02X%02X",
			 buffer[0] & 0xff, buffer[1] & 0xff);

	/* A failed NVRAM read must not be mistaken for an absent first-boot key. */
	errno = 0;
	if (rc_nvram_should_restore_defaults(&rc_nvram_ops, NULL,
					     &restore_defaults) < 0) {
		failure_errno = errno > 0 ? errno : EIO;
		logmessage(LOGNAME,
			   "NVRAM restore-state read failed; aborting router startup (errno=%d)",
			   failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}

	errno = 0;
	need_commit = rc_nvram_apply_defaults(restore_defaults, router_defaults,
					      lan_mac, &rc_nvram_ops, NULL);
	if (need_commit < 0) {
		failure_errno = errno > 0 ? errno : EIO;
		logmessage(LOGNAME,
			   "NVRAM clear/default write failed; aborting router startup (errno=%d)",
			   failure_errno);
		rc_service_lifecycle_restore_errno(failure_errno);
		return -1;
	}

	errno = 0;
	console_loglevel_api_result = nvram_get_checked(
		"console_loglevel", &console_loglevel_text);
	console_loglevel_read_errno = errno;
	console_loglevel_status = rc_console_loglevel_parse_status(
		console_loglevel_api_result, console_loglevel_read_errno,
		console_loglevel_text, &console_loglevel);
	if (console_loglevel_status != 0) {
		errno = console_loglevel_status;
		logmessage(LOGNAME,
			   "cannot read kernel console log level; retaining kernel default (status=%d)",
			   console_loglevel_status);
	} else if (klogctl(8, NULL, console_loglevel) < 0) {
		console_loglevel_status = errno ? errno : EIO;
		errno = console_loglevel_status;
		logmessage(LOGNAME,
			   "cannot apply kernel console log level (status=%d)",
			   console_loglevel_status);
	}
	/* Optional console verbosity failures degrade boot without blocking router setup. */
	*optional_status = console_loglevel_status;

	/* Load modem settings as one checked pair so a backend error cannot
	 * become a false zero baseline for a later destructive module reload. */
#if defined (USE_USB_SUPPORT)
	modem_settings_status = rc_modem_read_nvram_settings_status(
		rc_boot_nvram_read_int_status, &modem_rule, &modem_type);
	if (modem_settings_status != 0) {
		errno = modem_settings_status;
		logmessage(LOGNAME,
			   "cannot read USB modem configuration; aborting router startup (status=%d)",
			   modem_settings_status);
		rc_service_lifecycle_restore_errno(modem_settings_status);
		return -1;
	}
	nvram_modem_type = modem_type;
	nvram_modem_rule = modem_rule;
#else
	nvram_modem_type = 0;
	nvram_modem_rule = 0;
#endif
	ipv6_type_status = get_ipv6_type_status(&nvram_ipv6_type);
	if (ipv6_type_status != 0) {
		errno = ipv6_type_status;
		logmessage(LOGNAME,
			   "cannot read IPv6 service configuration; aborting router startup (status=%d)",
			   ipv6_type_status);
		rc_service_lifecycle_restore_errno(ipv6_type_status);
		return -1;
	}

	return need_commit;
}

static int
load_boot_module(const char *module_name, const char *module_param)
{
	int status = module_smart_load_verified(module_name, module_param);

	if (status != 0)
		logmessage(LOGNAME,
			   "boot hardware module load failed or module is unavailable: %s",
			   module_name);
	return status;
}

static int
load_wireless_module(const char *module_name)
{
	int status = module_smart_load_verified(module_name, NULL);

	if (status != 0)
		logmessage(LOGNAME,
			   "wireless driver module load failed or module is unavailable: %s",
			   module_name);
	return status;
}

static int
load_wireless_modules(void)
{
	int start_status = 0;

#if defined (USE_RT2860V2_AP)
	start_status = rc_first_service_start_status(start_status, load_wireless_module("rt2860v2_ap"));
#endif

#if defined (USE_MT7628_AP)
	start_status = rc_first_service_start_status(start_status, load_wireless_module("mt7628_ap"));
#endif

#if defined (USE_MT76X2_AP)
	start_status = rc_first_service_start_status(start_status, load_wireless_module("mt76x2_ap"));
#endif

#if defined (USE_MT7615_AP)
	start_status = rc_first_service_start_status(start_status, load_wireless_module("mt_7615e"));
#endif

#if defined (USE_RT3090_AP)
	start_status = rc_first_service_start_status(start_status, load_wireless_module("rt3090_ap"));
#elif defined (USE_RT5392_AP)
	start_status = rc_first_service_start_status(start_status, load_wireless_module("rt5392_ap"));
#elif defined (USE_MT76X3_AP)
	start_status = rc_first_service_start_status(start_status, load_wireless_module("mt76x3_ap"));
#endif

#if defined (USE_RT5592_AP)
	start_status = rc_first_service_start_status(start_status, load_wireless_module("rt5592_ap"));
#elif defined (USE_RT3593_AP)
	start_status = rc_first_service_start_status(start_status, load_wireless_module("rt3593_ap"));
#elif defined (USE_MT7610_AP)
	start_status = rc_first_service_start_status(start_status, load_wireless_module("mt7610_ap"));
#endif

	return start_status;
}

#if defined (USE_USB_SUPPORT)
static int
rc_boot_nvram_read_int_status(const char *name, int missing_value, int *value)
{
	char *text = NULL;
	int api_result, saved_errno, status;

	if (!name || !value) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	api_result = nvram_get_checked(name, &text);
	saved_errno = errno;
	status = rc_wan_nvram_read_int_status(api_result, saved_errno,
					      text, missing_value, value);
	if (status != 0)
		errno = status;
	return status;
}

static int
load_usb_modules(void)
{
	int start_status = 0;
	int modem_rule = 0, modem_type = 0, usb3_disable = 0, nvram_status;
	int is_ap_mode = 0, ap_mode_status;

	/* load usb printer module before storage */
	start_status = rc_first_service_start_status(start_status,
						     load_boot_module("usblp", NULL));
	/* load usb storage module */
	start_status = rc_first_service_start_status(start_status,
						     load_boot_module("usb_storage", NULL));

	/*
	 * Do not turn NVRAM read failures into modem_rule=0 or modem_type=0.
	 * Preserve the absent-key defaults, but fail the boot module gate on
	 * backend errors and malformed persisted integers.
	 */
	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		logmessage(LOGNAME,
			   "cannot determine AP/router mode during USB module setup (status=%d); skipping modem-specific module selection",
			   ap_mode_status);
		start_status = rc_first_service_start_status(start_status,
							     ap_mode_status);
	} else if (!is_ap_mode) {
		nvram_status = rc_boot_nvram_read_int_status("modem_rule", 0,
							     &modem_rule);
		if (nvram_status != 0) {
			logmessage(LOGNAME,
				   "cannot read USB modem rule during boot (status=%d)",
				   nvram_status);
			start_status = rc_first_service_start_status(start_status,
							     nvram_status);
		} else if (modem_rule > 0) {
			nvram_status = rc_boot_nvram_read_int_status("modem_type", 0,
								     &modem_type);
			if (nvram_status != 0) {
				logmessage(LOGNAME,
					   "cannot read USB modem type during boot (status=%d)",
					   nvram_status);
				start_status = rc_first_service_start_status(start_status,
								     nvram_status);
			} else {
				start_status = rc_first_service_start_status(
					start_status, reload_modem_modules(modem_type, 0));
			}
		}
	}

	/* start usb host */
#if defined (USE_USB_XHCI)
	{
		char xhci_param[32];

		/*
		 * Do not collapse an XHCI module-parameter read failure into an
		 * apparently valid zero. Keep the legacy zero fallback so USB host
		 * initialization can continue, but surface the failed read in the
		 * aggregate hardware-module startup status.
		 */
		nvram_status = rc_boot_nvram_read_int_status("usb3_disable", 0,
							     &usb3_disable);
		if (nvram_status != 0) {
			logmessage(LOGNAME,
				   "cannot read USB 3.0 disable setting during boot (status=%d); using default 0",
				   nvram_status);
			start_status = rc_first_service_start_status(start_status,
							     nvram_status);
			usb3_disable = 0;
		}
		snprintf(xhci_param, sizeof(xhci_param), "%s=%d",
			 "usb3_disable", usb3_disable);
		start_status = rc_first_service_start_status(start_status,
							     load_boot_module("xhci_hcd", xhci_param));
		start_status = rc_first_service_start_status(start_status,
							     load_boot_module("xhci_mtk", NULL));
	}
#else
	start_status = rc_first_service_start_status(start_status,
						     load_boot_module("ehci_hcd", NULL));
	start_status = rc_first_service_start_status(start_status,
						     load_boot_module("ohci_hcd", NULL));
#endif
	return start_status;
}
#endif

#if defined (USE_ATA_SUPPORT)
static int
load_ata_modules(void)
{
	/* start ahci device */
	return load_boot_module("ahci", NULL);
}
#endif

#if defined (USE_MMC_SUPPORT)
static int
load_mmc_modules(void)
{
	int start_status = 0;

	/* start mmc block device */
	start_status = rc_first_service_start_status(start_status,
						     load_boot_module("mmc_block", NULL));
	start_status = rc_first_service_start_status(start_status,
						     load_boot_module("sdhci", NULL));
	start_status = rc_first_service_start_status(start_status,
						     load_boot_module("sdhci-pltfm", NULL));
	/* start mmc host */
#if defined (USE_MTK_MMC)
	start_status = rc_first_service_start_status(start_status,
						     load_boot_module("mt7621-sd", NULL));
#endif
	return start_status;
}
#endif

#if defined (USE_MTK_AES)
static int
load_crypto_modules(void)
{
	/* start aes engine */
	return load_boot_module("mtk_aes", NULL);
}
#endif

#if defined (USE_IPSET)
static int
load_ipset_modules(void)
{
	int start_status = 0;

	start_status = rc_first_service_start_status(start_status,
						     load_boot_module("xt_set", NULL));
	start_status = rc_first_service_start_status(start_status,
						     load_boot_module("ip_set_hash_ip", NULL));
	start_status = rc_first_service_start_status(start_status,
						     load_boot_module("ip_set_hash_mac", NULL));
	start_status = rc_first_service_start_status(start_status,
						     load_boot_module("ip_set_hash_net", NULL));
	return start_status;
}
#endif

static int
set_timezone(void)
{
	int status;

	status = time_zone_x_mapping();
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot map configured timezone (status=%d)", status);
		errno = status;
		return status;
	}
	status = setenv_tz();
	return rc_timezone_kernel_update_after_env(status, setkernel_tz);
}

static int rc_led_control_status(int gpio_led, int flag);

static int
rc_led_boot_control(void *context, int gpio_led, int flag)
{
	(void)context;
	return rc_led_control_status(gpio_led, flag);
}

static int
init_gpio_leds_buttons(void)
{
	return rc_led_boot_initialize_status(
		rc_led_boot_control, NULL, LED_WIFI, LED_PWR, LED_ON);
}

static int
rc_wan0_nvram_get_owned(void *context, const char *param_name,
			char **value, int *present)
{
	char *cached_value = NULL;
	int api_result, saved_errno, status;

	(void)context;
	if (!param_name || !value || !present)
		return EINVAL;
	*value = NULL;
	*present = 0;

	errno = 0;
	api_result = nvram_get_checked(param_name, &cached_value);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (status != 0)
		return status;
	if (api_result == 0)
		return 0;
	if (api_result != 1 || !cached_value)
		return EIO;

	/* nvram_get_checked() returns shared cache storage; keep an owned copy. */
	*value = (char *)malloc(strlen(cached_value) + 1);
	if (!*value)
		return ENOMEM;
	memcpy(*value, cached_value, strlen(cached_value) + 1);
	*present = 1;
	return 0;
}

static int
rc_wan0_nvram_set_default(void *context, const char *param_name,
			  const char *value)
{
	int api_result, saved_errno;

	(void)context;
	errno = 0;
	api_result = nvram_set_temp(param_name, value);
	saved_errno = errno;
	return rc_wan_nvram_write_status(api_result, saved_errno);
}

static int
set_wan0_runtime_value_status(void *context, const char *param_name,
			      const char *value)
{
	int status;

	(void)context;
	status = set_wan_unit_value_status(0, param_name, value);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot initialize WAN0 runtime field %s (status=%d)",
			   param_name ? param_name : "(null)", status);
		rc_service_lifecycle_restore_errno(status);
	}
	return status;
}

static int
set_wan0_vars(void)
{
	static const struct rc_wan_nvram_value runtime_values[] = {
		{ "unit", "0" },
		{ "primary", "1" },
		{ "ifname", IFNAME_WAN },
		{ "uptime", "0000000000" },
		{ "dltime", "0000000000" },
		{ "bytes_rx", "00000000000000000000" },
		{ "bytes_tx", "00000000000000000000" },
		{ "ifname_t", "" }
	};
	struct nvram_pair *np;
	char tmp[100], prefix[16];
	int status;

	snprintf(prefix, sizeof(prefix), "wan%d_", 0);

	/* Preserve existing WAN0 overrides, but never ignore a failed copy. */
	for (np = router_defaults; np->name; np++) {
		if (strncmp(np->name, "wan_", 4) != 0)
			continue;
		status = rc_wan_nvram_copy_missing_default(
			rc_wan0_nvram_get_owned, rc_wan0_nvram_set_default,
			NULL, strcat_r(prefix, &np->name[4], tmp),
			np->name, np->value);
		if (status != 0) {
			logmessage(LOGNAME,
				   "cannot initialize WAN0 default %s (status=%d)",
				   tmp, status);
			rc_service_lifecycle_restore_errno(status);
			return status;
		}
	}

	/*
	 * WAN identity and callback state are required before any network service
	 * can start. The tested required-value helper stops at the first failed
	 * write, preserving its errno-style status for init_router().
	 */
	return rc_wan_nvram_set_required_values(
		runtime_values,
		(unsigned int)(sizeof(runtime_values) / sizeof(runtime_values[0])),
		set_wan0_runtime_value_status, NULL);
}

static int
nvram_legacy_set(void *context, const char *name, const char *value)
{
	(void)context;
	return nvram_set(name, value);
}
static int
nvram_legacy_unset(void *context, const char *name)
{
	(void)context;
	return nvram_unset(name);
}
static const struct rc_nvram_legacy_migration_ops nvram_legacy_migration_ops = {
	nvram_legacy_set, nvram_legacy_unset
};

/* Return 0 when absent, 1 when present, or a negative errno on read failure. */
static int
nvram_legacy_get_copy(const char *name, char **value)
{
	char *stored_value = NULL;
	int result, saved_errno;

	if (!name || !name[0] || !value)
		return -EINVAL;
	*value = NULL;
	errno = 0;
	result = rc_nvram_policy_read(&rc_nvram_ops, NULL, name, &stored_value);
	saved_errno = errno;
	result = rc_nvram_legacy_read_result_status(result, saved_errno);
	if (result < 0)
		return result;
	if (result == 0)
		return 0;
	if (!stored_value)
		return -EIO;

	errno = 0;
	*value = strdup(stored_value);
	if (!*value) {
		saved_errno = errno;
		return -(saved_errno > 0 ? saved_errno : ENOMEM);
	}
	return 1;
}
static int
nvram_legacy_publish_and_unset(const char *source_key,
	const struct rc_nvram_legacy_migration_write *writes,
	unsigned int write_count, int *changed)
{
	return rc_nvram_legacy_publish_then_unset(
		&nvram_legacy_migration_ops, NULL, source_key, writes, write_count, changed);
}
static int
nvram_migrate_legacy_setting(const char *source_key, const char *target_key,
	const char *fixed_value, int positive_only, int *changed)
{
	struct rc_nvram_legacy_migration_write write;
	char *source_value = NULL, *target_value = NULL;
	const char *publish_value;
	unsigned int write_count = 0;
	int result, status, parsed_source = 0;

	result = nvram_legacy_get_copy(source_key, &source_value);
	if (result <= 0)
		return result < 0 ? -result : 0;
	publish_value = fixed_value ? fixed_value : source_value;
	if (source_value[0] && positive_only &&
	    rc_atoi_checked(source_value, &parsed_source) != 0) {
		status = errno > 0 ? errno : EIO;
		goto done;
	}
	if (source_value[0] && (!positive_only || parsed_source > 0)) {
		result = nvram_legacy_get_copy(target_key, &target_value);
		if (result < 0) {
			status = -result;
			goto done;
		}
		if (result == 0 || !target_value[0]) {
			write.name = target_key;
			write.value = publish_value;
			write_count = 1;
		}
	}
	status = nvram_legacy_publish_and_unset(
		source_key, write_count ? &write : NULL, write_count, changed);
done:
	free(source_value);
	free(target_value);
	return status;
}
static int
nvram_migrate_legacy_front_leds(int *changed)
{
	struct rc_nvram_legacy_migration_write writes[2];
	char *source_value = NULL;
	unsigned int write_count = 0;
	int result, front_leds, status;
	result = nvram_legacy_get_copy("front_leds", &source_value);
	if (result <= 0)
		return result < 0 ? -result : 0;
	if (rc_atoi_checked(source_value, &front_leds) != 0) {
		status = errno > 0 ? errno : EIO;
		free(source_value);
		return status;
	}
	if (front_leds > 2) {
		writes[write_count].name = "front_led_all";
		writes[write_count++].value = "0";
	}
	if (front_leds == 4 || front_leds == 2) {
		writes[write_count].name = "front_led_pwr";
		writes[write_count++].value = "0";
	}
	status = nvram_legacy_publish_and_unset(
		"front_leds", write_count ? writes : NULL, write_count, changed);
	free(source_value);
	return status;
}
static int
nvram_legacy_cleanup_read_presence(void *context, const char *name,
				   int *present)
{
	char *value = NULL;
	int found;

	(void)context;
	if (!present)
		return EINVAL;
	found = nvram_legacy_get_copy(name, &value);
	free(value);
	if (found < 0)
		return -found;
	if (found > 1)
		return EIO;
	*present = found;
	return 0;
}

static const struct rc_nvram_legacy_cleanup_ops nvram_legacy_cleanup_ops = {
	nvram_legacy_cleanup_read_presence,
	nvram_legacy_unset
};

static int
nvram_cleanup_obsolete_legacy_key(const char *name, int *changed)
{
	return rc_nvram_legacy_cleanup_obsolete(
		&nvram_legacy_cleanup_ops, NULL, name, changed);
}
static int
nvram_convert_old_params(int *changed)
{
	static const char *const obsolete_keys[] = {
		"wan0_heartbeat_x", "wan0_3g_pin", "lan_route", "wan0_route",
		"wan_route", "wan_dns_t", "wan_proto_t", "wan_ipaddr_t",
		"wan_netmask_t", "wan_gateway_t", "wan_ifname_t", "wan_status_t",
		"wan_subnet_t", "lan_subnet_t", "link_lan", "rt_mcastrate",
		"wl_mcastrate"
	};
	unsigned int i;
	int status;
	if (!changed)
		return EINVAL;
	*changed = 0;
	status = nvram_migrate_legacy_front_leds(changed);
	if (status != 0)
		goto failed;
	status = nvram_migrate_legacy_setting("pppoe_dhcp_route",
		"wan_pppoe_man", NULL, 0, changed);
	if (status != 0)
		goto failed;
	status = nvram_migrate_legacy_setting("mr_ttl_fix", "wan_ttl_fix",
		"2", 1, changed);
	if (status != 0)
		goto failed;
	status = nvram_migrate_legacy_setting("wan_heartbeat_x",
		"wan_ppp_peer", NULL, 0, changed);
	if (status != 0)
		goto failed;
	status = nvram_migrate_legacy_setting("wan_3g_pin", "modem_pin",
		NULL, 0, changed);
	if (status != 0)
		goto failed;
	{
		int cleanup_status = 0;
		int cleanup_errno = 0;

		for (i = 0; i < sizeof(obsolete_keys) / sizeof(obsolete_keys[0]); ++i) {
			int key_status = nvram_cleanup_obsolete_legacy_key(
				obsolete_keys[i], changed);

			if (key_status != 0) {
				int key_errno = rc_service_start_status_errno(key_status, errno);

				logmessage(LOGNAME,
					   "Unable to migrate obsolete NVRAM key %s (status=%d)",
					   obsolete_keys[i], key_status);
				rc_service_lifecycle_restore_errno(key_errno);
				if (cleanup_status == 0) {
					cleanup_status = key_status;
					cleanup_errno = key_errno;
				}
			}
		}
		if (cleanup_status != 0) {
			status = cleanup_status;
			errno = cleanup_errno;
			goto failed;
		}
	}
	return 0;
failed:
	{
		int failure_errno = rc_service_start_status_errno(status, errno);

		logmessage(LOGNAME,
			   "Router initialization stopped: legacy NVRAM migration failed (status=%d); affected source keys are retained",
			   status);
		rc_service_lifecycle_restore_errno(failure_errno);
	}
	return status;
}

static int
rc_nvram_wlan_set_checked(int is_aband, const char *param, const char *value)
{
	int status = nvram_wlan_set_status(is_aband, param, value);

	if (status != 0) {
		logmessage(LOGNAME,
			   "Router initialization stopped: cannot publish %s_%s (status=%d)",
			   is_aband ? "wl" : "rt", param, status);
		/* syslog may overwrite errno; preserve the checked NVRAM failure. */
		rc_service_lifecycle_restore_errno(status);
	}
	return status;
}

static int
rc_nvram_wlan_set_int_checked(int is_aband, const char *param, int value)
{
	int status = nvram_wlan_set_int_status(is_aband, param, value);

	if (status != 0) {
		logmessage(LOGNAME,
			   "Router initialization stopped: cannot publish %s_%s (status=%d)",
			   is_aband ? "wl" : "rt", param, status);
		/* syslog may overwrite errno; preserve the checked NVRAM failure. */
		rc_service_lifecycle_restore_errno(status);
	}
	return status;
}

static int
rc_nvram_wlan_read_checked(int is_aband, const char *param,
			   char **value, int *present)
{
	int api_result, status;

	if (!present) {
		errno = EINVAL;
		return EINVAL;
	}
	*present = 0;
	errno = 0;
	api_result = nvram_wlan_get_checked(is_aband, param, value);
	if (api_result < 0) {
		status = errno ? errno : EIO;
		errno = status;
		logmessage(LOGNAME,
			   "Router initialization stopped: cannot read %s_%s (status=%d)",
			   is_aband ? "wl" : "rt", param, status);
		errno = status;
		return status;
	}
	*present = api_result;
	return 0;
}

static int
rc_nvram_wlan_read_int_checked(int is_aband, const char *param, int *value)
{
	char *text = NULL;
	int present, status;

	if (!value)
		return EINVAL;
	status = rc_nvram_wlan_read_checked(is_aband, param, &text, &present);
	if (status != 0)
		return status;
	if (!present || !text) {
		*value = 0;
		return 0;
	}
	if (rc_atoi_checked(text, value) != 0) {
		status = errno ? errno : EIO;
		errno = status;
		logmessage(LOGNAME,
			   "Router initialization stopped: invalid integer value for %s_%s (status=%d)",
			   is_aband ? "wl" : "rt", param, status);
		errno = status;
		return status;
	}
	return 0;
}

static int
nvram_convert_misc_values(void)
{
	char buff[RC_CHAR_TO_ASCII_MAX_OUTPUT_SIZE];
	char *sw_mode_value = NULL;
	char *wlan_value = NULL;
	int wlan_present, wlan_int_value;
	int sw_mode, status, api_result, saved_errno, runtime_reset_errno;
	int ntpc_counter_reset_status, ntp_ready_reset_status;
	int ntpc_counter_reset_errno, ntp_ready_reset_errno;
	int ntp_reset_status, ntp_reset_errno;

	/* A failed read must not be mistaken for an absent/invalid mode. */
	errno = 0;
	api_result = nvram_get_checked("sw_mode", &sw_mode_value);
	saved_errno = errno;
	status = rc_router_mode_nvram_read_status(
		api_result, saved_errno, sw_mode_value != NULL);
	if (status != 0) {
		rc_service_lifecycle_restore_errno(status);
		logmessage(LOGNAME,
			   "router mode NVRAM read failed (status=%d)", status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}

	/* Missing or invalid values retain the historical gateway fallback. */
	sw_mode = (api_result == 1) ? rc_router_mode_parse(sw_mode_value) : 0;

	/* Publish a complete router-mode policy before any dependent boot setup. */
	errno = 0;
	status = rc_router_mode_nvram_configure(
		sw_mode, rc_nvram_policy_set, NULL, &sw_mode);
	if (status != 0) {
		saved_errno = rc_service_start_failure_errno(status, errno);
		logmessage(LOGNAME,
			   "router mode NVRAM publication failed (status=%d)", status);
		rc_service_lifecycle_restore_errno(saved_errno);
		return status;
	}

	if (sw_mode != 3)
		LED_CONTROL(LED_ROUTER, LED_ON);

#if BOARD_HAS_5G_RADIO
	status = rc_nvram_wlan_read_checked(1, "ssid", &wlan_value, &wlan_present);
	if (status != 0)
		return status;
	if (!wlan_present || !wlan_value || !*wlan_value) {
		status = rc_nvram_wlan_set_checked(1, "ssid", DEF_WLAN_5G_SSID);
		if (status != 0)
			return status;
		wlan_value = DEF_WLAN_5G_SSID;
	}

	memset(buff, 0, sizeof(buff));
	if (char_to_ascii(buff, sizeof(buff), wlan_value) != 0) {
		status = errno ? errno : EIO;
		logmessage(LOGNAME, "unable to encode 5 GHz SSID (status=%d)", status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}
	status = rc_nvram_wlan_set_checked(1, "ssid2", buff);
	if (status != 0)
		return status;

	status = rc_nvram_wlan_read_checked(1, "wpa_mode", &wlan_value, &wlan_present);
	if (status != 0)
		return status;
	if (!wlan_present || !wlan_value || !*wlan_value) {
		status = rc_nvram_wlan_set_int_checked(1, "wpa_mode", 0);
		if (status != 0)
			return status;
	}

#if BOARD_HAS_5G_11AC
	status = rc_nvram_wlan_read_checked(1, "gmode", &wlan_value, &wlan_present);
	if (status != 0)
		return status;
	if (!wlan_present || !wlan_value || !*wlan_value) {
		status = rc_nvram_wlan_set_int_checked(1, "gmode", 4); // a/n/ac Mixed
		if (status != 0)
			return status;
	}

	status = rc_nvram_wlan_read_int_checked(1, "HT_BW", &wlan_int_value);
	if (status != 0)
		return status;
	if (wlan_int_value > 3) {
		status = rc_nvram_wlan_set_int_checked(1, "HT_BW", 3);
		if (status != 0)
			return status;
	}
#else
	status = rc_nvram_wlan_read_checked(1, "gmode", &wlan_value, &wlan_present);
	if (status != 0)
		return status;
	if (!wlan_present || !wlan_value || !*wlan_value) {
		status = rc_nvram_wlan_set_int_checked(1, "gmode", 2); // a/n Mixed
		if (status != 0)
			return status;
	}

	status = rc_nvram_wlan_read_int_checked(1, "HT_BW", &wlan_int_value);
	if (status != 0)
		return status;
	if (wlan_int_value > 1) {
		status = rc_nvram_wlan_set_int_checked(1, "HT_BW", 1);
		if (status != 0)
			return status;
	}
#endif

	status = rc_nvram_wlan_read_int_checked(1, "stream_tx", &wlan_int_value);
	if (status != 0)
		return status;
	if (wlan_int_value > BOARD_NUM_ANT_5G_TX) {
		status = rc_nvram_wlan_set_int_checked(1, "stream_tx", BOARD_NUM_ANT_5G_TX);
		if (status != 0)
			return status;
	}

	status = rc_nvram_wlan_read_int_checked(1, "stream_rx", &wlan_int_value);
	if (status != 0)
		return status;
	if (wlan_int_value > BOARD_NUM_ANT_5G_RX) {
		status = rc_nvram_wlan_set_int_checked(1, "stream_rx", BOARD_NUM_ANT_5G_RX);
		if (status != 0)
			return status;
	}
#endif

	status = rc_nvram_wlan_read_checked(0, "ssid", &wlan_value, &wlan_present);
	if (status != 0)
		return status;
	if (!wlan_present || !wlan_value || !*wlan_value) {
		status = rc_nvram_wlan_set_checked(0, "ssid", DEF_WLAN_2G_SSID);
		if (status != 0)
			return status;
		wlan_value = DEF_WLAN_2G_SSID;
	}

	memset(buff, 0, sizeof(buff));
	if (char_to_ascii(buff, sizeof(buff), wlan_value) != 0) {
		status = errno ? errno : EIO;
		logmessage(LOGNAME, "unable to encode 2.4 GHz SSID (status=%d)", status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}
	status = rc_nvram_wlan_set_checked(0, "ssid2", buff);
	if (status != 0)
		return status;

	status = rc_nvram_wlan_read_checked(0, "gmode", &wlan_value, &wlan_present);
	if (status != 0)
		return status;
	if (!wlan_present || !wlan_value || !*wlan_value) {
		status = rc_nvram_wlan_set_int_checked(0, "gmode", 2); // b/g/n Mixed
		if (status != 0)
			return status;
	}

	status = rc_nvram_wlan_read_int_checked(0, "HT_BW", &wlan_int_value);
	if (status != 0)
		return status;
	if (wlan_int_value > 1) {
		status = rc_nvram_wlan_set_int_checked(0, "HT_BW", 1);
		if (status != 0)
			return status;
	}

	status = rc_nvram_wlan_read_int_checked(0, "stream_tx", &wlan_int_value);
	if (status != 0)
		return status;
	if (wlan_int_value > BOARD_NUM_ANT_2G_TX) {
		status = rc_nvram_wlan_set_int_checked(0, "stream_tx", BOARD_NUM_ANT_2G_TX);
		if (status != 0)
			return status;
	}

	status = rc_nvram_wlan_read_int_checked(0, "stream_rx", &wlan_int_value);
	if (status != 0)
		return status;
	if (wlan_int_value > BOARD_NUM_ANT_2G_RX) {
		status = rc_nvram_wlan_set_int_checked(0, "stream_rx", BOARD_NUM_ANT_2G_RX);
		if (status != 0)
			return status;
	}

	/*
	 * ntpc_counter and ntp_ready jointly identify a successful NTP step
	 * during this boot. A stale persistent ntp_ready=1 must never survive a
	 * failed counter/readiness reset and authorize time-based watchdog work.
	 */
	errno = 0;
	ntpc_counter_reset_status = nvram_set_temp("ntpc_counter", "0000000000");
	ntpc_counter_reset_errno = errno;
	errno = 0;
	ntp_ready_reset_status = nvram_set_int("ntp_ready", 0);
	ntp_ready_reset_errno = errno;
	if (!init_router_ntp_state_reset_succeeded(ntpc_counter_reset_status,
						   ntp_ready_reset_status)) {
		ntp_reset_status = rc_first_service_start_status(
			ntpc_counter_reset_status, ntp_ready_reset_status);
		ntp_reset_errno = rc_first_service_start_errno(
			0, ntpc_counter_reset_status, ntpc_counter_reset_errno);
		ntp_reset_errno = rc_first_service_start_errno(
			ntp_reset_errno, ntp_ready_reset_status, ntp_ready_reset_errno);
		logmessage(LOGNAME,
			   "Router initialization stopped: cannot reset per-boot NTP readiness state (ntpc_counter=%d, ntp_ready=%d, errno=%d)",
			   ntpc_counter_reset_status, ntp_ready_reset_status,
			   ntp_reset_errno);
		rc_service_lifecycle_restore_errno(ntp_reset_errno);
		return ntp_reset_status;
	}
	/*
	 * These per-boot event and runtime markers must not retain a previous
	 * boot's values. Attempt every reset, but do not continue startup when
	 * any write failed: stale hotplug/reconnect state can trigger false work.
	 */
	status = reset_router_runtime_nvram_state(sw_mode);
	if (status != 0) {
		runtime_reset_errno = rc_service_start_failure_errno(status, errno);
		logmessage(LOGNAME,
			   "Router initialization stopped: cannot reset volatile runtime NVRAM state (status=%d, errno=%d)",
			   status, runtime_reset_errno);
		rc_service_lifecycle_restore_errno(runtime_reset_errno);
		return status;
	}

	/* Do not continue boot with a partially published WAN0 configuration. */
	status = set_wan0_vars();
	if (status != 0)
		return status;
	status = set_usb_modem_dev_wan(0, 0);
	if (status != 0) {
		logmessage(LOGNAME,
			   "Router initialization stopped: cannot clear USB modem WAN selection (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}
	/*
	 * WAN reset stages the protocol, route, credentials and runtime address
	 * tuple. Do not let PID 1 continue boot with a partially reset WAN.
	 */
	reset_wan_vars();
	status = get_wan_vars_reset_status();
	if (status != 0) {
		logmessage(LOGNAME,
			   "Router initialization stopped: WAN reset failed (status=%d)",
			   status);
		rc_service_lifecycle_restore_errno(status);
		return status;
	}

	/* Setup LAN identity and runtime address state before any service starts. */
	status = reset_lan_vars_status();
	if (status != 0)
		return status;
	status = reset_lan_temp_status();
	if (status != 0)
		return status;

	/* Preserve the early-boot fail-closed contract for timezone setup. */
	status = time_zone_x_mapping();
	if (status != 0)
		return status;
	return 0;
}

int
write_storage_to_mtd(void)
{
	int wait_status, command_errno, status;

	errno = 0;
	wait_status = doSystem("/sbin/mtd_storage.sh %s", "save");
	command_errno = errno;
	status = rc_service_system_command_status(wait_status, command_errno);
	if (status != 0)
		errno = status;
	return status;
}

int
erase_storage(void)
{
	int wait_status, command_errno, status;

	errno = 0;
	wait_status = doSystem("/sbin/mtd_storage.sh %s", "erase");
	command_errno = errno;
	status = rc_service_system_command_status(wait_status, command_errno);
	if (status != 0)
		errno = status;
	return status;
}

int
erase_nvram(void)
{
	int status, operation_errno, failure_errno;

	errno = 0;
	status = rc_nvram_erase_and_commit(&rc_nvram_ops, NULL);
	operation_errno = errno;
	if (status < 0) {
		failure_errno = rc_factory_reset_failure_errno(
			status, operation_errno);
		logmessage(LOGNAME,
			   "NVRAM reset flag could not be durably committed (errno=%d)",
			   failure_errno);
		errno = failure_errno;
		return status;
	}

	return 0;
}


static void
firmware_update_restore_misc_services(int restore_detect_wan)
{
	int saved_errno = errno;
	int watchdog_status;
	int button_status;
	int detect_wan_status;
#if defined(APP_SKIPDBV2)
	int skipdb_status;
#endif

	/*
	 * stop_misc() can partially stop its daemon group before returning an
	 * error. Restore watchdog and GPIO-button supervision on every later
	 * firmware-preparation abort. start_gpio_btn() is identity-checked and
	 * idempotent, so uncertain stop state cannot cause a duplicate daemon.
	 */
	/*
	 * ntpd is not a persistent miscellaneous daemon: watchdog launches it
	 * as a one-shot "-qt" client, which exits after the sync attempt succeeds
	 * or times out. Restoring watchdog resumes its configured, network-gated
	 * NTP retry path; never launch a separate ntpd during rollback.
	 */
	watchdog_status = start_watchdog();
	if (watchdog_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore watchdog (status=%d)",
			   watchdog_status);

	button_status = start_gpio_btn();
	if (button_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore GPIO button daemon (status=%d)",
			   button_status);

#if defined(APP_SKIPDBV2)
	/*
	 * stop_misc() closes SkipDBv2 cleanly before firmware persistence.
	 * If preparation later aborts, restart it through its idempotent,
	 * NVRAM-aware startup path rather than leaving the database offline.
	 */
	skipdb_status = start_skipdbv2();
	if (skipdb_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore SkipDBv2 (status=%d)",
			   skipdb_status);
#endif

	/*
	 * stop_misc() also tears down detect_wan. Restart it only when it was
	 * active before firmware preparation, using the same tri-state and
	 * readiness checks as the normal WAN-up path.
	 */
	if (restore_detect_wan) {
		detect_wan_status = start_detect_wan_if_absent();
		if (detect_wan_status != 0)
			logmessage(LOGNAME,
				   "firmware update abort could not restore WAN gateway ARP checker (status=%d)",
				   detect_wan_status);
	}

	/* Recovery attempts must not replace the preparation failure errno. */
	errno = saved_errno;
}

static int
firmware_update_snapshot_background_daemon(
	struct firmware_update_service_snapshot *snapshot,
	enum firmware_update_service_slot slot, const char *process_name)
{
	struct process_snapshot process;
	enum process_presence presence;
	int scan_error, record_status;

	presence = process_inventory_scan(process_name, &process);
	scan_error = process.error;
	process_snapshot_release(&process);
	record_status = firmware_update_service_snapshot_record(snapshot, slot,
								 presence);
	if (record_status != 0) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot snapshot %s before teardown (state=%d, errno=%d)",
			   process_name, presence, scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	return 0;
}

typedef enum process_presence
(*firmware_update_vpn_presence_fn)(int *scan_error);

static int
firmware_update_snapshot_vpn_service(
	struct firmware_update_service_snapshot *snapshot,
	enum firmware_update_service_slot slot,
	firmware_update_vpn_presence_fn read_presence, const char *service_name)
{
	enum process_presence presence;
	int scan_error = 0;

	if (!snapshot || !read_presence || !service_name) {
		errno = EINVAL;
		return -1;
	}
	presence = read_presence(&scan_error);
	if (firmware_update_service_snapshot_record(snapshot, slot, presence) != 0) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot snapshot %s before teardown (state=%d, errno=%d)",
			   service_name, presence, scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	return 0;
}


static enum process_presence
firmware_update_frp_process_presence(int *scan_error)
{
	int wait_status;

	if (scan_error)
		*scan_error = 0;
	errno = 0;
	wait_status = system("/usr/bin/frp.sh status");
	if (wait_status == -1) {
		if (scan_error)
			*scan_error = errno > 0 ? errno : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (!WIFEXITED(wait_status)) {
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	switch (WEXITSTATUS(wait_status)) {
	case 0:
		return PROCESS_PRESENCE_RUNNING;
	case 3:
		return PROCESS_PRESENCE_ABSENT;
	default:
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
}

#if defined(APP_WIREGUARD)
static enum process_presence
firmware_update_wireguard_process_presence(int *scan_error)
{
	int wait_status;

	if (scan_error)
		*scan_error = 0;
	errno = 0;
	wait_status = system("/usr/bin/wireguard.sh status");
	if (wait_status == -1) {
		if (scan_error)
			*scan_error = errno > 0 ? errno : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (!WIFEXITED(wait_status)) {
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	switch (WEXITSTATUS(wait_status)) {
	case 0:
		return PROCESS_PRESENCE_RUNNING;
	case 3:
		return PROCESS_PRESENCE_ABSENT;
	default:
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
}
#endif

static enum process_presence
firmware_update_iappd_process_presence(int *scan_error)
{
	int wait_status;

	if (scan_error)
		*scan_error = 0;
	errno = 0;
	wait_status = system("/usr/bin/iappd.sh test");
	if (wait_status == -1) {
		if (scan_error)
			*scan_error = errno > 0 ? errno : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (!WIFEXITED(wait_status)) {
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	switch (WEXITSTATUS(wait_status)) {
	case 0:
		return PROCESS_PRESENCE_RUNNING;
	case 1:
		return PROCESS_PRESENCE_ABSENT;
	default:
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
}

static enum process_presence
firmware_update_ddnsto_process_presence(int *scan_error)
{
	int wait_status;

	if (scan_error)
		*scan_error = 0;
	errno = 0;
	wait_status = system("/usr/bin/ddnsto.sh status");
	if (wait_status == -1) {
		if (scan_error)
			*scan_error = errno > 0 ? errno : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (!WIFEXITED(wait_status)) {
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	switch (WEXITSTATUS(wait_status)) {
	case 0:
		return PROCESS_PRESENCE_RUNNING;
	case 3:
		return PROCESS_PRESENCE_ABSENT;
	default:
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
}


static enum process_presence
firmware_update_sqm_process_presence(int *scan_error)
{
	int wait_status;

	if (scan_error)
		*scan_error = 0;
	errno = 0;
	wait_status = system("/usr/lib/sqm/run.sh status");
	if (wait_status == -1) {
		if (scan_error)
			*scan_error = errno > 0 ? errno : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (!WIFEXITED(wait_status)) {
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	switch (WEXITSTATUS(wait_status)) {
	case 0: return PROCESS_PRESENCE_RUNNING;
	case 3: return PROCESS_PRESENCE_ABSENT;
	default:
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
}

static enum process_presence
firmware_update_aliddns_process_presence(int *scan_error)
{
	int wait_status;

	if (scan_error)
		*scan_error = 0;
	errno = 0;
	wait_status = system("/usr/bin/aliddns.sh status");
	if (wait_status == -1) {
		if (scan_error)
			*scan_error = errno > 0 ? errno : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (!WIFEXITED(wait_status)) {
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	switch (WEXITSTATUS(wait_status)) {
	case 0:
		return PROCESS_PRESENCE_RUNNING;
	case 3:
		return PROCESS_PRESENCE_ABSENT;
	default:
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
}

static enum process_presence
firmware_update_aldriver_process_presence(int *scan_error)
{
	int wait_status;

	if (scan_error)
		*scan_error = 0;
	errno = 0;
	wait_status = system("/usr/bin/aliyundrive-webdav.sh status");
	if (wait_status == -1) {
		if (scan_error)
			*scan_error = errno > 0 ? errno : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (!WIFEXITED(wait_status)) {
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	switch (WEXITSTATUS(wait_status)) {
	case 0:
		return PROCESS_PRESENCE_RUNNING;
	case 3:
		return PROCESS_PRESENCE_ABSENT;
	default:
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
}

#if defined(APP_SHADOWSOCKS)
static enum process_presence
firmware_update_shadowsocks_process_presence(int *scan_error)
{
	int wait_status;

	if (scan_error)
		*scan_error = 0;
	errno = 0;
	wait_status = system("/usr/bin/shadowsocks.sh status");
	if (wait_status == -1) {
		if (scan_error)
			*scan_error = errno > 0 ? errno : EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	if (!WIFEXITED(wait_status)) {
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
	switch (WEXITSTATUS(wait_status)) {
	case 0:
		return PROCESS_PRESENCE_RUNNING;
	case 3:
		return PROCESS_PRESENCE_ABSENT;
	default:
		if (scan_error)
			*scan_error = EIO;
		return PROCESS_PRESENCE_UNKNOWN;
	}
}
#endif

static int
firmware_update_snapshot_frp_service(
	struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	int scan_error = 0, record_status;

	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
#if defined(APP_FRP)
	presence = firmware_update_frp_process_presence(&scan_error);
#else
	presence = PROCESS_PRESENCE_ABSENT;
#endif
	record_status = firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_FRP, presence);
	if (record_status != 0) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot confirm exact FRP daemon group state (errno=%d)",
			   scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	return 0;
}

static int
firmware_update_snapshot_ddnsto_service(
	struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	int scan_error = 0, record_status;

	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
#if defined(APP_DDNSTO)
	presence = firmware_update_ddnsto_process_presence(&scan_error);
#else
	presence = PROCESS_PRESENCE_ABSENT;
#endif
	record_status = firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_DDNSTO, presence);
	if (record_status != 0) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot confirm exact DDNSTO daemon state (errno=%d)",
			   scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	return 0;
}


static int
firmware_update_snapshot_sqm_service(
	struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	int scan_error = 0, record_status;

	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
#if defined(APP_SQM)
	presence = firmware_update_sqm_process_presence(&scan_error);
#else
	presence = PROCESS_PRESENCE_ABSENT;
#endif
	record_status = firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_SQM, presence);
	if (record_status != 0) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot confirm SQM qdisc state (errno=%d)",
			   scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	return 0;
}

static int
firmware_update_snapshot_aliddns_service(
	struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	int scan_error = 0, record_status;

	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
#if defined(APP_ALIDDNS)
	presence = firmware_update_aliddns_process_presence(&scan_error);
#else
	presence = PROCESS_PRESENCE_ABSENT;
#endif
	record_status = firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_ALIDDNS, presence);
	if (record_status != 0) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot confirm exact AliDDNS keeper state (errno=%d)",
			   scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	return 0;
}

static int
firmware_update_snapshot_iappd_service(
	struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	int scan_error = 0, record_status;

	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
	presence = firmware_update_iappd_process_presence(&scan_error);
	record_status = firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_IAPPD, presence);
	if (record_status != 0) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot confirm exact Ralink IAPP daemon state (errno=%d)",
			   scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	return 0;
}

static int
firmware_update_snapshot_wireguard_service(
	struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	int scan_error = 0, record_status;

	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
#if defined(APP_WIREGUARD)
	presence = firmware_update_wireguard_process_presence(&scan_error);
#else
	presence = PROCESS_PRESENCE_ABSENT;
#endif
	record_status = firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_WIREGUARD, presence);
	if (record_status != 0) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot confirm WireGuard interface state (errno=%d)",
			   scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	return 0;
}

static int
firmware_update_snapshot_aldriver_service(
	struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	int scan_error = 0, record_status;

	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
#if defined(APP_ALDRIVER)
	presence = firmware_update_aldriver_process_presence(&scan_error);
#else
	presence = PROCESS_PRESENCE_ABSENT;
#endif
	record_status = firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_ALDRIVER, presence);
	if (record_status != 0) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot confirm exact AliyunDrive WebDAV daemon state (errno=%d)",
			   scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	return 0;
}



static int
firmware_update_snapshot_shadowsocks_service(
	struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	int scan_error = 0, record_status;

	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
#if defined(APP_SHADOWSOCKS)
	presence = firmware_update_shadowsocks_process_presence(&scan_error);
#else
	presence = PROCESS_PRESENCE_ABSENT;
#endif
	record_status = firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS, presence);
	if (record_status != 0) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot confirm Shadowsocks proxy group state (errno=%d)",
			   scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	return 0;
}

static int
firmware_update_snapshot_usb_printer_service(
	struct firmware_update_service_snapshot *snapshot)
{
#if defined(USE_USB_SUPPORT)
	enum process_presence presence;
	int group_presence, presence_status, record_status;

	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
	/*
	 * The exported helper holds the printer lifecycle lock across the full
	 * executable-bound group scan, so concurrent hotplug cannot produce a
	 * mixed pre-update service snapshot.
	 */
	presence_status = usb_printer_daemon_group_presence_status(
		&group_presence);
	if (presence_status == 0)
		presence = (enum process_presence)group_presence;
	if (presence_status != 0) {
		(void)firmware_update_service_snapshot_record(
			snapshot, FIRMWARE_UPDATE_SERVICE_USB_PRINTER,
			PROCESS_PRESENCE_UNKNOWN);
		errno = presence_status;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot snapshot USB printer daemon group (errno=%d)",
			   presence_status);
		rc_service_lifecycle_restore_errno(presence_status);
		return -1;
	}
	record_status = firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_USB_PRINTER, presence);
	if (record_status != 0) {
		errno = EIO;
		logmessage(LOGNAME,
			   "firmware update aborted: USB printer daemon group state is unknown");
		rc_service_lifecycle_restore_errno(EIO);
		return -1;
	}
	return 0;
#else
	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
	return firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_USB_PRINTER,
		PROCESS_PRESENCE_ABSENT);
#endif
}

static int
firmware_update_snapshot_iptv_service(
	struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence members[] = {
		PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_UNKNOWN
	};
	enum process_presence presence;
	int scan_error;

	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
	scan_error = iptv_proxy_daemon_group_snapshot_status(
		members, sizeof(members) / sizeof(members[0]));
	if (scan_error != 0) {
		if (scan_error <= 0)
			scan_error = EIO;
		(void)firmware_update_service_snapshot_record(
			snapshot, FIRMWARE_UPDATE_SERVICE_IPTV,
			PROCESS_PRESENCE_UNKNOWN);
		errno = scan_error;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot snapshot IPTV proxy group (errno=%d)",
			   scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	presence = firmware_update_service_group_snapshot_presence(
		members, sizeof(members) / sizeof(members[0]));
	if (firmware_update_service_snapshot_record(
		    snapshot, FIRMWARE_UPDATE_SERVICE_IPTV, presence) != 0) {
		errno = EIO;
		logmessage(LOGNAME,
			   "firmware update aborted: IPTV proxy group state is unknown");
		rc_service_lifecycle_restore_errno(EIO);
		return -1;
	}
	return 0;
}

static int
firmware_update_snapshot_eapol_service(
	struct firmware_update_service_snapshot *snapshot)
{
	struct process_snapshot supplicant, cli;
	enum process_presence supplicant_presence, cli_presence, presence;
	int supplicant_error, cli_error, scan_error, record_status;

	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}

	memset(&supplicant, 0, sizeof(supplicant));
	supplicant_presence = process_inventory_scan(
		"wpa_supplicant", &supplicant);
	supplicant_error = supplicant.error;
	process_snapshot_release(&supplicant);

	memset(&cli, 0, sizeof(cli));
	cli_presence = process_inventory_scan("wpa_cli", &cli);
	cli_error = cli.error;
	process_snapshot_release(&cli);

	presence = firmware_update_eapol_snapshot_presence(
		supplicant_presence, cli_presence);
	record_status = firmware_update_service_snapshot_record(
		snapshot, FIRMWARE_UPDATE_SERVICE_EAPOL, presence);
	if (record_status != 0) {
		scan_error = supplicant_presence == PROCESS_PRESENCE_UNKNOWN ?
			supplicant_error : cli_error;
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		logmessage(LOGNAME,
			   "firmware update aborted: EAPOL daemon pair is incomplete or unknown (wpa_supplicant=%d, wpa_cli=%d, errno=%d)",
			   supplicant_presence, cli_presence, scan_error);
		rc_service_lifecycle_restore_errno(scan_error);
		return -1;
	}
	return 0;
}

static int
firmware_update_snapshot_background_services(
	struct firmware_update_service_snapshot *snapshot)
{
	if (!snapshot) {
		errno = EINVAL;
		return -1;
	}
	memset(snapshot, 0, sizeof(*snapshot));

	/*
	 * Capture optional apps, both wired EAPOL daemons, PPPoE relay, the Ralink
	 * 802.1X pair and all background services before teardown. MiniUPnP is
	 * stopped separately just before stop_services(0); UNKNOWN aborts early.
	 */
	if (firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_NETWORKMAP, "networkmap") != 0 ||
	    firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_LLTD, "lld2d") != 0 ||
	    firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_DETECT_INTERNET, "detect_internet") != 0 ||
	    firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_RSTATS, "rstats") != 0 ||
	    firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_INFOSVR, "infosvr") != 0 ||
	    firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_CROND, "crond") != 0)
		return -1;

#if defined(APP_SCUT)
	if (firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_SCUTCLIENT, "bin_scutclient") != 0)
		return -1;
#else
	if (firmware_update_service_snapshot_record(snapshot,
			FIRMWARE_UPDATE_SERVICE_SCUTCLIENT, PROCESS_PRESENCE_ABSENT) != 0)
		return -1;
#endif
#if defined(APP_MENTOHUST)
	if (firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_MENTOHUST, "bin_mentohust") != 0)
		return -1;
#else
	if (firmware_update_service_snapshot_record(snapshot,
			FIRMWARE_UPDATE_SERVICE_MENTOHUST, PROCESS_PRESENCE_ABSENT) != 0)
		return -1;
#endif
	if (firmware_update_snapshot_iappd_service(snapshot) != 0)
		return -1;
#if defined(APP_VLMCSD)
	if (firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_VLMCSD, "vlmcsd") != 0)
		return -1;
#else
	if (firmware_update_service_snapshot_record(snapshot,
			FIRMWARE_UPDATE_SERVICE_VLMCSD, PROCESS_PRESENCE_ABSENT) != 0)
		return -1;
#endif
#if defined(APP_IPERF3)
	if (firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_IPERF3, "iperf3") != 0)
		return -1;
#else
	if (firmware_update_service_snapshot_record(snapshot,
			FIRMWARE_UPDATE_SERVICE_IPERF3, PROCESS_PRESENCE_ABSENT) != 0)
		return -1;
#endif


#if defined(APP_DNSFORWARDER)
	if (firmware_update_snapshot_background_daemon(
		    snapshot, FIRMWARE_UPDATE_SERVICE_DNS_FORWARDER,
		    "dns-forwarder") != 0)
		return -1;
#else
	if (firmware_update_service_snapshot_record(
		    snapshot, FIRMWARE_UPDATE_SERVICE_DNS_FORWARDER,
		    PROCESS_PRESENCE_ABSENT) != 0)
		return -1;
#endif
#if defined(APP_ADGUARDHOME)
	if (firmware_update_snapshot_background_daemon(
		    snapshot, FIRMWARE_UPDATE_SERVICE_ADGUARDHOME,
		    "AdGuardHome") != 0)
		return -1;
#else
	if (firmware_update_service_snapshot_record(
		    snapshot, FIRMWARE_UPDATE_SERVICE_ADGUARDHOME,
		    PROCESS_PRESENCE_ABSENT) != 0)
		return -1;
#endif


#if defined(APP_SMARTDNS)
	if (firmware_update_snapshot_background_daemon(
		    snapshot, FIRMWARE_UPDATE_SERVICE_SMARTDNS,
		    "smartdns") != 0)
		return -1;
#else
	if (firmware_update_service_snapshot_record(
		    snapshot, FIRMWARE_UPDATE_SERVICE_SMARTDNS,
		    PROCESS_PRESENCE_ABSENT) != 0)
		return -1;
#endif


#if defined(APP_ADBYBY)
	if (firmware_update_snapshot_background_daemon(
		    snapshot, FIRMWARE_UPDATE_SERVICE_ADBYBY,
		    "adbyby") != 0)
		return -1;
#else
	if (firmware_update_service_snapshot_record(
		    snapshot, FIRMWARE_UPDATE_SERVICE_ADBYBY,
		    PROCESS_PRESENCE_ABSENT) != 0)
		return -1;
#endif
	if (firmware_update_snapshot_shadowsocks_service(snapshot) != 0)
		return -1;
#if defined(APP_SHADOWSOCKS)
	if (firmware_update_snapshot_background_daemon(
			snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL,
			"ss-tunnel") != 0)
		return -1;
#else
	if (firmware_update_service_snapshot_record(
			snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL,
			PROCESS_PRESENCE_ABSENT) != 0)
		return -1;
#endif
#if defined(APP_TTYD)
	if (firmware_update_snapshot_background_daemon(
		    snapshot, FIRMWARE_UPDATE_SERVICE_TTYD, "ttyd") != 0)
		return -1;
#else
	if (firmware_update_service_snapshot_record(
		    snapshot, FIRMWARE_UPDATE_SERVICE_TTYD,
		    PROCESS_PRESENCE_ABSENT) != 0)
		return -1;
#endif
#if defined(APP_ZEROTIER)
	if (firmware_update_snapshot_background_daemon(
		    snapshot, FIRMWARE_UPDATE_SERVICE_ZEROTIER,
		    "zerotier-one") != 0)
		return -1;
#else
	if (firmware_update_service_snapshot_record(
		    snapshot, FIRMWARE_UPDATE_SERVICE_ZEROTIER,
		    PROCESS_PRESENCE_ABSENT) != 0)
		return -1;
#endif

	if (firmware_update_snapshot_frp_service(snapshot) != 0 ||
	    firmware_update_snapshot_ddnsto_service(snapshot) != 0 ||
	    firmware_update_snapshot_sqm_service(snapshot) != 0 ||
	    firmware_update_snapshot_aliddns_service(snapshot) != 0 ||
	    firmware_update_snapshot_wireguard_service(snapshot) != 0 ||
	    firmware_update_snapshot_aldriver_service(snapshot) != 0 ||
	    firmware_update_snapshot_eapol_service(snapshot) != 0 ||
	    firmware_update_snapshot_iptv_service(snapshot) != 0 ||
	    firmware_update_snapshot_usb_printer_service(snapshot) != 0 ||
	    firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_PPPOE_RELAY, "pppoe-relay") != 0 ||
	    firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_8021X_RT, "rtinicapd") != 0 ||
	    firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_8021X_WL, "rt2860apd") != 0 ||
	    firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_LANAUTH, "lanauth") != 0 ||
	    firmware_update_snapshot_background_daemon(snapshot,
			FIRMWARE_UPDATE_SERVICE_UPNP, "miniupnpd") != 0)
		return -1;

	/* VPN endpoints are torn down before background services; snapshot both now. */
	if (firmware_update_snapshot_vpn_service(
		    snapshot, FIRMWARE_UPDATE_SERVICE_VPN_SERVER,
		    firmware_update_vpn_server_presence, "VPN server") != 0 ||
	    firmware_update_snapshot_vpn_service(
		    snapshot, FIRMWARE_UPDATE_SERVICE_VPN_CLIENT,
		    firmware_update_vpn_client_presence, "VPN client") != 0)
		return -1;

	if (!firmware_update_service_snapshot_complete(snapshot)) {
		errno = EIO;
		return -1;
	}
	return 0;
}


typedef int (*firmware_update_service_start_fn)(void);



static int
firmware_update_start_adbyby(void)
{
#if defined(APP_ADBYBY)
	/* Reuse the same firewall-gated entry point as runtime starts. */
	return start_adbyby();
#else
	return 0;
#endif
}

static int
firmware_update_start_adguardhome(void)
{
#if defined(APP_ADGUARDHOME)
	/* Reuse the checked service entry point; the direct script path bypasses the firewall gate. */
	return start_adguardhome();
#else
	return 0;
#endif
}

static int
firmware_update_start_detect_internet(void)
{
	return notify_run_detect_internet(0);
}

static int
firmware_update_start_networkmap(void)
{
	return start_networkmap(0);
}

static int
firmware_update_start_pppoe_relay(void)
{
	return set_passthrough_pppoe(1);
}

static int
firmware_update_start_frp(void)
{
#if defined(APP_FRP)
	enum process_presence presence;
	int scan_error = 0, start_status;

	/* Use the same PID1 service gate as boot and runtime FRP restarts. */
	errno = 0;
	start_status = start_frp();
	if (start_status != 0) {
		if (errno == 0)
			errno = start_status;
		return start_status;
	}

	/* A successful script exit is insufficient when both roles are disabled. */
	presence = firmware_update_frp_process_presence(&scan_error);
	if (presence != PROCESS_PRESENCE_RUNNING) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		return scan_error;
	}
	return 0;

#else
	/* FRP is optional; this image has no start_frp() symbol. */
	return 0;
#endif
}

static int
firmware_update_start_ddnsto(void)
{
	enum process_presence presence;
	int wait_status, wait_errno, scan_error = 0, start_status;

	errno = 0;
	wait_status = system("/usr/bin/ddnsto.sh start");
	wait_errno = errno;
	start_status = rc_service_system_command_status(wait_status, wait_errno);
	if (start_status != 0) {
		errno = start_status;
		return start_status;
	}

	/* A disabled NVRAM selector may make the launcher a no-op. */
	presence = firmware_update_ddnsto_process_presence(&scan_error);
	if (presence != PROCESS_PRESENCE_RUNNING) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		return scan_error;
	}
	return 0;
}


static int
firmware_update_start_sqm(void)
{
#if defined(APP_SQM)
	enum process_presence presence;
	int scan_error = 0;
	int start_status;

	errno = 0;
	start_status = start_sqm();
	if (start_status != 0) {
		if (errno <= 0)
			errno = EIO;
		return start_status;
	}
	presence = firmware_update_sqm_process_presence(&scan_error);
	if (presence != PROCESS_PRESENCE_RUNNING) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		return scan_error;
	}
	return 0;
#else
	return 0;
#endif
}

static int
firmware_update_start_aliddns(void)
{
#if defined(APP_ALIDDNS)
	enum process_presence presence;
	int scan_error = 0;
	int start_status, start_errno, status;

	/* Preserve the service's checked NVRAM gate and launcher result. */
	errno = 0;
	start_status = start_aliddns();
	start_errno = errno;
	presence = firmware_update_aliddns_process_presence(&scan_error);
	status = firmware_update_service_restore_postcondition_status(
		start_status, presence, scan_error);
	if (status != 0) {
		if (start_status != 0)
			errno = start_errno > 0 ? start_errno : EIO;
		else
			errno = scan_error > 0 ? scan_error : EIO;
	}
	return status;
#else
	return 0;
#endif
}

static int
firmware_update_start_aldriver(void)
{
#if defined(APP_ALDRIVER)
	enum process_presence presence;
	int scan_error = 0, start_status;

	/* Reuse the checked service entry point instead of bypassing its firewall gate. */
	errno = 0;
	start_status = start_aldriver();
	if (start_status != 0) {
		if (errno <= 0)
			errno = start_status > 0 ? start_status : EIO;
		return start_status;
	}

	/* A successful launcher result does not prove that HTTP readiness completed. */
	presence = firmware_update_aldriver_process_presence(&scan_error);
	if (presence != PROCESS_PRESENCE_RUNNING) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		return scan_error;
	}
	return 0;
#else
	return 0;
#endif
}

#if defined(APP_SHADOWSOCKS)
static int
firmware_update_start_shadowsocks(void)
{
	enum process_presence presence;
	int scan_error = 0, status;

	/* Keep the checked ss_enable gate; normalize only the documented
	 * no-global-node result when all required startup stages succeeded. */
	status = start_ss_for_firmware_restore();
	if (status != 0)
		return status;
	presence = firmware_update_shadowsocks_process_presence(&scan_error);
	if (presence != PROCESS_PRESENCE_RUNNING) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		return scan_error;
	}
	return 0;
}
#endif


static int
firmware_update_start_iappd(void)
{
	enum process_presence presence;
	int wait_status, wait_errno, scan_error = 0, start_status;

	errno = 0;
	wait_status = system("/usr/bin/iappd.sh start");
	wait_errno = errno;
	start_status = rc_service_system_command_status(wait_status, wait_errno);
	if (start_status != 0) {
		errno = start_status;
		return start_status;
	}
	presence = firmware_update_iappd_process_presence(&scan_error);
	if (presence != PROCESS_PRESENCE_RUNNING) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		return scan_error;
	}
	return 0;
}

static void
firmware_update_restore_one_service(
	const struct firmware_update_service_snapshot *snapshot,
	enum firmware_update_service_slot slot, const char *process_name,
	firmware_update_service_start_fn start_service)
{
	struct process_snapshot current;
	enum process_presence presence;
	int scan_error, start_status, restore_status;

	enum firmware_update_service_restore_action action;

	/* A partial stop may have left the daemon alive; never launch a duplicate. */
	presence = process_inventory_scan(process_name, &current);
	scan_error = current.error;
	process_snapshot_release(&current);
	action = firmware_update_service_restore_action(snapshot, slot, presence);
	if (action == FIRMWARE_UPDATE_RESTORE_SKIP)
		return;
	if (action == FIRMWARE_UPDATE_RESTORE_UNKNOWN || !start_service) {
		if (scan_error <= 0)
			scan_error = EIO;
		logmessage(LOGNAME,
			   "firmware update rollback cannot safely restore %s (state=%d, errno=%d)",
			   process_name, presence, scan_error);
		return;
	}

	errno = 0;
	start_status = start_service();

	/*
	 * A successful launcher exit is not proof that the daemon survived
	 * startup. Re-scan unconditionally; also accept concurrent recovery
	 * when the launcher returned an error but the original process is live.
	 */
	presence = process_inventory_scan(process_name, &current);
	scan_error = current.error;
	process_snapshot_release(&current);
	restore_status = firmware_update_service_restore_postcondition_status(
		start_status, presence, scan_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore %s (start=%d, state=%d, scan_error=%d, status=%d)",
			   process_name, start_status, presence, scan_error, restore_status);
}

static void
firmware_update_restore_vpn_service(
	const struct firmware_update_service_snapshot *snapshot,
	enum firmware_update_service_slot slot,
	firmware_update_vpn_presence_fn read_presence,
	firmware_update_service_start_fn start_service, const char *service_name)
{
	enum process_presence presence;
	enum firmware_update_service_restore_action action;
	int scan_error = 0, verify_error = 0, status, restore_status;

	if (!firmware_update_service_snapshot_complete(snapshot) ||
	    !firmware_update_service_should_restore(snapshot, slot))
		return;
	presence = read_presence(&scan_error);
	action = firmware_update_service_restore_action(snapshot, slot, presence);
	if (action == FIRMWARE_UPDATE_RESTORE_SKIP)
		return;
	if (action == FIRMWARE_UPDATE_RESTORE_UNKNOWN) {
		if (scan_error <= 0)
			scan_error = EIO;
		logmessage(LOGNAME,
			   "firmware update rollback cannot safely restore %s (state=%d, errno=%d)",
			   service_name, presence, scan_error);
		return;
	}

	errno = 0;
	status = start_service();
	/* A zero launcher status is insufficient without a live VPN postcondition. */
	presence = read_presence(&verify_error);
	restore_status = firmware_update_service_restore_postcondition_status(
		status, presence, verify_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore %s (start=%d, state=%d, scan_error=%d, status=%d)",
			   service_name, status, presence, verify_error, restore_status);
}



static void
firmware_update_restore_iptv_service(
	const struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence members[] = {
		PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_UNKNOWN,
		PROCESS_PRESENCE_UNKNOWN, PROCESS_PRESENCE_UNKNOWN
	};
	enum firmware_update_service_restore_action action;
	enum process_presence restored_presence;
	int scan_error, is_ap_mode, mode_status, status, restore_status;

	if (!firmware_update_service_snapshot_complete(snapshot) ||
	    !firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_IPTV))
		return;

	scan_error = iptv_proxy_daemon_group_snapshot_status(
		members, sizeof(members) / sizeof(members[0]));
	if (scan_error != 0) {
		if (scan_error <= 0)
			scan_error = EIO;
		logmessage(LOGNAME,
			   "firmware update rollback cannot inspect IPTV proxy group (errno=%d); refusing group restart",
			   scan_error);
		return;
	}

	action = firmware_update_iptv_restore_action(
		snapshot, members, sizeof(members) / sizeof(members[0]));
	if (action == FIRMWARE_UPDATE_RESTORE_SKIP)
		return;
	if (action == FIRMWARE_UPDATE_RESTORE_UNKNOWN) {
		logmessage(LOGNAME,
			   "firmware update rollback cannot safely restore IPTV proxy group");
		return;
	}

	/* Use the normal router/AP IPTV orchestration and its checked settings. */
	mode_status = get_ap_mode_status(&is_ap_mode);
	if (mode_status != 0) {
		errno = mode_status;
		logmessage(LOGNAME,
			   "firmware update rollback skipped IPTV restart: cannot verify router/AP mode (status=%d)",
			   mode_status);
		return;
	}
	errno = 0;
	status = restart_iptv(is_ap_mode);

	/*
	 * The restart path owns the lifecycle lock for its transition. Reacquire
	 * it for a coherent postcondition snapshot so a DHCP callback cannot make
	 * the verifier combine pre- and post-transition process generations.
	 */
	scan_error = iptv_proxy_daemon_group_snapshot_status(
		members, sizeof(members) / sizeof(members[0]));
	restored_presence = firmware_update_service_group_snapshot_presence(
		members, sizeof(members) / sizeof(members[0]));
	restore_status = firmware_update_service_restore_group_postcondition_status(
		status, restored_presence, scan_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore IPTV proxy group (start=%d, state=%d, scan_error=%d, status=%d)",
			   status, restored_presence, scan_error, restore_status);
}

static void
firmware_update_restore_usb_printer_service(
	const struct firmware_update_service_snapshot *snapshot)
{
	int status;
#if defined(USE_USB_SUPPORT)
	enum process_presence device_presence, daemon_presence;
	char dev_lp[16];
	size_t i;
	int device_exists, device_status, group_presence;
	int presence_status, scan_error = 0, restore_status;
#endif

	if (!firmware_update_service_snapshot_complete(snapshot) ||
	    !firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_USB_PRINTER))
		return;

#if defined(USE_USB_SUPPORT)
	/*
	 * The group restart first verifies all old printer children are stopped,
	 * then re-enumerates connected devices and applies the current NVRAM gates.
	 */
	errno = 0;
	status = try_start_usb_printer_spoolers();

	/*
	 * Printers can be unplugged while firmware is being written. Do not
	 * report a missing spooler when no USB printer device remains, but do
	 * require a live daemon group whenever a device is still attached.
	 */
	device_presence = PROCESS_PRESENCE_ABSENT;
	for (i = 0; i < 10; i++) {
		sprintf(dev_lp, "/dev/usb/lp%lu", (unsigned long)i);
		device_exists = 0;
		device_status = check_if_dev_exist_status(dev_lp, &device_exists);
		if (device_status != 0) {
			scan_error = device_status > 0 ? device_status :
				(errno > 0 ? errno : EIO);
			device_presence = PROCESS_PRESENCE_UNKNOWN;
			break;
		}
		if (device_exists)
			device_presence = PROCESS_PRESENCE_RUNNING;
	}

	daemon_presence = PROCESS_PRESENCE_ABSENT;
	if (device_presence == PROCESS_PRESENCE_RUNNING) {
		presence_status =
			usb_printer_daemon_group_presence_status(&group_presence);
		if (presence_status != 0) {
			scan_error = presence_status;
			daemon_presence = PROCESS_PRESENCE_UNKNOWN;
		} else {
			daemon_presence = (enum process_presence)group_presence;
		}
	}

	restore_status = firmware_update_usb_printer_restore_postcondition_status(
		status, device_presence, daemon_presence, scan_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore USB printer spoolers (start=%d, device=%d, daemons=%d, scan_error=%d, status=%d)",
			   status, device_presence, daemon_presence, scan_error, restore_status);
#else
	status = 0;
	(void)status;
#endif
}

static void
firmware_update_restore_eapol_service(
	const struct firmware_update_service_snapshot *snapshot)
{
	struct process_snapshot supplicant, cli;
	enum process_presence supplicant_presence, cli_presence, restored_presence;
	enum firmware_update_service_restore_action action;
	int supplicant_error, cli_error, scan_error, status, restore_status;

	if (!firmware_update_service_snapshot_complete(snapshot) ||
	    !firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_EAPOL))
		return;

	memset(&supplicant, 0, sizeof(supplicant));
	supplicant_presence = process_inventory_scan(
		"wpa_supplicant", &supplicant);
	supplicant_error = supplicant.error;
	process_snapshot_release(&supplicant);

	memset(&cli, 0, sizeof(cli));
	cli_presence = process_inventory_scan("wpa_cli", &cli);
	cli_error = cli.error;
	process_snapshot_release(&cli);

	action = firmware_update_eapol_restore_action(
		snapshot, supplicant_presence, cli_presence);
	if (action == FIRMWARE_UPDATE_RESTORE_SKIP)
		return;
	if (action == FIRMWARE_UPDATE_RESTORE_UNKNOWN) {
		scan_error = supplicant_presence == PROCESS_PRESENCE_UNKNOWN ?
			supplicant_error : cli_error;
		if (scan_error <= 0)
			scan_error = EIO;
		logmessage(LOGNAME,
			   "firmware update rollback cannot safely restore EAPOL pair (wpa_supplicant=%d, wpa_cli=%d, errno=%d)",
			   supplicant_presence, cli_presence, scan_error);
		return;
	}

	/* start_auth_eapol() stops and recreates the pair as one managed unit. */
	errno = 0;
	status = start_auth_eapol_if_configured();

	/* Re-scan both members: the pair is restored only when both are live. */
	memset(&supplicant, 0, sizeof(supplicant));
	supplicant_presence = process_inventory_scan(
		"wpa_supplicant", &supplicant);
	supplicant_error = supplicant.error;
	process_snapshot_release(&supplicant);

	memset(&cli, 0, sizeof(cli));
	cli_presence = process_inventory_scan("wpa_cli", &cli);
	cli_error = cli.error;
	process_snapshot_release(&cli);
	restored_presence = firmware_update_eapol_snapshot_presence(
		supplicant_presence, cli_presence);
	scan_error = supplicant_presence == PROCESS_PRESENCE_UNKNOWN ?
		supplicant_error : cli_error;
	restore_status = firmware_update_service_restore_postcondition_status(
		status, restored_presence, scan_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore EAPOL authentication (start=%d, supplicant=%d, wpa_cli=%d, scan_error=%d, status=%d)",
			   status, supplicant_presence, cli_presence, scan_error, restore_status);
}

static void
firmware_update_restore_frp_service(
	const struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	enum firmware_update_service_restore_action action;
	int scan_error = 0, verify_error = 0, status, restore_status;

	if (!firmware_update_service_snapshot_complete(snapshot) ||
	    !firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_FRP))
		return;

	presence = firmware_update_frp_process_presence(&scan_error);
	action = firmware_update_service_restore_action(
		snapshot, FIRMWARE_UPDATE_SERVICE_FRP, presence);
	if (action == FIRMWARE_UPDATE_RESTORE_SKIP)
		return;
	if (action == FIRMWARE_UPDATE_RESTORE_UNKNOWN) {
		if (scan_error <= 0)
			scan_error = EIO;
		logmessage(LOGNAME,
			   "firmware update rollback cannot safely restore FRP daemon group (errno=%d)",
			   scan_error);
		return;
	}

	/* The launcher applies current per-role NVRAM gates and its lifecycle lock. */
	errno = 0;
	status = firmware_update_start_frp();
	/* Verify that the launcher actually restored the previously-live service. */
	presence = firmware_update_frp_process_presence(&verify_error);
	restore_status = firmware_update_service_restore_group_postcondition_status(
		status, presence, verify_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore FRP daemon group (start=%d, state=%d, scan_error=%d, status=%d)",
			   status, presence, verify_error, restore_status);
}

static void
firmware_update_restore_iappd_service(
	const struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	enum firmware_update_service_restore_action action;
	int scan_error = 0, verify_error = 0, status, restore_status;

	if (!firmware_update_service_snapshot_complete(snapshot) ||
	    !firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_IAPPD))
		return;
	presence = firmware_update_iappd_process_presence(&scan_error);
	action = firmware_update_service_restore_action(
		snapshot, FIRMWARE_UPDATE_SERVICE_IAPPD, presence);
	if (action == FIRMWARE_UPDATE_RESTORE_SKIP)
		return;
	if (action == FIRMWARE_UPDATE_RESTORE_UNKNOWN) {
		if (scan_error <= 0)
			scan_error = EIO;
		logmessage(LOGNAME,
			   "firmware update rollback cannot safely restore Ralink IAPP daemon (errno=%d)",
			   scan_error);
		return;
	}
	/* The normal launcher rechecks process identity and reconciles firewall rules. */
	errno = 0;
	status = firmware_update_start_iappd();
	/* Verify that the launcher actually restored the previously-live service. */
	presence = firmware_update_iappd_process_presence(&verify_error);
	restore_status = firmware_update_service_restore_postcondition_status(
		status, presence, verify_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore Ralink IAPP daemon (start=%d, state=%d, scan_error=%d, status=%d)",
			   status, presence, verify_error, restore_status);
}

static void
firmware_update_restore_ddnsto_service(
	const struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	enum firmware_update_service_restore_action action;
	int scan_error = 0, verify_error = 0, status, restore_status;

	if (!firmware_update_service_snapshot_complete(snapshot) ||
	    !firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_DDNSTO))
		return;

	presence = firmware_update_ddnsto_process_presence(&scan_error);
	action = firmware_update_service_restore_action(
		snapshot, FIRMWARE_UPDATE_SERVICE_DDNSTO, presence);
	if (action == FIRMWARE_UPDATE_RESTORE_SKIP)
		return;
	if (action == FIRMWARE_UPDATE_RESTORE_UNKNOWN) {
		if (scan_error <= 0)
			scan_error = EIO;
		logmessage(LOGNAME,
			   "firmware update rollback cannot safely restore DDNSTO daemon (errno=%d)",
			   scan_error);
		return;
	}

	/* The launcher validates NVRAM and serializes its complete start action. */
	errno = 0;
	status = firmware_update_start_ddnsto();
	/* Verify that the launcher actually restored the previously-live service. */
	presence = firmware_update_ddnsto_process_presence(&verify_error);
	restore_status = firmware_update_service_restore_postcondition_status(
		status, presence, verify_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore DDNSTO daemon (start=%d, state=%d, scan_error=%d, status=%d)",
			   status, presence, verify_error, restore_status);
}

#if defined(APP_WIREGUARD)
static int
firmware_update_start_wireguard(void)
{
	enum process_presence presence;
	int scan_error = 0, start_status;

	start_status = start_wireguard();
	if (start_status != 0)
		return start_status;
	presence = firmware_update_wireguard_process_presence(&scan_error);
	if (presence != PROCESS_PRESENCE_RUNNING) {
		if (scan_error <= 0)
			scan_error = EIO;
		errno = scan_error;
		return scan_error;
	}
	return 0;
}
#endif


static void
firmware_update_restore_sqm_service(
	const struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	enum firmware_update_service_restore_action action;
	int scan_error = 0, verify_error = 0, status, restore_status;

	if (!firmware_update_service_snapshot_complete(snapshot) ||
	    !firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_SQM))
		return;

	presence = firmware_update_sqm_process_presence(&scan_error);
	action = firmware_update_service_restore_action(
		snapshot, FIRMWARE_UPDATE_SERVICE_SQM, presence);
	if (action == FIRMWARE_UPDATE_RESTORE_SKIP)
		return;
	if (action == FIRMWARE_UPDATE_RESTORE_UNKNOWN) {
		if (scan_error <= 0)
			scan_error = EIO;
		logmessage(LOGNAME,
			   "firmware update rollback cannot safely restore SQM qdisc state (errno=%d)",
			   scan_error);
		return;
	}

	/* start_sqm() preserves the existing checked sqm_enable/NVRAM gate. */
	errno = 0;
	status = firmware_update_start_sqm();
	/* Verify that the launcher actually restored the previously-live service. */
	presence = firmware_update_sqm_process_presence(&verify_error);
	restore_status = firmware_update_service_restore_postcondition_status(
		status, presence, verify_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore SQM qdisc state (start=%d, state=%d, scan_error=%d, status=%d)",
			   status, presence, verify_error, restore_status);
}

static void
firmware_update_restore_aliddns_service(
	const struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	enum firmware_update_service_restore_action action;
	int scan_error = 0, verify_error = 0, status, restore_status;

	if (!firmware_update_service_snapshot_complete(snapshot) ||
	    !firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_ALIDDNS))
		return;

	presence = firmware_update_aliddns_process_presence(&scan_error);
	action = firmware_update_service_restore_action(
		snapshot, FIRMWARE_UPDATE_SERVICE_ALIDDNS, presence);
	if (action == FIRMWARE_UPDATE_RESTORE_SKIP)
		return;
	if (action == FIRMWARE_UPDATE_RESTORE_UNKNOWN) {
		if (scan_error <= 0)
			scan_error = EIO;
		logmessage(LOGNAME,
			   "firmware update rollback cannot safely restore AliDDNS keeper (errno=%d)",
			   scan_error);
		return;
	}

	/* start_aliddns() owns the normal checked NVRAM enable gate. */
	errno = 0;
	status = firmware_update_start_aliddns();
	/* Verify that the launcher actually restored the previously-live service. */
	presence = firmware_update_aliddns_process_presence(&verify_error);
	restore_status = firmware_update_service_restore_postcondition_status(
		status, presence, verify_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore AliDDNS keeper (start=%d, state=%d, scan_error=%d, status=%d)",
			   status, presence, verify_error, restore_status);
}

static void
firmware_update_restore_wireguard_service(
	const struct firmware_update_service_snapshot *snapshot)
{
#if defined(APP_WIREGUARD)
	enum process_presence presence;
	enum firmware_update_service_restore_action action;
	int scan_error = 0, verify_error = 0, status, restore_status;

	if (!firmware_update_service_snapshot_complete(snapshot) ||
	    !firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_WIREGUARD))
		return;
	presence = firmware_update_wireguard_process_presence(&scan_error);
	action = firmware_update_service_restore_action(
		snapshot, FIRMWARE_UPDATE_SERVICE_WIREGUARD, presence);
	if (action == FIRMWARE_UPDATE_RESTORE_SKIP)
		return;
	if (action == FIRMWARE_UPDATE_RESTORE_UNKNOWN) {
		if (scan_error <= 0)
			scan_error = EIO;
		logmessage(LOGNAME,
			   "firmware update rollback cannot safely restore WireGuard (errno=%d)",
			   scan_error);
		return;
	}
	/* Reuse the normal NVRAM enable gate and verify the managed wg0 interface. */
	errno = 0;
	status = firmware_update_start_wireguard();
	/* Verify that the launcher actually restored the previously-live service. */
	presence = firmware_update_wireguard_process_presence(&verify_error);
	restore_status = firmware_update_service_restore_postcondition_status(
		status, presence, verify_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore WireGuard (start=%d, state=%d, scan_error=%d, status=%d)",
			   status, presence, verify_error, restore_status);
#else
	(void)snapshot;
#endif
}

static void
firmware_update_restore_aldriver_service(
	const struct firmware_update_service_snapshot *snapshot)
{
	enum process_presence presence;
	enum firmware_update_service_restore_action action;
	int scan_error = 0, verify_error = 0, status, restore_status;

	if (!firmware_update_service_snapshot_complete(snapshot) ||
	    !firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_ALDRIVER))
		return;

	presence = firmware_update_aldriver_process_presence(&scan_error);
	action = firmware_update_service_restore_action(
		snapshot, FIRMWARE_UPDATE_SERVICE_ALDRIVER, presence);
	if (action == FIRMWARE_UPDATE_RESTORE_SKIP)
		return;
	if (action == FIRMWARE_UPDATE_RESTORE_UNKNOWN) {
		if (scan_error <= 0)
			scan_error = EIO;
		logmessage(LOGNAME,
			   "firmware update rollback cannot safely restore AliyunDrive WebDAV (errno=%d)",
			   scan_error);
		return;
	}

	/* Use the normal launcher for current NVRAM gates, locking and readiness. */
	errno = 0;
	status = firmware_update_start_aldriver();
	/* Verify that the launcher actually restored the previously-live service. */
	presence = firmware_update_aldriver_process_presence(&verify_error);
	restore_status = firmware_update_service_restore_postcondition_status(
		status, presence, verify_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore AliyunDrive WebDAV (start=%d, state=%d, scan_error=%d, status=%d)",
			   status, presence, verify_error, restore_status);
}

static void
firmware_update_restore_shadowsocks_service(
	const struct firmware_update_service_snapshot *snapshot)
{
#if defined(APP_SHADOWSOCKS)
	enum process_presence presence;
	enum firmware_update_service_restore_action action;
	int scan_error = 0, verify_error = 0, status, restore_status;

	if (!firmware_update_service_snapshot_complete(snapshot) ||
	    !firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS))
		return;

	presence = firmware_update_shadowsocks_process_presence(&scan_error);
	action = firmware_update_service_restore_action(
		snapshot, FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS, presence);
	if (action == FIRMWARE_UPDATE_RESTORE_SKIP)
		return;
	if (action == FIRMWARE_UPDATE_RESTORE_UNKNOWN) {
		if (scan_error <= 0)
			scan_error = EIO;
		logmessage(LOGNAME,
			   "firmware update rollback cannot safely restore Shadowsocks proxy group (errno=%d)",
			   scan_error);
		return;
	}

	errno = 0;
	status = firmware_update_start_shadowsocks();
	/* Verify that the launcher actually restored the previously-live service. */
	presence = firmware_update_shadowsocks_process_presence(&verify_error);
	restore_status = firmware_update_service_restore_group_postcondition_status(
		status, presence, verify_error);
	if (restore_status != 0)
		logmessage(LOGNAME,
			   "firmware update abort could not restore Shadowsocks proxy group (start=%d, state=%d, scan_error=%d, status=%d)",
			   status, presence, verify_error, restore_status);
#else
	(void)snapshot;
#endif
}

static void
firmware_update_restore_background_services(
	const struct firmware_update_service_snapshot *snapshot)
{
	enum firmware_update_service_slot order[FIRMWARE_UPDATE_SERVICE_COUNT];
	firmware_update_service_start_fn start_service;
	const char *process_name;
	size_t count, i;
	int saved_errno = errno;

	count = firmware_update_service_restore_order(
		snapshot, order, FIRMWARE_UPDATE_SERVICE_COUNT);
	if (!firmware_update_service_snapshot_complete(snapshot)) {
		logmessage(LOGNAME,
			   "firmware update rollback skipped: service snapshot is incomplete");
		errno = saved_errno;
		return;
	}

	for (i = 0; i < count; i++) {
		if (order[i] == FIRMWARE_UPDATE_SERVICE_VPN_SERVER) {
			/*
			 * Re-enter the normal VPN lifecycle transaction so rollback
			 * reapplies and verifies firewall/WAN authorization before the
			 * remote-facing listener is exposed.
			 */
			firmware_update_restore_vpn_service(
				snapshot, order[i], firmware_update_vpn_server_presence,
				restart_vpn_server, "VPN server");
			continue;
		}
		if (order[i] == FIRMWARE_UPDATE_SERVICE_VPN_CLIENT) {
			firmware_update_restore_vpn_service(
				snapshot, order[i], firmware_update_vpn_client_presence,
				start_vpn_client, "VPN client");
			continue;
		}
		if (order[i] == FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS) {
			firmware_update_restore_shadowsocks_service(snapshot);
			continue;
		}
		if (order[i] == FIRMWARE_UPDATE_SERVICE_WIREGUARD) {
			firmware_update_restore_wireguard_service(snapshot);
			continue;
		}
		if (order[i] == FIRMWARE_UPDATE_SERVICE_IAPPD) {
			firmware_update_restore_iappd_service(snapshot);
			continue;
		}
		if (order[i] == FIRMWARE_UPDATE_SERVICE_FRP) {
			firmware_update_restore_frp_service(snapshot);
			continue;
		}
		if (order[i] == FIRMWARE_UPDATE_SERVICE_ALIDDNS) {
			firmware_update_restore_aliddns_service(snapshot);
			continue;
		}
		if (order[i] == FIRMWARE_UPDATE_SERVICE_SQM) {
			firmware_update_restore_sqm_service(snapshot);
			continue;
		}
		if (order[i] == FIRMWARE_UPDATE_SERVICE_DDNSTO) {
			firmware_update_restore_ddnsto_service(snapshot);
			continue;
		}
		if (order[i] == FIRMWARE_UPDATE_SERVICE_ALDRIVER) {
			firmware_update_restore_aldriver_service(snapshot);
			continue;
		}
		if (order[i] == FIRMWARE_UPDATE_SERVICE_EAPOL) {
			firmware_update_restore_eapol_service(snapshot);
			continue;
		}
		if (order[i] == FIRMWARE_UPDATE_SERVICE_IPTV) {
			firmware_update_restore_iptv_service(snapshot);
			continue;
		}
		if (order[i] == FIRMWARE_UPDATE_SERVICE_USB_PRINTER) {
			firmware_update_restore_usb_printer_service(snapshot);
			continue;
		}
		process_name = NULL;
		start_service = NULL;
		switch (order[i]) {
		case FIRMWARE_UPDATE_SERVICE_PPPOE_RELAY:
			process_name = "pppoe-relay";
			start_service = firmware_update_start_pppoe_relay;
			break;
		case FIRMWARE_UPDATE_SERVICE_8021X_RT:
			process_name = "rtinicapd";
			start_service = start_8021x_rt;
			break;
		case FIRMWARE_UPDATE_SERVICE_8021X_WL:
			process_name = "rt2860apd";
			start_service = start_8021x_wl;
			break;
		case FIRMWARE_UPDATE_SERVICE_LANAUTH:
			process_name = "lanauth";
			start_service = start_auth_kabinet_if_configured;
			break;
		case FIRMWARE_UPDATE_SERVICE_CROND:
			process_name = "crond";
			start_service = start_crond;
			break;
		case FIRMWARE_UPDATE_SERVICE_INFOSVR:
			process_name = "infosvr";
			start_service = start_infosvr;
			break;
		case FIRMWARE_UPDATE_SERVICE_RSTATS:
			process_name = "rstats";
			start_service = start_rstats;
			break;
		case FIRMWARE_UPDATE_SERVICE_DETECT_INTERNET:
			process_name = "detect_internet";
			start_service = firmware_update_start_detect_internet;
			break;
		case FIRMWARE_UPDATE_SERVICE_LLTD:
			process_name = "lld2d";
			start_service = start_lltd;
			break;
		case FIRMWARE_UPDATE_SERVICE_NETWORKMAP:
			process_name = "networkmap";
			start_service = firmware_update_start_networkmap;
			break;
		case FIRMWARE_UPDATE_SERVICE_TTYD:
			process_name = "ttyd";
#if defined(APP_TTYD)
			start_service = start_ttyd;
#endif
			break;
		case FIRMWARE_UPDATE_SERVICE_SHADOWSOCKS_TUNNEL:
			process_name = "ss-tunnel";
#if defined(APP_SHADOWSOCKS)
			start_service = start_ss_tunnel;
#endif
			break;
		case FIRMWARE_UPDATE_SERVICE_ADBYBY:
			process_name = "adbyby";
			start_service = firmware_update_start_adbyby;
			break;
		case FIRMWARE_UPDATE_SERVICE_SMARTDNS:
			process_name = "smartdns";
#if defined(APP_SMARTDNS)
			start_service = start_smartdns;
#endif
			break;
		case FIRMWARE_UPDATE_SERVICE_ZEROTIER:
			process_name = "zerotier-one";
#if defined(APP_ZEROTIER)
			start_service = start_zerotier;
#endif
			break;
		case FIRMWARE_UPDATE_SERVICE_ADGUARDHOME:
			process_name = "AdGuardHome";
			start_service = firmware_update_start_adguardhome;
			break;
		case FIRMWARE_UPDATE_SERVICE_DNS_FORWARDER:
			process_name = "dns-forwarder";
#if defined(APP_DNSFORWARDER)
			start_service = start_dnsforwarder;
#endif
			break;
		case FIRMWARE_UPDATE_SERVICE_IPERF3:
			process_name = "iperf3";
#if defined(APP_IPERF3)
			start_service = start_iperf3;
#endif
			break;
		case FIRMWARE_UPDATE_SERVICE_VLMCSD:
			process_name = "vlmcsd";
#if defined(APP_VLMCSD)
			start_service = start_vlmcsd;
#endif
			break;
		case FIRMWARE_UPDATE_SERVICE_MENTOHUST:
			process_name = "bin_mentohust";
#if defined(APP_MENTOHUST)
			start_service = start_mentohust;
#endif
			break;
		case FIRMWARE_UPDATE_SERVICE_SCUTCLIENT:
			process_name = "bin_scutclient";
#if defined(APP_SCUT)
			start_service = start_scutclient;
#endif
			break;
		case FIRMWARE_UPDATE_SERVICE_UPNP:
			process_name = "miniupnpd";
			/* Rebuild firewall pinholes before restoring the WAN-facing daemon. */
			start_service = restart_upnp;
			break;
		default:
			logmessage(LOGNAME,
				   "firmware update rollback ignored invalid service slot %d",
				   order[i]);
			continue;
		}
		firmware_update_restore_one_service(
			snapshot, order[i], process_name, start_service);
	}
#if defined(APP_VLMCSD)
	/*
	 * The firmware stop group leaves DNSMasq running. Rebuild its KMS SRV
	 * record only after every rollback start attempt, using live procfs state
	 * so a failed VLMCSD restore cannot leave a stale advertisement.
	 */
	if (firmware_update_service_should_restore(
		    snapshot, FIRMWARE_UPDATE_SERVICE_VLMCSD)) {
		int dns_refresh_status, dns_refresh_errno;

		errno = 0;
		dns_refresh_status = restart_dhcpd();
		dns_refresh_errno = errno;
		if (dns_refresh_status != 0)
			logmessage(LOGNAME,
				   "DNSMasq KMS discovery refresh after firmware-update service rollback failed (status=%d, errno=%d)",
				   dns_refresh_status,
				   dns_refresh_errno > 0 ? dns_refresh_errno :
				   (dns_refresh_status > 0 ? dns_refresh_status : EIO));
	}
#endif
	errno = saved_errno;
}

static void
firmware_update_restore_storage_devices(void *storage_snapshot)
{
#if defined (USE_STORAGE)
	int saved_errno = errno;
	int status, restore_errno;

	status = restore_storage_devices_after_firmware_update_abort(
		(const disk_info_t *)storage_snapshot);
	if (status != 0) {
		restore_errno = errno > 0 ? errno : EIO;
		logmessage(LOGNAME,
			   "firmware update abort could not restore removable storage (status=%d, errno=%d)",
			   status, restore_errno);
	}
	free_disk_data((disk_info_t *)storage_snapshot);
	errno = saved_errno;
#else
	(void)storage_snapshot;
#endif
}

static int
flash_firmware(void)
{
	const char *script_name = SCRIPT_SHUTDOWN;
	int lock_fd, lock_errno, stop_status = 0, release_status, release_errno, saved_errno = 0;
	int vpn_client_stop_status, vpn_server_stop_status;
	int pppoe_stop_status;
	int upnp_stop_status, service_stop_status;
	int storage_time_status, storage_mtd_status;
	int flash_status;
	int misc_stop_status;
	int vlmcsd_dns_stop_refresh_status = 0;
#if defined(APP_VLMCSD)
	int vlmcsd_dns_stop_refresh_errno = 0;
#endif
	int restore_detect_wan;
	void *storage_snapshot = NULL;
	struct firmware_update_service_snapshot background_services = { 0, 0 };

	/*
	 * Snapshot the WAN health monitor before any teardown. UNKNOWN is not
	 * equivalent to ABSENT: do not begin firmware shutdown when rollback
	 * cannot determine whether the monitor must be restored.
	 */
	{
		struct process_snapshot snapshot;
		enum process_presence presence;
		int scan_error;

		presence = process_inventory_scan("detect_wan", &snapshot);
		scan_error = snapshot.error;
		process_snapshot_release(&snapshot);
		if (presence == PROCESS_PRESENCE_UNKNOWN) {
			if (scan_error <= 0)
				scan_error = EIO;
			logmessage(LOGNAME,
				   "firmware update aborted: cannot snapshot WAN gateway ARP checker before teardown (status=%d)",
				   scan_error);
			errno = scan_error;
			return -1;
		}
		restore_detect_wan = (presence == PROCESS_PRESENCE_RUNNING);
	}

	/*
	 * VPN presence is part of the rollback snapshot. Acquire the lifecycle
	 * lock before reading endpoint configuration/process identities so a
	 * concurrent VPN start/stop cannot invalidate the snapshot before stop.
	 */
	lock_fd = vpn_server_lifecycle_lock_acquire();
	if (lock_fd < 0) {
		lock_errno = errno > 0 ? errno : EIO;
		logmessage(LOGNAME,
			   "firmware update aborted: cannot lock VPN server lifecycle (errno=%d)",
			   lock_errno);
		rc_service_lifecycle_restore_errno(lock_errno);
		return -1;
	}

	/*
	 * Snapshot background daemons before the first teardown action. UNKNOWN
	 * must abort here, while the router is still fully operational. If this
	 * preflight fails, release the VPN lock and preserve the primary error.
	 */
	if (firmware_update_snapshot_background_services(&background_services) != 0) {
		int snapshot_errno = errno > 0 ? errno : EIO;

		release_status = vpn_server_lifecycle_lock_release(lock_fd);
		release_errno = errno;
		if (release_status != 0) {
			if (release_errno <= 0)
				release_errno = EIO;
			logmessage(LOGNAME,
				   "firmware update cannot release VPN lifecycle lock after snapshot failure (errno=%d)",
				   release_errno);
		}
		errno = snapshot_errno;
		return -1;
	}

	/* Retain this same lock from the VPN snapshot through endpoint teardown. */
	/*
	 * Firmware flash must stop both VPN endpoints while holding the shared
	 * lifecycle lock. The public wrappers would reacquire and unlock this
	 * process-associated F_SETLK lock, so use their lock-owned entry points.
	 */
	errno = 0;
	vpn_client_stop_status = stop_vpn_client_under_lifecycle_lock();
	saved_errno = firmware_update_stop_first_errno(
		vpn_client_stop_status, errno, saved_errno);
	if (vpn_client_stop_status != 0 && stop_status == 0)
		stop_status = vpn_client_stop_status;
	errno = 0;
	vpn_server_stop_status = stop_vpn_server_under_lifecycle_lock();
	saved_errno = firmware_update_stop_first_errno(
		vpn_server_stop_status, errno, saved_errno);
	if (vpn_server_stop_status != 0 && stop_status == 0)
		stop_status = vpn_server_stop_status;
	errno = 0;
	release_status = vpn_server_lifecycle_lock_release(lock_fd);
	release_errno = errno;
	saved_errno = firmware_update_stop_first_errno(
		release_status, release_errno, saved_errno);
	if (release_status != 0) {
		if (release_errno <= 0)
			release_errno = EIO;
		logmessage(LOGNAME, "firmware update cannot release VPN server lifecycle lock (errno=%d)",
			   release_errno);
		if (stop_status == 0)
			stop_status = -1;
	}
	if (stop_status != 0) {
		logmessage(LOGNAME,
			   "firmware update aborted: VPN client/server endpoint stop incomplete (client=%d, server=%d, first errno=%d)",
			   vpn_client_stop_status, vpn_server_stop_status,
			   saved_errno ? saved_errno : EIO);
		firmware_update_restore_background_services(&background_services);
		rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO);
		return -1;
	}
	/*
	 * MiniUPnPd is owned by the LAN/WAN stop group, not stop_services().
	 * Firmware preparation does not run stop_services_lan_wan(), so stop it
	 * explicitly before configuration persistence and the irreversible flash.
	 */
	errno = 0;
	upnp_stop_status = stop_upnp();
	saved_errno = firmware_update_stop_first_errno(
		upnp_stop_status, errno, saved_errno);
	if (upnp_stop_status != 0) {
		logmessage(LOGNAME,
			   "firmware update aborted: MiniUPnPd did not stop (status=%d, first errno=%d)",
			   upnp_stop_status, saved_errno ? saved_errno : EIO);
	}
#if defined (USE_USB_SUPPORT)
	{
		int usb_stop_status;

		/*
		 * stop_services() also visits the printer daemons. Run the locked
		 * printer transaction first so it can snapshot the original members
		 * before the generic stop group sees them as already absent.
		 */
		errno = 0;
		usb_stop_status = stop_usb_printer_spoolers_with_rollback();
		saved_errno = firmware_update_stop_first_errno(
			usb_stop_status, errno, saved_errno);
		if (usb_stop_status != 0) {
			logmessage(LOGNAME,
				   "firmware update aborted: USB printer daemons did not stop (status=%d, first errno=%d)",
				   usb_stop_status, saved_errno ? saved_errno : EIO);
			firmware_update_restore_background_services(&background_services);
			rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO);
			return -1;
		}
	}
#endif
	/* Continue independent stop attempts, but retain the first failure. */
	errno = 0;
	service_stop_status = stop_services_without_usb_printer(0);
	saved_errno = firmware_update_stop_first_errno(
		service_stop_status, errno, saved_errno);
#if defined(APP_VLMCSD)
	/* stop_services() stops VLMCSD but leaves DNSMasq running. */
	if (service_stop_status == 0 &&
	    firmware_update_service_should_restore(
		    &background_services, FIRMWARE_UPDATE_SERVICE_VLMCSD)) {
		errno = 0;
		vlmcsd_dns_stop_refresh_status = restart_dhcpd();
		vlmcsd_dns_stop_refresh_errno = errno;
		saved_errno = firmware_update_stop_first_errno(
			vlmcsd_dns_stop_refresh_status,
			vlmcsd_dns_stop_refresh_errno, saved_errno);
		if (vlmcsd_dns_stop_refresh_status != 0)
			logmessage(LOGNAME,
				   "firmware update KMS DNS refresh after VLMCSD stop failed (status=%d, errno=%d)",
				   vlmcsd_dns_stop_refresh_status,
				   vlmcsd_dns_stop_refresh_errno > 0 ?
				   vlmcsd_dns_stop_refresh_errno : EIO);
	}
#endif
	if (upnp_stop_status != 0 || service_stop_status != 0 ||
	    vlmcsd_dns_stop_refresh_status != 0) {
		logmessage(LOGNAME,
			   "firmware update aborted: UPnP, checked services, or KMS DNS convergence failed (UPnP=%d, services=%d, KMS refresh=%d, first errno=%d)",
			   upnp_stop_status, service_stop_status,
			   vlmcsd_dns_stop_refresh_status,
			   saved_errno ? saved_errno : EIO);
		firmware_update_restore_background_services(&background_services);
		rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO);
		return -1;
	}
	/*
	 * Firmware preparation does not tear down WAN or per-band wireless
	 * interfaces. Keep their authenticators running until mtd_write requests
	 * the reboot; stopping them here would leave active interfaces without
	 * authentication if a later preparation step aborts the update.
	 */
	errno = 0;
	pppoe_stop_status = set_passthrough_pppoe(0);
	saved_errno = firmware_update_stop_first_errno(
		pppoe_stop_status, errno, saved_errno);
	if (pppoe_stop_status != 0) {
		logmessage(LOGNAME,
			   "firmware update aborted: PPPoE relay daemon did not stop (status=%d, first errno=%d)",
			   pppoe_stop_status, saved_errno ? saved_errno : EIO);
		firmware_update_restore_background_services(&background_services);
		rc_service_lifecycle_restore_errno(saved_errno > 0 ? saved_errno : EIO);
		return -1;
	}
	{
		int script_exists = 0;
		int script_check_status = check_if_file_exist_status(
			script_name, &script_exists);

		if (script_check_status != 0) {
			saved_errno = script_check_status > 0 ? script_check_status : EIO;
			logmessage(LOGNAME,
				   "firmware update aborted: cannot inspect custom shutdown script (status=%d)",
				   saved_errno);
			firmware_update_restore_background_services(&background_services);
			errno = saved_errno;
			return -1;
		}
		if (script_exists) {
			int script_wait_status, script_errno, script_status;

			errno = 0;
			script_wait_status = doSystem("%s %d", script_name, 0);
			script_errno = errno;
			script_status = rc_service_system_command_status(
				script_wait_status, script_errno);

			if (script_status != 0) {
				saved_errno = script_status;
				logmessage(LOGNAME,
					   "firmware update aborted: custom shutdown script failed (status=%d, wait_status=%d, errno=%d)",
					   script_status, script_wait_status, script_errno);
				firmware_update_restore_background_services(&background_services);
				errno = saved_errno;
				return -1;
			}
		}
	}
#if defined (USE_STORAGE)
	{
		int storage_eject_complete = 0;
		disk_info_t *snapshot = NULL;

		if (safe_remove_all_stor_devices_with_snapshot(0, &storage_eject_complete, &snapshot) != 0) {
			saved_errno = errno ? errno : EIO;
			if (snapshot) {
				if (storage_eject_complete) {
					logmessage(LOGNAME,
						   "firmware update aborted: storage eject completed but post-eject housekeeping failed; restoring active mounts (errno=%d)",
						   saved_errno);
				} else {
					logmessage(LOGNAME,
						   "firmware update aborted: storage eject was partial/unknown; restoring previously active storage targets (errno=%d)",
						   saved_errno);
				}
				errno = saved_errno;
				firmware_update_restore_storage_devices(snapshot);
				snapshot = NULL;
			} else if (storage_eject_complete) {
				logmessage(LOGNAME,
					   "firmware update aborted: storage eject completed with no removable-device snapshot to restore (errno=%d)",
					   saved_errno);
			} else {
				logmessage(LOGNAME,
					   "firmware update aborted: storage eject incomplete/unknown with no removable-device snapshot available (errno=%d)",
					   saved_errno);
			}
			errno = saved_errno;
			firmware_update_restore_background_services(&background_services);
			return -1;
		}
		storage_snapshot = snapshot;
	}
#endif
	{
		int iptv_stop_status;
		errno = 0;
		iptv_stop_status = stop_igmpproxy(NULL);
		if (iptv_stop_status != 0) {
			saved_errno = errno > 0 ? errno : EIO;
			logmessage(LOGNAME, "firmware update aborted: IPTV proxy daemons did not stop (status=%d)",
				   iptv_stop_status);
			errno = saved_errno;
			firmware_update_restore_storage_devices(storage_snapshot);
			firmware_update_restore_background_services(&background_services);
			return -1;
		}
	}
	/* Stop the watchdog only after every other fallible preparation is complete. */
	misc_stop_status = stop_misc();
	if (misc_stop_status != 0) {
		int misc_stop_errno = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "firmware update aborted: miscellaneous services did not stop (status=%d, errno=%d)",
			   misc_stop_status, misc_stop_errno);
		firmware_update_restore_misc_services(restore_detect_wan);
		errno = misc_stop_errno;
		firmware_update_restore_storage_devices(storage_snapshot);
		firmware_update_restore_background_services(&background_services);
		return -1;
	}
	storage_time_status = storage_save_time(60);
	storage_mtd_status = storage_persistence_mtd_may_run(storage_time_status) ?
		write_storage_to_mtd() : -1;
	if (!storage_persistence_complete(storage_time_status, storage_mtd_status)) {
		int storage_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "firmware update aborted: storage persistence failed (time status=%d, MTD status=%d)",
			   storage_time_status, storage_mtd_status);
		firmware_update_restore_misc_services(restore_detect_wan);
		errno = storage_errno;
		firmware_update_restore_storage_devices(storage_snapshot);
		firmware_update_restore_background_services(&background_services);
		return -1;
	}
	sync();
	/* Do not start an irreversible flash until the sync settling interval
	 * has elapsed; service_wait_seconds retries the unslept remainder on
	 * EINTR instead of silently shortening this safety window. */
	if (service_wait_seconds(1) != 0) {
		int wait_errno = errno ? errno : EIO;

		logmessage(LOGNAME, "firmware update aborted: pre-flash settling wait failed (errno=%d)",
			   wait_errno);
		firmware_update_restore_misc_services(restore_detect_wan);
		errno = wait_errno;
		firmware_update_restore_storage_devices(storage_snapshot);
		firmware_update_restore_background_services(&background_services);
		return -1;
	}
	errno = 0;
	flash_status = eval("/tmp/mtd_write", "-r", "write", FW_IMG_NAME, FW_MTD_NAME);
	if (flash_status != 0) {
		int flash_errno = errno ? errno : EIO;

		logmessage(LOGNAME, "firmware write command failed (status=%d, errno=%d)",
			   flash_status, flash_errno);
		firmware_update_restore_misc_services(restore_detect_wan);
		errno = flash_errno;
		firmware_update_restore_storage_devices(storage_snapshot);
		firmware_update_restore_background_services(&background_services);
		return -1;
	}
#if defined (USE_STORAGE)
	free_disk_data((disk_info_t *)storage_snapshot);
#endif
	return 0;
}

static int
storage_load_time(void)
{
#if !defined (USE_RTC_HCTOSYS)
	int fd = -1, status = 0, saved_errno;
	struct stat st;
	char buffer[33];
	size_t length = 0;
	ssize_t bytes_read;
	unsigned int io_interruptions = 0;
	struct tm storage_tm;
	time_t storage_time, adjusted_time;

	rc_io_retry_progress(&io_interruptions);
	do {
		fd = open("/etc/storage/system_time",
			  O_RDONLY | O_NOFOLLOW | O_NONBLOCK, 0);
	} while (fd < 0 &&
		 rc_io_retry_on_eintr(errno, &io_interruptions));
	if (fd < 0) {
		status = rc_storage_time_restore_open_status(fd, errno);
		if (status != 0) {
			logmessage(LOGNAME,
				   "cannot open persisted system time (status=%d)",
				   status);
			errno = status;
		}
		return status;
	}

	if (fstat(fd, &st) != 0) {
		status = rc_storage_time_restore_operation_status(-1, errno, EIO);
	} else if (!S_ISREG(st.st_mode) || st.st_uid != geteuid() ||
		   st.st_nlink != 1 || (st.st_mode & (S_IWGRP | S_IWOTH))) {
		status = !S_ISREG(st.st_mode) ? EINVAL :
			(st.st_uid != geteuid() ? EPERM :
			 (st.st_nlink != 1 ? EMLINK : EPERM));
	} else {
		while (length < sizeof(buffer)) {
			rc_io_retry_progress(&io_interruptions);
			do {
				bytes_read = read(fd, buffer + length,
						  sizeof(buffer) - length);
			} while (bytes_read < 0 &&
				 rc_io_retry_on_eintr(errno, &io_interruptions));
			if (bytes_read < 0) {
				status = rc_storage_time_restore_operation_status(
					-1, errno, EIO);
				break;
			}
			if (bytes_read == 0)
				break;
			length += (size_t)bytes_read;
		}
		if (status == 0) {
			if (length == 0)
				status = EINVAL;
			else if (length == sizeof(buffer))
				status = EOVERFLOW;
			else
				status = rc_storage_time_parse_status(
					buffer, length, &storage_time);
		}
	}

	if (close(fd) != 0) {
		saved_errno = errno;
		status = rc_storage_time_restore_first_error(
			status, rc_storage_time_restore_operation_status(
				-1, saved_errno, EIO));
	}
	if (status != 0) {
		logmessage(LOGNAME,
			   "refusing invalid or unsafe persisted system time (status=%d)",
			   status);
		errno = status;
		return status;
	}

	errno = 0;
	if (!localtime_r(&storage_time, &storage_tm)) {
		status = rc_storage_time_restore_operation_status(
			-1, errno, EOVERFLOW);
		logmessage(LOGNAME,
			   "cannot convert persisted system time to local calendar (status=%d)",
			   status);
		errno = status;
		return status;
	}
	/* A stale first-boot timestamp is ignored; the base clock stays intact. */
	if (storage_tm.tm_year < (SYS_START_YEAR - 1900))
		return 0;

	errno = 0;
	adjusted_time = mktime(&storage_tm);
	if (adjusted_time == (time_t)-1) {
		status = rc_storage_time_restore_operation_status(
			-1, errno, EOVERFLOW);
		logmessage(LOGNAME,
			   "cannot normalize persisted system time (status=%d)",
			   status);
		errno = status;
		return status;
	}
	if (adjusted_time > (time_t)(LONG_MAX - 5L)) {
		status = EOVERFLOW;
		errno = status;
		logmessage(LOGNAME, "persisted system time is too large to adjust safely");
		errno = status;
		return status;
	}
	adjusted_time += 5; /* add delta 5 sec (~boot time) */

	errno = 0;
	if (stime(&adjusted_time) != 0) {
		status = rc_storage_time_restore_operation_status(-1, errno, EIO);
		logmessage(LOGNAME,
			   "cannot restore persisted system clock (status=%d)",
			   status);
		errno = status;
		return status;
	}
#endif
	return 0;
}

int
storage_save_time(time_t delta)
{
#if !defined (USE_RTC_HCTOSYS)
	FILE *fp = NULL;
	int fd = -1;
	int saved_errno, cleanup_errno, close_status;
	int api_result, read_errno, read_status, store_enabled = 0;
	char *stored_value = NULL;
	time_t now_time;
	struct tm now_tm;
	char temp_path[] = "/etc/storage/.system_time.XXXXXX";

	/*
	 * Preserve the legacy missing-key default (persistence enabled), but do
	 * not treat a failed NVRAM read as permission to write flash.
	 */
	errno = 0;
	api_result = nvram_get_checked("stime_stored", &stored_value);
	read_errno = errno;
	read_status = firewall_nvram_not_zero_status(
		api_result, read_errno, stored_value, 1, &store_enabled);
	if (read_status != 0) {
		errno = read_status;
		logmessage(LOGNAME,
			   "cannot read system-time persistence setting (status=%d)",
			   read_status);
		rc_service_lifecycle_restore_errno(read_status);
		return -1;
	}
	if (!store_enabled)
		return 0;

	errno = 0;
	if (time(&now_time) == (time_t)-1) {
		if (!errno)
			errno = EIO;
		return -1;
	}
	errno = 0;
	if (!localtime_r(&now_time, &now_tm)) {
		if (!errno)
			errno = EINVAL;
		return -1;
	}
	if (now_tm.tm_year <= (SYS_START_YEAR - 1900))
		return 0;
	if ((delta > 0 && now_time > (time_t)(LONG_MAX - (long)delta)) ||
	    (delta < 0 && now_time < (time_t)(LONG_MIN - (long)delta))) {
		errno = EOVERFLOW;
		return -1;
	}
	fd = mkstemp(temp_path);
	if (fd < 0)
		return -1;
	if (fchmod(fd, 0644) != 0)
		goto fail;
	fp = fdopen(fd, "w");
	if (!fp)
		goto fail;
	fd = -1;
	if (fprintf(fp, "%lu", (unsigned long)(now_time + delta)) < 0 ||
	    fflush(fp) != 0 || config_file_sync_fd(fileno(fp)) != 0)
		goto fail;
	if (fclose(fp) != 0) {
		fp = NULL;
		goto fail;
	}
	fp = NULL;
	if (rename(temp_path, "/etc/storage/system_time") != 0)
		goto fail;
	/* Persist the directory entry installed by rename, not just file data. */
	if (config_file_sync_parent("/etc/storage/system_time") != 0)
		goto fail;
	return 0;

fail:
	saved_errno = errno > 0 ? errno : EIO;
	if (fp) {
		close_status = fclose(fp);
		fp = NULL;
		if (close_status != 0) {
			cleanup_errno = rc_storage_time_restore_operation_status(
				close_status, errno, EIO);
			saved_errno = rc_storage_time_restore_first_error(
				saved_errno, cleanup_errno);
			logmessage(LOGNAME,
				   "cannot close failed system-time stream (status=%d)",
				   cleanup_errno);
		}
	} else if (fd >= 0) {
		close_status = close(fd);
		fd = -1;
		if (close_status != 0) {
			cleanup_errno = rc_storage_time_restore_operation_status(
				close_status, errno, EIO);
			saved_errno = rc_storage_time_restore_first_error(
				saved_errno, cleanup_errno);
			logmessage(LOGNAME,
				   "cannot close failed system-time descriptor (status=%d)",
				   cleanup_errno);
		}
	}
	if (config_file_unlink_staged(temp_path) != 0) {
		cleanup_errno = rc_storage_time_restore_operation_status(
			-1, errno, EIO);
		saved_errno = rc_storage_time_restore_first_error(
			saved_errno, cleanup_errno);
		logmessage(LOGNAME,
			   "cannot remove failed system-time temporary file (status=%d)",
			   cleanup_errno);
	}
	errno = saved_errno;
	return -1;
#else
	(void)delta;
	return 0;
#endif
}

int
setenv_tz(void)
{
	char *time_zone = NULL;
	char timezone_env[64];
	int read_result, read_errno, status;

	errno = 0;
	read_result = nvram_get_checked("time_zone_x", &time_zone);
	read_errno = errno;
	status = rc_timezone_env_format_status(
		read_result, read_errno, time_zone,
		timezone_env, sizeof(timezone_env));
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot update timezone environment because NVRAM read or value validation failed (status=%d)",
			   status);
			   errno = status;
		return status;
	}

	/*
	 * The helper updates the environment and refreshes libc's cached
	 * timezone rules before setkernel_tz() calls localtime_r().
	 */
	status = rc_timezone_env_apply(timezone_env + 3);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot publish timezone environment (status=%d)", status);
			   errno = status;
		return status;
	}
	return 0;
}

int
setkernel_tz(void)
{
	time_t now, gm_time, local_time;
	struct tm gm, local;
	struct timezone tz;
	struct timeval *tvp = NULL;
	static int tz_minuteswest_last;
	static int tz_minuteswest_valid = 0;
	int syscall_status, saved_errno, status;

	/* Update kernel timezone; fail instead of using uninitialized tm values. */
	errno = 0;
	if (time(&now) == (time_t)-1) {
		status = errno ? errno : EIO;
		errno = status;
		logmessage(LOGNAME,
			   "cannot read system time for kernel timezone update (status=%d)",
			   status);
			   errno = status;
		return status;
	}

	errno = 0;
	if (!gmtime_r(&now, &gm)) {
		status = rc_timezone_conversion_status(0, errno);
		errno = status;
		logmessage(LOGNAME,
			   "cannot convert UTC time for kernel timezone update (status=%d)",
			   status);
			   errno = status;
		return status;
	}

	errno = 0;
	if (!localtime_r(&now, &local)) {
		status = rc_timezone_conversion_status(0, errno);
		errno = status;
		logmessage(LOGNAME,
			   "cannot convert local time for kernel timezone update (status=%d)",
			   status);
			   errno = status;
		return status;
	}

	gm.tm_isdst = local.tm_isdst;
	errno = 0;
	gm_time = mktime(&gm);
	if (gm_time == (time_t)-1) {
		status = rc_timezone_conversion_status(0, errno);
		errno = status;
		logmessage(LOGNAME,
			   "cannot normalize UTC time for kernel timezone update (status=%d)",
			   status);
			   errno = status;
		return status;
	}

	errno = 0;
	local_time = mktime(&local);
	if (local_time == (time_t)-1) {
		status = rc_timezone_conversion_status(0, errno);
		errno = status;
		logmessage(LOGNAME,
			   "cannot normalize local time for kernel timezone update (status=%d)",
			   status);
			   errno = status;
		return status;
	}

	tz.tz_minuteswest = (int)((gm_time - local_time) / 60);

	if (!rc_timezone_kernel_cache_needs_update(
		    tz_minuteswest_valid, tz_minuteswest_last,
		    tz.tz_minuteswest))
		return 0;

	/*
	 * Do not advance the cache before the syscall: a permission or transient
	 * kernel error must leave this offset eligible for a later retry.
	 */
	errno = 0;
	syscall_status = settimeofday(tvp, &tz);
	saved_errno = errno;
	status = rc_timezone_kernel_cache_status(
		syscall_status, saved_errno, tz.tz_minuteswest,
		&tz_minuteswest_last);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot update kernel timezone (minuteswest=%d, status=%d)",
			   tz.tz_minuteswest, status);
			   errno = status;
	} else {
		tz_minuteswest_valid = 1;
	}
	return status;
}
static int
rc_led_nvram_read_enabled(const char *key, int *enabled)
{
	char *value = NULL;
	int api_result, saved_errno, status, parsed_value = 0;

	if (!key || !key[0] || !enabled) {
		errno = EINVAL;
		return EINVAL;
	}

	errno = 0;
	api_result = nvram_get_checked(key, &value);
	saved_errno = errno;

	/* Keep atoi-compatible decimal-prefix behavior without unchecked atoi. */
	if (api_result == 1) {
		if (!value) {
			api_result = -1;
			saved_errno = EIO;
		} else if (rc_atoi_checked(value, &parsed_value) != 0) {
			api_result = -1;
			saved_errno = errno > 0 ? errno : EIO;
		}
	}
	status = rc_led_nvram_enabled_status(
		api_result, saved_errno, value != NULL, parsed_value, enabled);
	if (status != 0) {
		errno = status;
		logmessage(LOGNAME,
			   "cannot read NVRAM LED setting %s (status=%d)",
			   key, status);
		errno = status;
	}
	return status;
}

static int
rc_led_control_one(int gpio_led, int flag)
{
	const char *led_option = NULL;
	int front_led_x = 1;
	int front_led_all, led_front_t;
	int found_leds, status;

	status = search_gpio_led_status(&found_leds);
	if (status != 0)
		return status;
	if (!(found_leds & gpio_led))
		return 0;

	switch (gpio_led) {
	case LED_ROUTER:
		break;
	case LED_WAN:
		led_option = "front_led_wan";
		break;
	case LED_LAN:
		led_option = "front_led_lan";
		break;
	case LED_WIFI:
		led_option = "front_led_wif";
		break;
	case LED_SW2G:
	case LED_SW5G:
		led_option = "front_led_wif";
		break;
	case LED_USB:
	case LED_USB2:
#if defined (USE_USB_SUPPORT)
		led_option = "front_led_usb";
#else
		front_led_x = 0;
#endif
		break;
	case LED_PWR:
		led_option = "front_led_pwr";
		break;
	default:
		return 0;
	}

	if (led_option) {
		status = rc_led_nvram_read_enabled(led_option, &front_led_x);
		if (status != 0)
			return status;
	}

	if (gpio_led == LED_SW2G && front_led_x)
		flag = is_radio_on_rt() ? LED_ON : LED_OFF;
	else if (gpio_led == LED_SW5G && front_led_x)
		flag = is_radio_on_wl() ? LED_ON : LED_OFF;

	if (front_led_x == 0)
		flag = LED_OFF;

	status = rc_led_nvram_read_enabled("front_led_all", &front_led_all);
	if (status != 0)
		return status;
	if (front_led_all == 0 && gpio_led != LED_PWR)
		flag = LED_OFF;

	if (flag != LED_OFF) {
		status = rc_led_nvram_read_enabled("led_front_t", &led_front_t);
		if (status != 0)
			return status;
		if (led_front_t == 0)
			flag = LED_OFF;
	}

	status = gpio_led_set(gpio_led, flag);
	if (status != 0)
		return status;
	return 0;
}

static int
rc_led_control_status(int gpio_led, int flag)
{
#if defined (BOARD_K2P)
	int status;

	switch (gpio_led) {
	case LED_PWR:
		status = rc_led_control_one(LED_WIFI, !flag);
		if (status != 0)
			return status;
		status = rc_led_control_one(LED_WAN, 0);
		if (status != 0)
			return status;
		break;
	case LED_WIFI:
		status = rc_led_control_one(LED_PWR, !flag);
		if (status != 0)
			return status;
		status = rc_led_control_one(LED_WAN, 0);
		if (status != 0)
			return status;
		break;
	case LED_WAN:
		status = rc_led_control_one(LED_PWR, 0);
		if (status != 0)
			return status;
		status = rc_led_control_one(LED_WIFI, !flag);
		if (status != 0)
			return status;
		break;
	default:
		break;
	}
#endif
	return rc_led_control_one(gpio_led, flag);
}

void
LED_CONTROL(int gpio_led, int flag)
{
	(void)rc_led_control_status(gpio_led, flag);
}

int
init_crontab(void)
{
	int ret = 0;
#if defined (APP_SCUT)
	int command_status, command_errno, update_status;

	errno = 0;
	command_status = system("/sbin/check_crontab.sh a/1 a a a a scutclient_watchcat.sh");
	command_errno = errno;
	update_status = rc_crontab_update_status_from_wait(command_status, command_errno);
	ret = rc_crontab_update_status_merge(ret, update_status);
#endif
	return ret;
}

static int
rc_firewall_boot_nvram_transaction_begin(void *context)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_begin((struct nvram_transaction *)context);
}

static int
rc_firewall_boot_nvram_transaction_get(void *context, const char *param_name,
				       char **value)
{
	if (!context || !param_name || !param_name[0] || !value) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_get((struct nvram_transaction *)context,
				     param_name, value);
}

static int
rc_firewall_boot_nvram_transaction_end(void *context)
{
	if (!context) {
		errno = EINVAL;
		return -1;
	}
	return nvram_transaction_end((struct nvram_transaction *)context);
}

/* Read both boot gates under one lock so paired NVRAM updates are observed
 * as one generation instead of mixing firewall and NAT enable states. */
static int
rc_read_firewall_boot_enabled_snapshot(int *firewall_enabled, int *nat_required)
{
	char firewall_value[16] = {0};
	char nat_value[16] = {0};
	struct nvram_transaction transaction;
	struct rc_wan_nvram_snapshot_field fields[2];
	int snapshot_status, status;

	if (!firewall_enabled || !nat_required) {
		errno = EINVAL;
		return EINVAL;
	}

	fields[0].param_name = "fw_enable_x";
	fields[0].destination = firewall_value;
	fields[0].destination_size = sizeof(firewall_value);
	fields[1].param_name = "wan_nat_x";
	fields[1].destination = nat_value;
	fields[1].destination_size = sizeof(nat_value);
	snapshot_status = rc_wan_nvram_copy_snapshot(
		fields, 2,
		rc_firewall_boot_nvram_transaction_begin,
		rc_firewall_boot_nvram_transaction_get,
		rc_firewall_boot_nvram_transaction_end, &transaction);
	status = firewall_nvram_boot_enabled_snapshot_status(
		snapshot_status, firewall_value, nat_value,
		firewall_enabled, nat_required);
	if (status != 0)
		errno = status;
	return status;
}

static int
start_detached_script(const char *script_path, const char *script_argument)
{
	char *argv[] = { (char *)script_path, (char *)script_argument, NULL };
	int launch_status;
	int cleanup_status = 0;
	int result_status;
	int saved_errno;

	errno = 0;
	launch_status = rc_detached_exec_start_report_cleanup(
		argv, NULL, &cleanup_status);
	saved_errno = errno;
	result_status = rc_first_service_start_status(
		launch_status, cleanup_status);
	if (cleanup_status != 0)
		logmessage(LOGNAME,
			   "optional startup script %s rollback cleanup or SIGCHLD recovery incomplete (status=%d)",
			   script_path, cleanup_status);
	if (launch_status != 0)
		logmessage(LOGNAME,
			   "optional startup script %s could not be launched (status=%d)",
			   script_path, launch_status);
	if (result_status != 0) {
		if (saved_errno <= 0)
			saved_errno = result_status > 0 ? result_status : EIO;
		errno = saved_errno;
	} else {
		errno = saved_errno;
	}
	return result_status;
}

int 
init_router(void)
{
	int log_remote, is_ap_mode, nvram_need_commit;
	int nvram_restore_optional_status = 0;
	char *log_remote_nvram_value = NULL;
	const char *log_remote_value = NULL;
	int log_remote_api_result, log_remote_saved_errno, log_remote_status;
	int ap_mode_status;
	int storage_save_status, dnsmasq_start_status;
	int boot_modules_status, boot_services_status;
	int rwfs_mount_status;
	int gpio_led_init_status, gpio_led_init_errno;
	int firewall_startup_status = 0, upnp_start_allowed;
	int firewall_forwarding_disable_status = 0;
	int boot_scripts_start_allowed;
	int vpn_server_start_allowed;
	int vpn_server_boot_authorization_status = 0;
	int vpn_server_boot_authorization_errno = 0;
	int wireless_auth_rollback_status = 0;
	int wireless_auth_rollback_errno = 0;
	int switch_wan_status = EIO;
	int wan_start_status = 0;
	int wan_remote_service_status = 0;
	int nvram_setup_status, legacy_migration_status;
	int eeprom_params_status;
	int legacy_migration_changed = 0;
	int ipv6_disable_required = 0;
	int ipv6_forwarding_enabled = 0, ipv6_forwarding_status = 0;
	int ipv6_init_status = 0;
#if defined (USE_IPV6)
	int ipv6_enabled = 0;
	int ipv6_boot_type_status = 0;
	int ipv6_forwarding_init_failure_status = 0;
#endif

#if defined (USE_RTL8367)
	{
		int status;

		errno = 0;
		status = rtl8367_node_status();
		if (status != 0) {
			int status_errno = rc_service_start_status_errno(status, errno);

			logmessage(LOGNAME, "RTL8367 device node unavailable or unsafe (status=%d)", status);
			rc_service_lifecycle_restore_errno(status_errno);
			return INIT_ROUTER_RESULT_FATAL;
		}
	}
#endif
#if defined (USE_MTK_ESW) || defined (USE_MTK_GSW)
	{
		int status;

		errno = 0;
		status = mtk_esw_node_status();
		if (status != 0) {
			int status_errno = rc_service_start_status_errno(status, errno);

			logmessage(LOGNAME, "MediaTek switch device node unavailable or unsafe (status=%d)", status);
			rc_service_lifecycle_restore_errno(status_errno);
			return INIT_ROUTER_RESULT_FATAL;
		}
	}
#endif

	errno = 0;
	legacy_migration_status = nvram_convert_old_params(&legacy_migration_changed);
	if (legacy_migration_status != 0) {
		int legacy_migration_errno = rc_service_start_status_errno(
			legacy_migration_status, errno);

		logmessage(LOGNAME,
			   "Router initialization stopped: legacy NVRAM migration is incomplete (status=%d)",
			   legacy_migration_status);
		rc_service_lifecycle_restore_errno(legacy_migration_errno);
		return INIT_ROUTER_RESULT_FATAL;
	}

	nvram_need_commit = nvram_restore_defaults(&nvram_restore_optional_status);
	if (nvram_need_commit < 0) {
		int nvram_restore_errno = errno > 0 ? errno : EIO;

		logmessage(LOGNAME, "Router initialization stopped: NVRAM defaults are not trustworthy");
		rc_service_lifecycle_restore_errno(nvram_restore_errno);
		return INIT_ROUTER_RESULT_FATAL;
	}
	if (legacy_migration_changed)
		nvram_need_commit = 1;

	errno = 0;
	eeprom_params_status = get_eeprom_params();
	if (eeprom_params_status != 0) {
		int eeprom_params_errno = rc_service_start_status_errno(
			eeprom_params_status, errno);

		logmessage(LOGNAME,
			   "Router initialization stopped: factory EEPROM/NVRAM publication failed (status=%d)",
			   eeprom_params_status);
		rc_service_lifecycle_restore_errno(eeprom_params_errno);
		return INIT_ROUTER_RESULT_FATAL;
	}

	nvram_setup_status = nvram_convert_misc_values();
	if (nvram_setup_status != 0) {
		int nvram_setup_errno = rc_service_start_failure_errno(
			nvram_setup_status, errno);

		logmessage(LOGNAME,
			   "Router initialization stopped: WAN0 NVRAM setup failed (status=%d, errno=%d)",
			   nvram_setup_status, nvram_setup_errno);
		rc_service_lifecycle_restore_errno(nvram_setup_errno);
		return INIT_ROUTER_RESULT_FATAL;
	}

	errno = 0;
	gpio_led_init_status = init_gpio_leds_buttons();
	gpio_led_init_errno = errno;
	if (gpio_led_init_status != 0)
		logmessage(LOGNAME,
			   "boot LED initialization incomplete (status=%d)",
			   gpio_led_init_status);

	{
		int nvram_commit_status;

		errno = 0;
		nvram_commit_status = rc_nvram_commit_if_needed(
			nvram_need_commit, &rc_nvram_ops, NULL);

		if (nvram_commit_status < 0) {
			int nvram_commit_errno = rc_service_start_status_errno(
				nvram_commit_status, errno);

			logmessage(LOGNAME, "Router initialization stopped: NVRAM defaults commit failed");
			rc_service_lifecycle_restore_errno(nvram_commit_errno);
			return INIT_ROUTER_RESULT_FATAL;
		}
	}

	rwfs_mount_status = mount_rwfs_partition();

	{
		int wireless_config_status;

		errno = 0;
		wireless_config_status = gen_ralink_config_2g(0);

		if (wireless_config_status < 0) {
			int wireless_config_errno = rc_service_start_status_errno(
				wireless_config_status, errno);

			logmessage(LOGNAME, "Router initialization stopped: failed to generate 2.4GHz wireless configuration");
			rc_service_lifecycle_restore_errno(wireless_config_errno);
			return INIT_ROUTER_RESULT_FATAL;
		}
	}
#if BOARD_HAS_5G_RADIO
	{
		int wireless_config_status;

		errno = 0;
		wireless_config_status = gen_ralink_config_5g(0);

		if (wireless_config_status < 0) {
			int wireless_config_errno = rc_service_start_status_errno(
				wireless_config_status, errno);

			logmessage(LOGNAME, "Router initialization stopped: failed to generate 5GHz wireless configuration");
			rc_service_lifecycle_restore_errno(wireless_config_errno);
			return INIT_ROUTER_RESULT_FATAL;
		}
	}
#endif
	boot_modules_status = load_wireless_modules();
#if defined (USE_MMC_SUPPORT)
	boot_modules_status = rc_first_service_start_status(
		boot_modules_status, load_mmc_modules());
#endif
#if defined (USE_USB_SUPPORT)
	boot_modules_status = rc_first_service_start_status(
		boot_modules_status, load_usb_modules());
#endif
#if defined (USE_ATA_SUPPORT)
	boot_modules_status = rc_first_service_start_status(
		boot_modules_status, load_ata_modules());
#endif
#if defined (USE_MTK_AES)
	boot_modules_status = rc_first_service_start_status(
		boot_modules_status, load_crypto_modules());
#endif
#if defined (USE_IPSET)
	boot_modules_status = rc_first_service_start_status(
		boot_modules_status, load_ipset_modules());
#endif
	/* Preserve optional setup failures in chronological first-error order. */
	boot_services_status = nvram_restore_optional_status;
	boot_services_status = rc_service_start_status_with_errno(
		boot_services_status, gpio_led_init_status, gpio_led_init_errno);
	boot_services_status = rc_first_service_start_status(
		boot_services_status, rwfs_mount_status);
	boot_services_status = rc_first_service_start_status(
		boot_services_status, boot_modules_status);
	if (boot_modules_status != 0)
		logmessage(LOGNAME,
			   "Router initialization continuing with one or more unavailable hardware modules (first status=%d)",
			   boot_modules_status);

{
		int passwd_status = recreate_passwd_unix(1);

		if (passwd_status != 0)
			logmessage(LOGNAME, "Unix account database/password provisioning failed (status=%d)",
				   passwd_status);
		boot_services_status = rc_first_service_start_status(
			boot_services_status, passwd_status);
	}

	{
		int pagecache_status = set_pagecache_reclaim();

		if (pagecache_status != 0)
			logmessage(LOGNAME,
				   "page-cache reclaim initialization incomplete (status=%d)",
				   pagecache_status);
		boot_services_status = rc_first_service_start_status(
			boot_services_status, pagecache_status);
	}

	{
		int storage_time_status = storage_load_time();

		if (storage_time_status != 0)
			logmessage(LOGNAME,
				   "continuing boot with fallback clock after persisted-time restore failure (status=%d)",
				   storage_time_status);
		boot_services_status = rc_first_service_start_status(
			boot_services_status, storage_time_status);
	}
	{
		int timezone_status = set_timezone();

		if (timezone_status != 0)
			logmessage(LOGNAME,
				   "kernel timezone initialization incomplete (status=%d)",
				   timezone_status);
		boot_services_status = rc_first_service_start_status(
			boot_services_status, timezone_status);
	}

	errno = 0;
	log_remote_api_result = nvram_get_checked("log_ipaddr", &log_remote_nvram_value);
	log_remote_saved_errno = errno;
	log_remote_status = firewall_nvram_string_value_status(
		log_remote_api_result, log_remote_saved_errno,
		log_remote_nvram_value, &log_remote_value);
	log_remote_status = rc_logger_remote_start_deferred(
		log_remote_status, log_remote_value, &log_remote);
	if (log_remote_status != 0) {
		logmessage(LOGNAME,
			   "cannot determine remote syslog startup phase; deferring logger until LAN is ready (status=%d)",
			   log_remote_status);
		boot_services_status = rc_first_service_start_status(
			boot_services_status, log_remote_status);
	}
	if (!log_remote) {
		int logger_start_status, logger_start_errno;

		errno = 0;
		logger_start_status = start_logger(1);
		logger_start_errno = errno;
		boot_services_status = rc_service_start_status_with_errno(
			boot_services_status, logger_start_status, logger_start_errno);
	}

	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		/*
		 * Unknown mode must not enter the router WAN/firewall path. Use
		 * AP-safe bridge configuration and retain DEGRADED boot status.
		 */
		is_ap_mode = 1;
		logmessage(LOGNAME,
			   "cannot determine AP/router mode during boot (status=%d); using AP-safe network setup and blocking WAN startup",
			   ap_mode_status);
		boot_services_status = rc_first_service_start_status(
			boot_services_status, ap_mode_status);
	}

#if defined (USE_IPV6)
	/*
	 * Resolve forwarding authorization from the checked NVRAM boot snapshot
	 * before bridge creation. AP mode, disabled IPv6 and unknown policy must
	 * prove global forwarding is disabled before LAN interfaces are brought up.
	 */
	ipv6_boot_type_status = ipv6_boot_policy_enabled_status(
		0, nvram_ipv6_type, IPV6_DISABLED, &ipv6_enabled);
	ipv6_disable_required = (ipv6_boot_type_status != 0 || !ipv6_enabled);
	if (ipv6_boot_type_status != 0) {
		ipv6_init_status = ipv6_boot_type_status;
		logmessage(LOGNAME,
			   "IPv6 boot snapshot could not be resolved; blocking WAN startup (status=%d)",
			   ipv6_boot_type_status);
	} else {
		ipv6_forwarding_status = ipv6_boot_policy_forwarding_enabled_status(
			ipv6_enabled, is_ap_mode, &ipv6_forwarding_enabled);
		if (ipv6_forwarding_status != 0) {
			ipv6_init_status = ipv6_forwarding_status;
			logmessage(LOGNAME,
				   "IPv6 boot forwarding policy could not be resolved; keeping forwarding disabled (status=%d)",
				   ipv6_forwarding_status);
		}
	}
	if (ipv6_boot_policy_forwarding_containment_required(ipv6_forwarding_enabled)) {
		int early_forwarding_disable_status, early_forwarding_disable_errno;
		int early_forwarding_disable_failure_errno;

		errno = 0;
		early_forwarding_disable_status = set_interface_conf_int(
			"ipv6", "all", "forwarding", 0);
		early_forwarding_disable_errno = errno;
		early_forwarding_disable_status = rc_service_start_status_with_errno(
			0, early_forwarding_disable_status, early_forwarding_disable_errno);
		if (early_forwarding_disable_status != 0) {
			early_forwarding_disable_failure_errno = rc_service_start_status_errno(
				early_forwarding_disable_status, early_forwarding_disable_errno);
			logmessage(LOGNAME,
				   "Router initialization stopped: global IPv6 forwarding could not be contained before bridge setup (status=%d errno=%d)",
				   early_forwarding_disable_status,
				   early_forwarding_disable_failure_errno);
			rc_service_lifecycle_restore_errno(
				early_forwarding_disable_failure_errno);
			return INIT_ROUTER_RESULT_FATAL;
		}
	}
#endif

	{
		int loopback_start_status = init_loopback();
		if (loopback_start_status != 0)
			logmessage(LOGNAME, "loopback boot initialization incomplete (status=%d)",
				   loopback_start_status);
		boot_services_status = rc_first_service_start_status(
			boot_services_status, loopback_start_status);
	}
	{
		int bridge_start_status = init_bridge(is_ap_mode, &switch_wan_status);
		if (bridge_start_status != 0)
			logmessage(LOGNAME, "LAN bridge boot initialization incomplete (status=%d)", bridge_start_status);
		boot_services_status = rc_first_service_start_status(
			boot_services_status, bridge_start_status);
	}
#if defined (USE_IPV6)
	if (ipv6_init_status == 0) {
		if (ipv6_enabled && !ipv6_forwarding_enabled)
			logmessage(LOGNAME,
				   "IPv6 host stack enabled without global forwarding in AP-safe mode");
		ipv6_init_status = init_ipv6_with_type_and_forwarding(
			nvram_ipv6_type, ipv6_forwarding_enabled);
	}
	boot_services_status = rc_first_service_start_status(
		boot_services_status, ipv6_init_status);
#endif
	{
		int affinity_status = set_cpu_affinity();
		if (affinity_status != 0)
			logmessage(LOGNAME,
				   "SMP CPU/IRQ/RPS/XPS affinity initialization incomplete (status=%d)",
				   affinity_status);
		boot_services_status = rc_first_service_start_status(
			boot_services_status, affinity_status);
	}

	{
		int detect_link_start_status = start_detect_link();
		int detect_link_start_errno = errno;
		if (detect_link_start_status != 0)
			logmessage(LOGNAME, "detect_link boot launch failed (status=%d, errno=%d)",
				   detect_link_start_status, detect_link_start_errno);
		boot_services_status = rc_service_start_status_with_errno(
			boot_services_status, detect_link_start_status, detect_link_start_errno);
	}
	{
		int detect_internet_start_status = start_detect_internet(0);
		int detect_internet_start_errno = errno;
		if (detect_internet_start_status != 0)
			logmessage(LOGNAME, "detect_internet boot launch failed (status=%d, errno=%d)",
				   detect_internet_start_status, detect_internet_start_errno);
		boot_services_status = rc_service_start_status_with_errno(
			boot_services_status, detect_internet_start_status, detect_internet_start_errno);
	}
	{
		int lan_start_status, lan_start_errno;

		errno = 0;
		lan_start_status = start_lan(is_ap_mode, 0);
		lan_start_errno = errno;
		if (lan_start_status != 0) {
			lan_start_errno = rc_service_start_status_with_errno(
				0, lan_start_status, lan_start_errno);
			logmessage(LOGNAME,
				   "LAN boot startup incomplete (status=%d errno=%d)",
				   lan_start_status, lan_start_errno);
			rc_service_lifecycle_restore_errno(lan_start_errno);
		}
		boot_services_status = rc_service_start_status_with_errno(
			boot_services_status, lan_start_status, lan_start_errno);
	}

	if (log_remote) {
		int logger_start_status, logger_start_errno;

		errno = 0;
		logger_start_status = start_logger(1);
		logger_start_errno = errno;
		boot_services_status = rc_service_start_status_with_errno(
			boot_services_status, logger_start_status, logger_start_errno);
	}

	dnsmasq_start_status = start_dns_dhcpd(is_ap_mode);
	if (dnsmasq_start_status != 0)
		logmessage(LOGNAME,
			   "Router initialization continuing without DNSMasq (start status=%d)",
			   dnsmasq_start_status);
	boot_services_status = rc_first_service_start_status(
		boot_services_status, dnsmasq_start_status);
#if defined (APP_SMBD) || defined (APP_NMBD)
	{
		int wins_start_status, wins_start_errno;
		int wins_dns_refresh_status, wins_dns_refresh_errno;

		errno = 0;
		wins_start_status = start_wins();
		wins_start_errno = errno;
		if (wins_start_status != 0)
			logmessage(LOGNAME,
				   "WINS boot startup failed (status=%d, errno=%d)",
				   wins_start_status,
				   wins_start_errno > 0 ? wins_start_errno : EIO);
		boot_services_status = rc_service_start_status_with_errno(
			boot_services_status, wins_start_status, wins_start_errno);

		/* DNSMasq was started before nmbd; converge DHCP option 44 now. */
		errno = 0;
		wins_dns_refresh_status = restart_dhcpd();
		wins_dns_refresh_errno = errno;
		if (wins_dns_refresh_status != 0)
			logmessage(LOGNAME,
				   "DNSMasq WINS option refresh after nmbd startup failed (status=%d)",
				   wins_dns_refresh_status);
		boot_services_status = rc_service_start_status_with_errno(
			boot_services_status, wins_dns_refresh_status,
			wins_dns_refresh_errno);
	}
#endif

	if (!is_ap_mode) {
		int nat_restore_status, nat_restore_errno;
		int nat_required = 0;
		int ipv4_filter_status, ipv4_filter_errno;
		int ipv6_filter_status = 0;
#if defined (USE_IPV6)
		int ipv6_filter_errno;
#endif
		int firewall_enabled = 0;
		int firewall_enable_status, nat_enable_status;
		int firewall_snapshot_status;
		int ipv6_filter_required = 0;
		int ipv4_forward_disable_status, ipv4_forward_disable_errno;
#if defined (USE_IPV6)
		int ipv6_forward_disable_status, ipv6_forward_disable_errno;
#endif

		firewall_snapshot_status = rc_read_firewall_boot_enabled_snapshot(
			&firewall_enabled, &nat_required);
		/* The paired read succeeds or fails as one configuration snapshot. */
		firewall_enable_status = firewall_snapshot_status;
		nat_enable_status = firewall_snapshot_status;
		if (firewall_snapshot_status != 0) {
			logmessage(LOGNAME,
				   "Cannot read firewall/NAT enable-state snapshot during boot (status=%d)",
				   firewall_snapshot_status);
			boot_services_status = rc_first_service_start_status(
				boot_services_status, firewall_snapshot_status);
		}
		errno = 0;
		nat_restore_status = ipt_nat_default_with_snapshot(nat_required);
		nat_restore_errno = errno;
		if (nat_restore_status < 0)
			nat_restore_status = rc_service_start_failure_errno(
				nat_restore_status, nat_restore_errno);

		errno = 0;
		ipv4_filter_status = ipt_filter_default_with_snapshot(firewall_enabled);
		ipv4_filter_errno = errno;
		if (ipv4_filter_status < 0)
			ipv4_filter_status = rc_service_start_failure_errno(
				ipv4_filter_status, ipv4_filter_errno);
#if defined (USE_IPV6)
		ipv6_filter_required = !ipv6_disable_required;
		errno = 0;
		ipv6_filter_status = ip6t_filter_default_with_snapshot(firewall_enabled);
		ipv6_filter_errno = errno;
		if (ipv6_filter_status < 0)
			ipv6_filter_status = rc_service_start_failure_errno(
				ipv6_filter_status, ipv6_filter_errno);
#endif
		if (nat_restore_status != 0)
			logmessage(LOGNAME, "Initial IPv4 NAT table restore failed (NAT enabled=%d status=%d)",
				   nat_required, nat_restore_status);

		firewall_startup_status =
			firewall_startup_policy_wan_failure_status(
				firewall_enable_status,
				nat_enable_status,
				firewall_enabled,
				ipv4_filter_status,
				ipv6_filter_required,
				ipv6_filter_status,
				nat_required,
				nat_restore_status,
				switch_wan_status,
				ipv6_disable_required,
				ipv6_init_status);
#if defined (USE_IPV6)
		ipv6_forwarding_init_failure_status =
			ipv6_boot_policy_forwarding_initialization_failure_status(
				ipv6_forwarding_enabled, ipv6_init_status);
		firewall_startup_status = rc_first_service_start_status(
			firewall_startup_status, ipv6_forwarding_init_failure_status);
#endif
		if (firewall_startup_status != 0) {
			boot_services_status = rc_first_service_start_status(
				boot_services_status, firewall_startup_status);
			if (firewall_enable_status != 0 || nat_enable_status != 0)
				logmessage(LOGNAME,
					   "Blocking WAN startup: firewall/NAT enable state could not be read (firewall=%d NAT=%d)",
					   firewall_enable_status, nat_enable_status);
			else if (switch_wan_status != 0)
				logmessage(LOGNAME, "Blocking WAN startup: switch VLAN isolation or WAN PHY readiness could not be verified (status=%d)",
					   switch_wan_status);
			else if (!ipv6_forwarding_enabled && ipv6_init_status != 0)
				logmessage(LOGNAME, "Blocking WAN startup: IPv6 forwarding must remain disabled but initialization could not verify containment (status=%d)",
					   ipv6_init_status);
			else
				logmessage(LOGNAME, "Blocking WAN startup: required NAT table or restrictive IPv4/IPv6 firewall filters could not be verified");
			errno = 0;
			ipv4_forward_disable_status = set_ipv4_forward(0);
			ipv4_forward_disable_errno = errno;
			ipv4_forward_disable_status = rc_service_start_status_with_errno(
				0, ipv4_forward_disable_status, ipv4_forward_disable_errno);
			if (ipv4_forward_disable_status != 0) {
				logmessage(LOGNAME, "failed to disable IPv4 forwarding after firewall startup rejection (status=%d)",
					   ipv4_forward_disable_status);
				boot_services_status = rc_first_service_start_status(
					boot_services_status, ipv4_forward_disable_status);
				firewall_forwarding_disable_status = rc_first_service_start_status(
					firewall_forwarding_disable_status, ipv4_forward_disable_status);
			}
#if defined (USE_IPV6)
			errno = 0;
			ipv6_forward_disable_status = set_interface_conf_int(
				"ipv6", "all", "forwarding", 0);
			ipv6_forward_disable_errno = errno;
			ipv6_forward_disable_status = rc_service_start_status_with_errno(
				0, ipv6_forward_disable_status, ipv6_forward_disable_errno);
			if (ipv6_forward_disable_status != 0) {
				logmessage(LOGNAME, "failed to disable IPv6 forwarding after firewall startup rejection (status=%d)",
					   ipv6_forward_disable_status);
				boot_services_status = rc_first_service_start_status(
					boot_services_status, ipv6_forward_disable_status);
				firewall_forwarding_disable_status = rc_first_service_start_status(
					firewall_forwarding_disable_status, ipv6_forward_disable_status);
			}
#endif
		} else {
			int wan_start_errno;

			errno = 0;
			wan_start_status = start_wan_with_remote_service_status(
				&wan_remote_service_status);
			wan_start_errno = errno;
			if (wan_start_status != 0)
				logmessage(LOGNAME, "WAN boot startup incomplete (status=%d)", wan_start_status);
			boot_services_status = rc_service_start_status_with_errno(
				boot_services_status, wan_start_status, wan_start_errno);
		}
	}

	/*
	 * Do not start any router services after the firewall rejected WAN
	 * startup unless forwarding is confirmed disabled. A degraded return
	 * would otherwise let PID 1 publish router-ready state with forwarding
	 * still enabled and the restrictive firewall unavailable.
	 */
	if (firewall_forwarding_disable_status != 0) {
		logmessage(LOGNAME,
			   "Router initialization stopped: forwarding containment after firewall rejection failed (status=%d)",
			   firewall_forwarding_disable_status);
		rc_service_lifecycle_restore_errno(firewall_forwarding_disable_status);
		return init_router_result_require_firewall_containment(
			INIT_ROUTER_RESULT_READY, firewall_forwarding_disable_status);
	}

	services_set_protected_listeners_boot_policy(
		ap_mode_status, is_ap_mode, firewall_startup_status);
	boot_scripts_start_allowed =
		firewall_startup_policy_protected_listeners_boot_allowed_checked(
			ap_mode_status, is_ap_mode, firewall_startup_status);
	vpn_server_start_allowed = firewall_startup_policy_vpn_boot_allowed(
		is_ap_mode, firewall_startup_status, wan_remote_service_status);
	errno = 0;
	vpn_server_boot_authorization_status =
		services_set_vpn_server_boot_start_allowed(vpn_server_start_allowed);
	vpn_server_boot_authorization_errno = errno;
	if (vpn_server_boot_authorization_status != 0)
		logmessage(LOGNAME,
			   "VPN boot authorization publication failed; keeping remote VPN startup denied (status=%d errno=%d)",
			   vpn_server_boot_authorization_status,
			   vpn_server_boot_authorization_errno);
	/*
	 * The optional user autostart hook can launch a VPN listener without
	 * passing through start_vpn_server()'s runtime authorization check.
	 * Publish failure must therefore also revoke the argument supplied to
	 * custom startup hooks and the listener preflight stop registry.
	 */
	vpn_server_start_allowed =
		firewall_startup_policy_vpn_autostart_allowed(
			vpn_server_start_allowed, vpn_server_boot_authorization_status);
	boot_services_status = rc_service_start_status_with_errno(
		boot_services_status, vpn_server_boot_authorization_status,
		vpn_server_boot_authorization_errno);
	upnp_start_allowed = firewall_startup_policy_upnp_boot_allowed(
		is_ap_mode, firewall_startup_status, wan_remote_service_status);
	services_set_upnp_boot_start_allowed(upnp_start_allowed);
	{
		int boot_listener_containment_status, boot_listener_containment_errno;

		errno = 0;
		boot_listener_containment_status = services_prepare_boot_listener_policy(
			boot_scripts_start_allowed, vpn_server_start_allowed,
			upnp_start_allowed);
		boot_listener_containment_errno = errno;
		if (boot_listener_containment_status != 0) {
			if (boot_listener_containment_errno <= 0)
				boot_listener_containment_errno =
					boot_listener_containment_status > 0 ?
					boot_listener_containment_status : EIO;
			logmessage(LOGNAME,
				   "Router initialization stopped: denied listener containment was not confirmed (status=%d errno=%d)",
				   boot_listener_containment_status, boot_listener_containment_errno);
			errno = boot_listener_containment_errno;
			return INIT_ROUTER_RESULT_FATAL;
		}
	}
	{
		int service_start_status = start_services_once(
			is_ap_mode, &wireless_auth_rollback_status,
			&wireless_auth_rollback_errno);

		boot_services_status = rc_first_service_start_status(boot_services_status,
								      service_start_status);
		if (wireless_auth_rollback_status != 0) {
			logmessage(LOGNAME,
				   "Router initialization stopped: wireless 802.1X rollback could not verify authenticator/radio shutdown (status=%d errno=%d)",
				   wireless_auth_rollback_status, wireless_auth_rollback_errno);
			rc_service_lifecycle_restore_errno(wireless_auth_rollback_errno);
			return INIT_ROUTER_RESULT_FATAL;
		}
	}

	{
		int led_notify_status, led_notify_errno, led_notify_error;

		errno = 0;
		led_notify_status = notify_leds_detect_link();
		led_notify_errno = errno;
		if (led_notify_status != 0) {
			led_notify_error = rc_service_start_failure_errno(
				led_notify_status, led_notify_errno);
			logmessage(LOGNAME,
				   "initial detect_link LED refresh notification failed (status=%d errno=%d)",
				   led_notify_status, led_notify_error);
		}
		boot_services_status = rc_service_start_status_with_errno(
			boot_services_status, led_notify_status, led_notify_errno);
	}

	{
		int optware_start_status, optware_start_errno;

		errno = 0;
		optware_start_status = start_rwfs_optware();
		optware_start_errno = errno;
		if (optware_start_status != 0)
			logmessage(LOGNAME,
				   "initial MTD Optware startup could not be completed (status=%d, errno=%d)",
				   optware_start_status, optware_start_errno);
		boot_services_status = rc_service_start_status_with_errno(
			boot_services_status, optware_start_status, optware_start_errno);
	}
	{
		int crontab_status = init_crontab();

		if (rc_crontab_update_requires_persistence(crontab_status)) {
			int crond_status, crond_errno, crond_error;

			storage_save_status = write_storage_to_mtd();
			if (storage_save_status != 0) {
				boot_services_status = rc_first_service_start_status(
					boot_services_status, storage_save_status);
				logmessage(LOGNAME, "initial crontab changed but MTD storage persistence failed (status=%d)",
					   storage_save_status);
			}
			/* Activate the in-memory crontab even if flash persistence failed. */
			errno = 0;
			crond_status = restart_crond();
			crond_errno = errno;
			if (crond_status != 0) {
				crond_error = rc_service_start_failure_errno(
					crond_status, crond_errno);
				logmessage(LOGNAME,
					   "crond restart after initial crontab update failed (status=%d, errno=%d)",
					   crond_status, crond_error);
			}
			boot_services_status = rc_service_start_status_with_errno(
				boot_services_status, crond_status, crond_errno);
		} else if (crontab_status != 0) {
			boot_services_status = rc_first_service_start_status(
				boot_services_status, crontab_status);
			logmessage(LOGNAME, "initial crontab update failed (status=%d)",
				   crontab_status);
		}
	}
	// system ready
	/* Install the firmware CA trust store before autostart can launch AliDDNS. */
	{
		int copyscripts_status, copyscripts_errno;
		int copyscripts_wait_status;

		errno = 0;
		copyscripts_wait_status = system("/usr/bin/copyscripts.sh");
		copyscripts_errno = errno;
		copyscripts_status = rc_service_system_command_status(
			copyscripts_wait_status, copyscripts_errno);

		if (copyscripts_status != 0)
			logmessage(LOGNAME,
				   "startup script/CA trust-store preparation failed (status=%d, wait_status=%d, errno=%d)",
				   copyscripts_status, copyscripts_wait_status,
				   copyscripts_errno);
		boot_services_status = rc_first_service_start_status(
			boot_services_status, copyscripts_status);
	}
	if (boot_scripts_start_allowed) {
		{
			int started_script_exists = 0;
			int started_script_check_status = check_if_file_exist_status(
				"/etc/storage/started_script.sh", &started_script_exists);

			if (started_script_check_status != 0) {
				logmessage(LOGNAME,
					   "cannot inspect persistent user startup script (status=%d)",
					   started_script_check_status);
				boot_services_status = rc_first_service_start_status(
					boot_services_status, started_script_check_status);
			} else if (started_script_exists) {
				int started_script_status =
					start_detached_script("/etc/storage/started_script.sh", NULL);
				int started_script_errno = errno;

				if (started_script_status != 0)
					logmessage(LOGNAME,
						   "persistent user startup script exec failed (status=%d)",
						   started_script_status);
				boot_services_status = rc_service_start_status_with_errno(
					boot_services_status, started_script_status, started_script_errno);
			}
		}
		{
			int autostart_status =
				start_detached_script("/usr/bin/autostart.sh", vpn_server_start_allowed ? "1" : "0");
			int autostart_errno = errno;

			if (autostart_status != 0)
				logmessage(LOGNAME,
					   "firmware optional-service autostart exec failed (status=%d)",
					   autostart_status);
			boot_services_status = rc_service_start_status_with_errno(
				boot_services_status, autostart_status, autostart_errno);
		}
	} else {
		logmessage(LOGNAME,
			   "Skipping persistent user startup and optional-service autostart scripts because firewall/mode authorization was not verified");
	}
	if (boot_services_status != 0)
		logmessage(LOGNAME,
			   "one or more boot service startup operations failed (first status=%d)",
			   boot_services_status);

	return init_router_result_require_firewall_containment(
		init_router_result_from_boot_status(boot_services_status),
		firewall_forwarding_disable_status);
}

/*
 * level {0: reboot, 1: halt, 2: power-off}
 */
void
shutdown_router(int level)
{
	int use_halt = (level == 1) ? 1 : 0;
	int is_ap_mode = 1;
	int ap_mode_status;
	int storage_remove_status = 0;
	int misc_stop_status, service_stop_status = 0, printer_stop_status = 0;
	int wan_stop_status, lan_wan_stop_status = 0;
	int auth_stop_status, wl_auth_stop_status, rt_auth_stop_status;
	int logger_stop_status = 0;
	int wifi_wl_stop_status = 0, wifi_rt_stop_status = 0;
	int lan_stop_status = 0;
	int forward_stop_status = 0;
	int optware_stop_status = 0;
	int rwfs_unmount_status = 0;
	int shutdown_script_status = 0;
	int shutdown_script_errno = 0, shutdown_script_wait_status = 0;
	int shutdown_service_stops_verified;
	int storage_time_status, storage_mtd_status;
	const char *script_name = SCRIPT_SHUTDOWN;

	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	if (ap_mode_status != 0) {
		is_ap_mode = 1;
		logmessage(LOGNAME,
			   "cannot determine AP/router mode during shutdown (status=%d); using AP-safe LAN teardown and skipping storage persistence",
			   ap_mode_status);
	}

	/* Prevent a late Optware start hook from racing service shutdown. */
	optware_stop_status = stop_rwfs_optware();
	if (optware_stop_status != 0)
		logmessage(LOGNAME, "MTD Optware startup worker did not stop cleanly; continuing power-down without storage persistence");
	misc_stop_status = stop_misc();
	if (misc_stop_status != 0)
		logmessage(LOGNAME, "miscellaneous service shutdown incomplete; continuing power-down without storage persistence");

	if (level < 2) {
		service_stop_status = stop_services(use_halt);
		if (service_stop_status != 0)
			logmessage(LOGNAME, "service shutdown incomplete; continuing system power-down without storage persistence");
	}

	{
		int script_exists = 0;
		int script_check_status = check_if_file_exist_status(
			script_name, &script_exists);

		if (script_check_status != 0) {
			shutdown_script_status = script_check_status > 0 ?
				script_check_status : EIO;
			logmessage(LOGNAME,
				   "cannot inspect custom shutdown script (status=%d); continuing power-down without storage persistence",
				   shutdown_script_status);
		} else if (script_exists) {
			errno = 0;
			shutdown_script_wait_status = doSystem("%s %d", script_name, level);
			shutdown_script_errno = errno;
			shutdown_script_status = rc_service_system_command_status(
				shutdown_script_wait_status, shutdown_script_errno);
			if (shutdown_script_status != 0)
				logmessage(LOGNAME,
					   "custom shutdown script failed (status=%d, wait_status=%d, errno=%d); continuing power-down without storage persistence",
					   shutdown_script_status, shutdown_script_wait_status,
					   shutdown_script_errno);
		}
	}

#if defined (USE_STORAGE)
	storage_remove_status = safe_remove_all_stor_devices(use_halt);
	if (storage_remove_status != 0)
		logmessage(LOGNAME, "storage eject incomplete; continuing power-down without storage persistence");
#endif

#if defined (USE_USB_SUPPORT)
	printer_stop_status = stop_usb_printer_spoolers();
	if (printer_stop_status != 0)
		logmessage(LOGNAME, "USB printer shutdown incomplete; continuing power-down without storage persistence");
#endif
	LED_CONTROL(LED_USB, LED_OFF);
	LED_CONTROL(LED_USB2, LED_OFF);

	wan_stop_status = stop_wan();
	if (wan_stop_status != 0)
		logmessage(LOGNAME, "WAN shutdown incomplete; continuing power-down without storage persistence");
	if (level < 2) {
		lan_wan_stop_status = stop_services_lan_wan();
		if (lan_wan_stop_status != 0)
			logmessage(LOGNAME, "LAN/WAN service shutdown incomplete; continuing power-down without storage persistence");
		forward_stop_status = set_ipv4_forward(0);
		if (forward_stop_status != 0)
			logmessage(LOGNAME, "IPv4 forwarding shutdown incomplete (status=%d)", forward_stop_status);
		lan_wan_stop_status = rc_first_service_start_status(
			lan_wan_stop_status, forward_stop_status);
	}

	if (level < 2) {
		logger_stop_status = stop_logger();
		if (logger_stop_status != 0)
			logmessage(LOGNAME, "logger shutdown incomplete; continuing power-down without storage persistence");
	}

	/*
	 * Keep each 802.1X authenticator alive until every VIF in its band is
	 * confirmed down. If radio teardown is uncertain, stopping the daemon
	 * could leave an active AP without authentication during shutdown.
	 */
	wifi_wl_stop_status = stop_wifi_all_wl();
	if (wifi_wl_stop_status != 0)
		logmessage(LOGNAME, "5GHz radio shutdown incomplete; continuing power-down without storage persistence");
	if (wireless_auth_cleanup_authenticator_allowed(wifi_wl_stop_status)) {
		wl_auth_stop_status = stop_8021x_wl();
		if (wl_auth_stop_status != 0)
			logmessage(LOGNAME, "5GHz 802.1X shutdown incomplete (status=%d)", wl_auth_stop_status);
	} else {
		wl_auth_stop_status = -ECANCELED;
		logmessage(LOGNAME,
			   "keeping 5GHz 802.1X active because radio shutdown is unconfirmed (status=%d)",
			   wifi_wl_stop_status);
	}

	wifi_rt_stop_status = stop_wifi_all_rt();
	if (wifi_rt_stop_status != 0)
		logmessage(LOGNAME, "2.4GHz radio shutdown incomplete; continuing power-down without storage persistence");
	if (wireless_auth_cleanup_authenticator_allowed(wifi_rt_stop_status)) {
		rt_auth_stop_status = stop_8021x_rt();
		if (rt_auth_stop_status != 0)
			logmessage(LOGNAME, "2.4GHz 802.1X shutdown incomplete (status=%d)", rt_auth_stop_status);
	} else {
		rt_auth_stop_status = -ECANCELED;
		logmessage(LOGNAME,
			   "keeping 2.4GHz 802.1X active because radio shutdown is unconfirmed (status=%d)",
			   wifi_rt_stop_status);
	}
	auth_stop_status = rc_first_service_start_status(
		wl_auth_stop_status, rt_auth_stop_status);
	if (auth_stop_status != 0)
		logmessage(LOGNAME, "802.1X shutdown incomplete; continuing power-down without storage persistence (status=%d)",
			   auth_stop_status);

	/*
	 * LAN teardown is part of the persistence consistency boundary. In AP
	 * mode this also waits for the identity-bound DHCP release/deconfig path;
	 * an UNKNOWN or incomplete stop must not publish a storage snapshot.
	 */
	if (level < 2) {
		lan_stop_status = stop_lan(is_ap_mode);
		if (lan_stop_status != 0)
			logmessage(LOGNAME, "LAN shutdown incomplete; continuing power-down without storage persistence (status=%d)",
				   lan_stop_status);
	}

	/* Stop Optware hooks and detach RWFS before publishing MTD storage. */
	rwfs_unmount_status = umount_rwfs_partition();
	if (rwfs_unmount_status != 0)
		logmessage(LOGNAME, "RWFS/Optware teardown incomplete; continuing power-down without storage persistence");

	/*
	 * Power-off (level 2) deliberately skips the regular service/LAN/logger
	 * stop phases below. Zero-initialized status values are not proof those
	 * teardown prerequisites ran, so only reboot/halt may publish an MTD
	 * snapshot after the checked stop results have been collected.
	 */
	shutdown_service_stops_verified =
		storage_persistence_shutdown_services_verified(
			level, service_stop_status, lan_wan_stop_status,
			logger_stop_status, lan_stop_status);

	LED_CONTROL(LED_WAN, LED_OFF);

	if (ap_mode_status == 0 && shutdown_service_stops_verified &&
	    storage_remove_status == 0 && misc_stop_status == 0 &&
	    service_stop_status == 0 && printer_stop_status == 0 &&
	    wan_stop_status == 0 && lan_wan_stop_status == 0 &&
	    auth_stop_status == 0 && logger_stop_status == 0 &&
	    wifi_wl_stop_status == 0 && wifi_rt_stop_status == 0 &&
	    lan_stop_status == 0 && optware_stop_status == 0 &&
	    rwfs_unmount_status == 0 && shutdown_script_status == 0) {
		storage_time_status = storage_save_time(10);
		storage_mtd_status = storage_persistence_mtd_may_run(storage_time_status) ?
			write_storage_to_mtd() : -1;
		if (!storage_persistence_complete(storage_time_status, storage_mtd_status))
			logmessage(LOGNAME, "storage MTD persistence failed (time status=%d, MTD status=%d); continuing power-down",
				   storage_time_status, storage_mtd_status);
	} else {
		logmessage(LOGNAME, "skipping storage MTD persistence because shutdown-hook, LAN/service teardown, RWFS/Optware or safe-eject completion was not verified");
	}


	if (use_halt) {
		int hw_nat_unload_status, hw_nat_unload_errno;

		errno = 0;
		hw_nat_unload_status = module_smart_unload_verified("hw_nat", 0);
		hw_nat_unload_errno = errno;
		if (hw_nat_unload_status != 0)
			logmessage(LOGNAME,
				   "hardware NAT module unload could not be verified (status=%d, errno=%d)",
				   hw_nat_unload_status, hw_nat_unload_errno);
	}

	LED_CONTROL(LED_LAN, LED_OFF);
	LED_CONTROL(LED_PWR, LED_OFF);
}

static int
rc_manual_toggle_radio_status(int is_5g, int requested_on)
{
	return manual_toggle_radio_status(is_5g, requested_on);
}

static int
rc_manual_change_radio_status(int is_5g, int requested_on)
{
	int was_enabled = 0;
	int status;

	status = manual_change_radio_status(is_5g, requested_on, &was_enabled);
	/* Preserve checked-NVRAM and watchdog-settling errors. */
	if (status < 0)
		return status;
	return wireless_radio_control_result(status);
}

static int
rc_notify_apply_radio_control(int is_5g, int radio_on, int manual)
{
	int operation_status;
	int status;

	/*
	 * control_radio_* already takes a checked runtime snapshot. Avoid a second
	 * snapshot here: a concurrent watchdog/manual transition could bring the
	 * radio to the requested state between reads and make a successful no-op
	 * look like a failed notification.
	 */
	if (is_5g)
		operation_status = control_radio_wl(radio_on, manual);
	else
		operation_status = control_radio_rt(radio_on, manual);

	status = wireless_radio_control_result(operation_status);
	if (status != 0)
		logmessage(LOGNAME, "%s radio notification incomplete (requested=%d, operation_status=%d)",
			   is_5g ? "5GHz" : "2.4GHz", !!radio_on, operation_status);
	return status;
}


#if defined (USE_USB_SUPPORT) || defined (USE_STORAGE)
static int
rc_notify_set_deferred_hotplug_marker(const char *event_name, const char *marker_name)
{
	int marker_status = nvram_set_int_temp(marker_name, 1);
#if defined (USE_USB_SUPPORT)
	if (marker_status == 0)
		storage_note_deferred_usb_event(event_name);
#endif
	if (marker_status != 0) {
		rc_deferred_hotplug_retry_mask = rc_notify_hotplug_retry_record(
			rc_deferred_hotplug_retry_mask, event_name, marker_status);
		logmessage(LOGNAME, "cannot persist deferred event %s in %s (status=%d); retry scheduled",
			   event_name, marker_name, marker_status);
	}
	return marker_status;
}
#endif


static void
rc_notify_schedule_alarm_earliest(unsigned int delay)
{
	/* Notification retries must share PID 1's alarm-failure polling fallback. */
	init_schedule_alarm_earliest(delay);
}


int
rc_notify_schedule_deferred_hotplug_retry(const char *event_name)
{
	unsigned int retry_flag;
	int saved_errno;

	retry_flag = rc_notify_hotplug_retry_flag(event_name);
	if (retry_flag == 0)
		return EINVAL;

	if (getpid() == 1) {
		rc_deferred_hotplug_retry_mask = rc_notify_hotplug_retry_record(
			rc_deferred_hotplug_retry_mask, event_name, EIO);
		rc_notify_schedule_alarm_earliest(5U);
		return 0;
	}

	if (notify_rc_status(event_name) == 0)
		return 0;
	saved_errno = errno > 0 ? errno : EIO;
	logmessage(LOGNAME,
		   "cannot queue deferred hotplug retry %s from short-lived process (errno=%d)",
		   event_name, saved_errno);
	errno = saved_errno;
	return saved_errno;
}


void
rc_notify_retry_deferred_hotplug_events(void)
{
	static const struct { const char *event_name; unsigned int flag; } retry_events[] = {
		{ "on_hotplug_usb_printer", RC_NOTIFY_HOTPLUG_RETRY_PRINTER_PLUG },
		{ "on_unplug_usb_printer", RC_NOTIFY_HOTPLUG_RETRY_PRINTER_UNPLUG },
		{ "on_hotplug_usb_modem", RC_NOTIFY_HOTPLUG_RETRY_MODEM_PLUG },
		{ "on_unplug_usb_modem", RC_NOTIFY_HOTPLUG_RETRY_MODEM_UNPLUG },
		{ "on_hotplug_mass_storage", RC_NOTIFY_HOTPLUG_RETRY_STORAGE_PLUG },
		{ "on_unplug_mass_storage", RC_NOTIFY_HOTPLUG_RETRY_STORAGE_UNPLUG }
	};
	unsigned int pending = rc_deferred_hotplug_retry_mask, queued = 0;
	int queue_fd, incomplete_fd, queue_lock_fd, i, marker_status, signal_status, saved_errno;
	if (!pending) return;
	queue_fd = rc_notify_queue_open_dir(DIR_RC_NOTIFY, 0);
	if (queue_fd < 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot open RC notification queue for deferred USB retry (errno=%d)", saved_errno);
		rc_notify_schedule_alarm_earliest(5U);
		return;
	}
	incomplete_fd = rc_notify_queue_open_dir(DIR_RC_INCOMPLETE, 0);
	if (incomplete_fd < 0) {
		saved_errno = errno ? errno : EIO;
		close(queue_fd);
		logmessage(LOGNAME, "cannot open incomplete-marker directory for deferred USB retry (errno=%d)", saved_errno);
		rc_notify_schedule_alarm_earliest(5U);
		return;
	}
	queue_lock_fd = rc_notify_queue_lock_acquire(incomplete_fd, 0);
	if (queue_lock_fd < 0) {
		saved_errno = errno ? errno : EIO;
		close(incomplete_fd);
		close(queue_fd);
		logmessage(LOGNAME, "cannot lock notification completion markers for deferred USB retry (errno=%d)", saved_errno);
		rc_notify_schedule_alarm_earliest(5U);
		return;
	}
	for (i = 0; i < (int)(sizeof(retry_events) / sizeof(retry_events[0])); ++i) {
		if (!(pending & retry_events[i].flag)) continue;
		marker_status = rc_notify_queue_touch_at(queue_fd, retry_events[i].event_name, 0);
		if (marker_status < 0) {
			saved_errno = errno ? errno : EIO;
			logmessage(LOGNAME, "cannot requeue deferred USB event %s (errno=%d)", retry_events[i].event_name, saved_errno);
			continue;
		}
		queued |= retry_events[i].flag;
	}
	if (rc_notify_queue_lock_release(queue_lock_fd) != 0) {
		saved_errno = errno ? errno : EIO;
		logmessage(LOGNAME, "cannot release notification completion lock after deferred USB retry (errno=%d)", saved_errno);
	}
	close(queue_lock_fd);
	close(incomplete_fd);
	close(queue_fd);
	if (queued) {
		signal_status = kill(1, SIGUSR1);
		if (signal_status != 0) {
			saved_errno = errno ? errno : EIO;
			logmessage(LOGNAME, "cannot wake PID 1 for deferred USB event retry (errno=%d)", saved_errno);
		}
		rc_deferred_hotplug_retry_mask = rc_notify_hotplug_retry_complete(pending, queued, signal_status);
	}
	if (rc_deferred_hotplug_retry_mask) rc_notify_schedule_alarm_earliest(5U);
}


static rc_notify_read_retry_state_t rc_notify_read_retry_state = { 0 };

static void
rc_notify_schedule_read_retry(const char *operation, int read_status)
{
	if (read_status <= 0)
		read_status = EIO;
	rc_notify_read_retry_state_record(&rc_notify_read_retry_state,
					  read_status);

	/*
	 * SIGALRM is shared by deferred PID 1 work. Preserve whichever retry
	 * deadline is already earliest instead of postponing it.
	 */
	rc_notify_schedule_alarm_earliest(RC_NOTIFY_READ_RETRY_DELAY_SECONDS);

	logmessage(LOGNAME,
		   "RC notification queue %s failed (errno=%d); retry scheduled",
		   operation ? operation : "read", read_status);
}

void
handle_notifications(void)
{
	int i, stop_handle = 0, queue_pending = 0;
	int notify_dir_fd, incomplete_dir_fd, queue_fd;
	int queue_read_error = 0;
	DIR *directory;
	struct dirent *pending_entry;

	/* An explicit SIGUSR1 pass supersedes any delayed read-error retry. */
	rc_notify_read_retry_state_take(&rc_notify_read_retry_state);

	notify_dir_fd = rc_notify_queue_open_dir(DIR_RC_NOTIFY, 0);
	if (notify_dir_fd < 0) {
		rc_notify_schedule_read_retry("open notification directory", errno);
		return;
	}
	incomplete_dir_fd = rc_notify_queue_open_dir(DIR_RC_INCOMPLETE, 0);
	if (incomplete_dir_fd < 0) {
		int open_error = errno;

		close(notify_dir_fd);
		rc_notify_schedule_read_retry("open incomplete-marker directory",
					      open_error);
		return;
	}
	directory = fdopendir(notify_dir_fd);
	if (!directory) {
		int directory_error = errno;

		close(notify_dir_fd);
		close(incomplete_dir_fd);
		rc_notify_schedule_read_retry("open notification directory stream",
					      directory_error);
		return;
	}
	queue_fd = dirfd(directory);
	if (queue_fd < 0) {
		int directory_error = errno;

		closedir(directory);
		close(incomplete_dir_fd);
		rc_notify_schedule_read_retry("obtain notification directory descriptor",
					      directory_error);
		return;
	}

	// handle max 10 requests at once (prevent deadlock)
	for (i = 0; i < RC_NOTIFY_BATCH_LIMIT; i++)
	{
		struct dirent *entry;
		int action_result = 0;
		int marker_error, marker_status, marker_unsafe, unlink_status;
		int dequeue_lock_fd, dequeue_skip, dequeue_release_status;
		
		errno = 0;
		entry = readdir(directory);
		if (!entry) {
			if (errno != 0 && queue_read_error == 0)
				queue_read_error = errno;
			break;
		}
		if (strcmp(entry->d_name, ".") == 0)
			continue;
		if (strcmp(entry->d_name, "..") == 0)
			continue;
		
		if (!rc_notify_event_name_is_safe(entry->d_name))
			continue;

		/*
		 * Serialize marker validation and dequeue with producers. Without this
		 * lock, a producer can observe the old marker after our validation,
		 * coalesce its request into that marker, and then have the consumer
		 * unlink it before dispatching only one action.
		 */
		dequeue_skip = 0;
		dequeue_lock_fd = rc_notify_queue_lock_acquire(incomplete_dir_fd, 0);
		if (dequeue_lock_fd < 0) {
			marker_error = errno > 0 ? errno : EIO;
			if (queue_read_error == 0)
				queue_read_error = marker_error;
			logmessage(LOGNAME,
				   "Notification %s dequeue deferred because marker lock failed (errno=%d)",
				   entry->d_name, marker_error);
			continue;
		}

		/*
		 * Only a positively identified unsafe marker may be purged. An I/O
		 * failure leaves its identity UNKNOWN, so retain it and retry later.
		 * Both the check and removal stay inside the producer's queue lock.
		 */
		marker_status = rc_notify_queue_marker_is_safe_at_ex(
			queue_fd, entry->d_name, 0, &marker_unsafe);
		if (marker_status != 0) {
			marker_error = errno > 0 ? errno : EIO;
			if (marker_error == ENOENT) {
				dequeue_skip = 1;
			} else if (marker_unsafe) {
				unlink_status = rc_notify_queue_unlinkat_retry(
					queue_fd, entry->d_name, 0);
				if (unlink_status != 0 && errno != ENOENT &&
				    queue_read_error == 0)
					queue_read_error = errno > 0 ? errno : EIO;
				dequeue_skip = 1;
			} else {
				if (queue_read_error == 0)
					queue_read_error = marker_error;
				dequeue_skip = 1;
			}
		}

		/* Do not dispatch an event until its queue marker is removed. */
		if (!dequeue_skip &&
		    rc_notify_queue_unlinkat_retry(queue_fd, entry->d_name, 0) != 0) {
			marker_error = errno > 0 ? errno : EIO;
			if (marker_error != ENOENT && queue_read_error == 0)
				queue_read_error = marker_error;
			dequeue_skip = 1;
		}

		dequeue_release_status = rc_notify_queue_lock_release(dequeue_lock_fd);
		if (dequeue_release_status != 0) {
			marker_error = errno > 0 ? errno : EIO;
			if (queue_read_error == 0)
				queue_read_error = marker_error;
			logmessage(LOGNAME,
				   "Notification %s dequeue lock release failed (errno=%d)",
				   entry->d_name, marker_error);
		}
		close(dequeue_lock_fd);
		if (dequeue_skip)
			continue;

		/*
		 * A per-service notification can be the first event after AP boot
		 * transitions to router mode. Reconcile before taking any service
		 * lifecycle lock; service start gates below remain pure checks.
		 */
		{
			int listener_policy_status =
				services_reconcile_protected_listener_boot_mode();
			if (listener_policy_status != 0) {
				int listener_policy_errno = errno > 0 ? errno : EIO;

				logmessage(LOGNAME,
					   "protected listener mode reconciliation failed before %s (status=%d, errno=%d)",
					   entry->d_name, listener_policy_status,
					   listener_policy_errno);
				action_result = rc_notify_merge_action_result(
					action_result, listener_policy_status);
				errno = listener_policy_errno;
			}
		}

		printf("rc notification: %s\n", entry->d_name);

		/* Take the appropriate action. */
		if (!strcmp(entry->d_name, RCN_RESTART_REBOOT))
		{
			int shutdown_status = sys_exit();

			action_result = rc_notify_merge_action_result(
				action_result, shutdown_status);
			if (shutdown_status == 0)
				stop_handle = 1;
			else {
				int shutdown_error = errno > 0 ? errno : EIO;

				logmessage(LOGNAME,
					   "Reboot notification could not request PID 1 shutdown (status=%d errno=%d)",
					   shutdown_status, shutdown_error);
			}
		}
		else if (!strcmp(entry->d_name, "flash_firmware"))
		{
			stop_handle = 1;
			action_result = rc_notify_merge_action_result(
				action_result, flash_firmware());
		}
#if defined (USE_IPV6)
		else if (!strcmp(entry->d_name, RCN_RESTART_IPV6))
		{
			int is_ap_mode, ap_mode_status;
			int ipv6_forwarding_enabled = 0, ipv6_forwarding_status;
			int ipv6_restart_status;
			int updated_ipv6_type, type_read_status;

			ap_mode_status = get_ap_mode_status(&is_ap_mode);
			if (ap_mode_status != 0) {
				logmessage(LOGNAME,
					   "AP/router mode is unavailable; applying an AP-safe IPv6 restart with forwarding disabled (status=%d)",
					   ap_mode_status);
				action_result = rc_notify_merge_action_result(
					action_result, ap_mode_status);
				/*
				 * A router-to-AP transition may be the reason this read failed.
				 * Do not leave forwarding enabled from the previous mode merely
				 * because the current mode snapshot is temporarily unavailable.
				 */
				ipv6_restart_status = full_restart_ipv6_with_forwarding(
					nvram_ipv6_type, 0);
				action_result = rc_notify_merge_action_result(
					action_result, ipv6_restart_status);
			} else {
				/*
				 * IPv6 host services still need restarting in AP mode, but
				 * global forwarding must remain disabled after a router-to-AP
				 * transition. The same policy keeps unreadable modes fail-closed
				 * at boot and here.
				 */
				ipv6_forwarding_status =
					ipv6_boot_policy_forwarding_enabled_status(
						1, is_ap_mode, &ipv6_forwarding_enabled);
				if (ipv6_forwarding_status != 0) {
					errno = ipv6_forwarding_status;
					logmessage(LOGNAME,
						   "IPv6 restart skipped because forwarding mode could not be resolved (status=%d)",
						   ipv6_forwarding_status);
					action_result = rc_notify_merge_action_result(
						action_result, ipv6_forwarding_status);
				} else {
					ipv6_restart_status = full_restart_ipv6_with_forwarding(
						nvram_ipv6_type, ipv6_forwarding_enabled);
					action_result = rc_notify_merge_action_result(
						action_result, ipv6_restart_status);
					if (ipv6_restart_should_publish_type(ipv6_restart_status)) {
						type_read_status = get_ipv6_type_status(&updated_ipv6_type);
						if (type_read_status == 0)
							nvram_ipv6_type = updated_ipv6_type;
						else {
							errno = type_read_status;
							logmessage(LOGNAME,
								   "IPv6 restart completed but service type cache could not be refreshed (status=%d)",
								   type_read_status);
							action_result = rc_notify_merge_action_result(
								action_result, type_read_status);
						}
					}
				}
			}
		}
		else if (strcmp(entry->d_name, RCN_RESTART_RADV) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_dhcpd());
		}
#endif
		else if (!strcmp(entry->d_name, RCN_RESTART_WAN))
		{
			action_result = rc_notify_merge_action_result(
				action_result, full_restart_wan());
		}
		else if (!strcmp(entry->d_name, RCN_RESTART_LAN))
		{
			action_result = rc_notify_merge_action_result(action_result, full_restart_lan());
		}
		else if (!strcmp(entry->d_name, "stop_whole_wan"))
		{
			action_result = rc_notify_merge_action_result(action_result, stop_wan());
		}
		else if (!strcmp(entry->d_name, RCN_RESTART_IPTV))
		{
			int is_ap_mode = 0, ap_mode_status;
			int listener_policy_status;
			int firewall_status = 0;
			int firewall_rules_status = 0;

			ap_mode_status = get_ap_mode_status(&is_ap_mode);
			if (ap_mode_status != 0) {
				action_result = rc_notify_merge_action_result(
					action_result,
					services_refresh_protected_listeners_runtime_policy(
						ap_mode_status, is_ap_mode, EIO));
				logmessage(LOGNAME,
					   "IPTV restart skipped because AP/router mode cannot be verified (status=%d)",
					   ap_mode_status);
				action_result = rc_notify_merge_action_result(
						action_result, ap_mode_status);
			} else {
				/*
				 * An IPTV notification can be the only event delivered for an
				 * AP-boot to router-mode transition. Revoke the AP boot listener
				 * exception before starting wildcard-bound IPTV proxies.
				 */
				listener_policy_status =
					services_revoke_ap_boot_listener_exception_on_router_mode(
						ap_mode_status, is_ap_mode);
				if (listener_policy_status != 0) {
					logmessage(LOGNAME,
						   "IPTV restart skipped because AP-boot listener containment failed (status=%d)",
						   listener_policy_status);
					action_result = rc_notify_merge_action_result(
						action_result, listener_policy_status);
				} else {
					action_result = rc_notify_merge_action_result(
							action_result, restart_iptv(is_ap_mode));
				}
				/* The IPTV restart can overlap a router/AP mode change. Re-read
				 * the mode before deciding whether firewall rules were applied. */
				ap_mode_status = get_ap_mode_status(&is_ap_mode);
				if (ap_mode_status != 0) {
					action_result = rc_notify_merge_action_result(
							action_result, ap_mode_status);
				}
				if (ap_mode_status == 0 && !is_ap_mode) {
					firewall_status = restart_firewall_with_upnp_lifecycle_lock_status(
						&firewall_rules_status);
					action_result = rc_notify_merge_action_result(
							action_result, firewall_status);
				}
				action_result = rc_notify_merge_action_result(
					action_result,
					services_refresh_protected_listeners_runtime_policy(
						ap_mode_status, is_ap_mode, firewall_rules_status));
			}
		}
		else if(!strcmp(entry->d_name, "deferred_wan_connect"))
		{
			action_result = rc_notify_merge_action_result(
				action_result, deferred_wan_connect());
		}
		else if(!strcmp(entry->d_name, "auto_wan_reconnect"))
		{
			action_result = rc_notify_merge_action_result(
				action_result, auto_wan_reconnect());
		}
		else if(!strcmp(entry->d_name, "auto_wan_reconnect_pause"))
		{
			action_result = rc_notify_merge_action_result(
				action_result, auto_wan_reconnect_pause());
		}
		else if(!strcmp(entry->d_name, "manual_wan_reconnect"))
		{
			action_result = rc_notify_merge_action_result(
				action_result, manual_wan_reconnect());
		}
		else if(!strcmp(entry->d_name, "manual_wan_disconnect"))
		{
			action_result = rc_notify_merge_action_result(
				action_result, manual_wan_disconnect());
		}
		else if(!strcmp(entry->d_name, "manual_wisp_reassoc"))
		{
			action_result = rc_notify_merge_action_result(
				action_result, manual_wisp_reassoc());
		}
		else if(!strcmp(entry->d_name, RCN_MANUAL_DDNS_UPDATE))
		{
			action_result = rc_notify_merge_action_result(action_result,
										  notify_ddns_manual_update());
		}
		else if(!strcmp(entry->d_name, "manual_ddns_hostname_check"))
		{
			action_result = rc_notify_merge_action_result(
				action_result, manual_ddns_hostname_check());
		}
#if defined (USE_USB_SUPPORT)
		else if (!strcmp(entry->d_name, RCN_RESTART_MODEM))
		{
			int wan_stopped = 0;
			int transition_failed = 0;
			int wan_stop_status = 0;
			int module_reload_status = 0;
			int modules_reloaded = 0;
			int modem_identity_status;
			int modem_settings_status;
			int need_restart_wan = 0;
			int modem_rule = 0, modem_type = 0;

			modem_settings_status = rc_modem_read_nvram_settings_status(
				rc_boot_nvram_read_int_status, &modem_rule, &modem_type);
			if (modem_settings_status != 0) {
				logmessage("USB",
					   "refusing modem module/service restart: cannot read modem configuration (status=%d)",
					   modem_settings_status);
				action_result = rc_notify_merge_action_result(
					action_result, modem_settings_status);
				transition_failed = 1;
			}

			if (!transition_failed) {
				modem_identity_status = get_usb_modem_wan_status(
					0, &need_restart_wan);
				if (!modem_wan_restart_allowed(modem_identity_status)) {
					logmessage("USB",
						   "refusing modem module/service restart: WAN modem identity is unknown (status=%d)",
						   modem_identity_status);
					action_result = rc_notify_merge_action_result(
						action_result, modem_identity_status);
					transition_failed = 1;
				}
			}
			if (!transition_failed && nvram_modem_rule != modem_rule)
			{
				if (need_restart_wan) {
					wan_stop_status = stop_wan();
					if (wan_stop_status != 0) {
						action_result = rc_notify_merge_action_result(
							action_result, wan_stop_status);
						transition_failed = 1;
					} else {
						wan_stopped = 1;
					}
				}
				if (!transition_failed) {
					if (modem_rule > 0) {
						module_reload_status =
							rc_modem_module_reload_cache_publish(
								reload_modem_modules(modem_type, 1),
								&nvram_modem_rule, modem_rule);
						if (module_reload_status != 0) {
							logmessage("USB",
								   "modem rule transition failed; retaining previous cache for retry (status=%d)",
								   module_reload_status);
							action_result = rc_notify_merge_action_result(
								action_result, module_reload_status);
							transition_failed = 1;
						} else {
							modules_reloaded = 1;
						}
					} else {
						module_reload_status =
							rc_modem_module_reload_cache_publish(
								unload_modem_modules(),
								&nvram_modem_rule, modem_rule);
						if (module_reload_status != 0) {
							logmessage("USB",
								   "modem rule disable transition failed; retaining previous cache for retry (status=%d)",
								   module_reload_status);
							action_result = rc_notify_merge_action_result(
								action_result, module_reload_status);
							transition_failed = 1;
						}
					}
				}
			}
			if (!transition_failed && nvram_modem_type != modem_type)
			{
				if (nvram_modem_type == 3 || modem_type == 3) {
					if (modem_rule > 0 && !modules_reloaded) {
						if (need_restart_wan && !wan_stopped) {
							wan_stop_status = stop_wan();
							if (wan_stop_status != 0) {
								action_result = rc_notify_merge_action_result(
									action_result, wan_stop_status);
								transition_failed = 1;
							} else {
								wan_stopped = 1;
							}
						}
						if (!transition_failed) {
							module_reload_status =
								rc_modem_module_reload_cache_publish(
									reload_modem_modules(modem_type, 1),
									&nvram_modem_type, modem_type);
							if (module_reload_status != 0) {
								logmessage("USB",
									   "modem type transition failed; retaining previous cache for retry (status=%d)",
									   module_reload_status);
								action_result = rc_notify_merge_action_result(
									action_result, module_reload_status);
								transition_failed = 1;
							}
						}
					}
				}
				if (!transition_failed)
					nvram_modem_type = modem_type;
			}
			if (!transition_failed && need_restart_wan)
				action_result = rc_notify_merge_action_result(
					action_result, full_restart_wan());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_SPOOLER) == 0)
		{
			action_result = rc_notify_merge_action_result(
				action_result, restart_usb_printer_spoolers());
		}
		else if (!strcmp(entry->d_name, "on_hotplug_usb_printer"))
		{
			// deferred run usb printer daemons
			action_result = rc_notify_merge_action_result(
				action_result,
				rc_notify_set_deferred_hotplug_marker("on_hotplug_usb_printer", "usb_hotplug_lp"));
			rc_notify_schedule_alarm_earliest(5U);
		}
		else if (!strcmp(entry->d_name, "on_unplug_usb_printer"))
		{
			// deferred stop usb printer daemons
			action_result = rc_notify_merge_action_result(
				action_result,
				rc_notify_set_deferred_hotplug_marker("on_unplug_usb_printer", "usb_unplug_lp"));
			rc_notify_schedule_alarm_earliest(5U);
		}
		else if (!strcmp(entry->d_name, "on_hotplug_usb_modem"))
		{
			// deferred run usb modem to wan
			action_result = rc_notify_merge_action_result(
				action_result,
				rc_notify_set_deferred_hotplug_marker("on_hotplug_usb_modem", "usb_hotplug_md"));
			rc_notify_schedule_alarm_earliest(5U);
		}
		else if (!strcmp(entry->d_name, "on_unplug_usb_modem"))
		{
			// deferred restart wan
			action_result = rc_notify_merge_action_result(
				action_result,
				rc_notify_set_deferred_hotplug_marker("on_unplug_usb_modem", "usb_unplug_md"));
			rc_notify_schedule_alarm_earliest(5U);
		}
#endif
#if defined (USE_STORAGE)
		else if (!strcmp(entry->d_name, "on_hotplug_mass_storage"))
		{
			// deferred run stor apps
			action_result = rc_notify_merge_action_result(
				action_result,
				rc_notify_set_deferred_hotplug_marker("on_hotplug_mass_storage", "usb_hotplug_ms"));
			rc_notify_schedule_alarm_earliest(5U);
		}
		else if (!strcmp(entry->d_name, "on_unplug_mass_storage"))
		{
			action_result = rc_notify_merge_action_result(action_result, umount_ejected());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_HDDTUNE) == 0)
		{
			int hddtune_status, hddtune_errno;
			int hddtune_wait_status;

			errno = 0;
			hddtune_wait_status = system("/sbin/hddtune.sh");
			hddtune_errno = errno;
			hddtune_status = rc_service_system_command_status(
				hddtune_wait_status, hddtune_errno);

			if (hddtune_status != 0)
				logmessage(LOGNAME,
					   "HDD tuning script failed (status=%d, wait_status=%d, errno=%d)",
					   hddtune_status, hddtune_wait_status, hddtune_errno);
			action_result = rc_notify_merge_action_result(action_result,
							      hddtune_status);
			{
				int pagecache_status = set_pagecache_reclaim();

				if (pagecache_status != 0)
					logmessage(LOGNAME,
						   "page-cache reclaim refresh after HDD tuning failed (status=%d)",
						   pagecache_status);
				action_result = rc_notify_merge_action_result(
					action_result, pagecache_status);
			}
		}
#if defined(APP_FTPD)
		else if (strcmp(entry->d_name, RCN_RESTART_FTPD) == 0)
		{
			action_result = rc_notify_merge_action_result(
				action_result, restart_ftpd());
		}
#endif
#if defined(APP_SMBD)
		else if (strcmp(entry->d_name, RCN_RESTART_SMBD) == 0)
		{
			action_result = rc_notify_merge_action_result(
				action_result, restart_smbd());
		}
#endif
#if defined(APP_NFSD)
		else if (strcmp(entry->d_name, RCN_RUN_NFSD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, run_nfsd());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_NFSD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_nfsd());
		}
#endif
#if defined(APP_MINIDLNA)
		else if (strcmp(entry->d_name, "restart_dms_rescan") == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_dms(1));
		}
		else if (strcmp(entry->d_name, RCN_RESTART_DMS) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_dms(0));
		}
#endif
#if defined(APP_FIREFLY)
		else if (strcmp(entry->d_name, RCN_RESTART_ITUNES) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_itunes());
		}
#endif
#if defined(APP_TRMD)
		else if (strcmp(entry->d_name, RCN_RESTART_TRMD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_torrent());
		}
#endif
#if defined(APP_ARIA)
		else if (strcmp(entry->d_name, RCN_RESTART_ARIA) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_aria());
		}
#endif
#endif
		else if (strcmp(entry->d_name, RCN_RESTART_HTTPD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_httpd());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_TELNETD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, run_telnetd());
		}
#if defined(APP_SSHD)
		else if (strcmp(entry->d_name, RCN_RESTART_SSHD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_sshd());
		}
#endif
#if defined(APP_SCUT)
		else if (strcmp(entry->d_name, RCN_RESTART_SCUT) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_scutclient());
		}
		else if (strcmp(entry->d_name, "stop_scutclient") == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, stop_scutclient());
		}
#endif
#if defined(APP_MENTOHUST)
		else if (strcmp(entry->d_name, RCN_RESTART_MENTOHUST) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_mentohust());
		}
		else if (strcmp(entry->d_name, "stop_mentohust") == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, stop_mentohust());
		}
#endif
#if defined(APP_TTYD)
		else if (strcmp(entry->d_name, RCN_RESTART_TTYD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_ttyd());
		}
#endif
#if defined(APP_SHADOWSOCKS)
		else if (strcmp(entry->d_name, RCN_RESTART_SHADOWSOCKS) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_ss());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_SS_TUNNEL) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_ss_tunnel());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_CHNROUTE_UPD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, update_chnroute());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_GFWLIST_UPD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, update_gfwlist());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_DLINK) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, update_dlink());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_REDLINK) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, reset_dlink());
		}
#endif
#if defined(APP_VLMCSD)
		else if (strcmp(entry->d_name, RCN_RESTART_VLMCSD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_vlmcsd());
			action_result = rc_notify_merge_action_result(action_result, restart_dhcpd());
		}
#endif
#if defined(APP_IPERF3)
		else if (strcmp(entry->d_name, RCN_RESTART_IPERF3) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_iperf3());
		}
#endif
#if defined(APP_ALIDDNS)
		else if (strcmp(entry->d_name, RCN_RESTART_ALIDDNS) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_aliddns());
		}
#endif
#if defined(APP_ZEROTIER)
		else if (strcmp(entry->d_name, RCN_RESTART_ZEROTIER) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_zerotier());
		}
#endif
#if defined(APP_DDNSTO)
		else if (strcmp(entry->d_name, RCN_RESTART_DDNSTO) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_ddnsto());
		}
#endif

#if defined(APP_ALDRIVER)
		else if (strcmp(entry->d_name, RCN_RESTART_ALDRIVER) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_aldriver());
		}
#endif
#if defined(APP_WIREGUARD)
		else if (strcmp(entry->d_name, RCN_RESTART_WIREGUARD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_wireguard());
		}
#endif
#if defined(APP_SQM)
		else if (strcmp(entry->d_name, RCN_RESTART_SQM) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_sqm());
		}
#endif
#if defined(APP_ADBYBY)
		else if (strcmp(entry->d_name, RCN_RESTART_ADBYBY) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_adbyby());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_UPDATEADB) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, update_adb());
		}
#endif
#if defined(APP_ADGUARDHOME)
		else if (strcmp(entry->d_name, RCN_RESTART_ADGUARDHOME) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_adguardhome());
		}
#endif
#if defined(APP_SMARTDNS)
		else if (strcmp(entry->d_name, RCN_RESTART_SMARTDNS) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_smartdns());
		}
#endif
#if defined(APP_FRP)
		else if (strcmp(entry->d_name, RCN_RESTART_FRP) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_frp());
		}
#endif
#if defined(APP_DNSFORWARDER)
		else if (strcmp(entry->d_name, RCN_RESTART_DNSFORWARDER) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_dnsforwarder());
		}
#endif
#if defined(APP_SMBD) || defined(APP_NMBD)
		else if (strcmp(entry->d_name, RCN_RESTART_NMBD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_nmbd());
			action_result = rc_notify_merge_action_result(action_result, restart_dhcpd());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_WINS) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_nmbd());
			action_result = rc_notify_merge_action_result(action_result, restart_dhcpd());
			action_result = rc_notify_merge_action_result(action_result, reapply_vpn_server());
		}
#endif
		else if (strcmp(entry->d_name, RCN_RESTART_LLTD) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_lltd());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_ADSC) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_infosvr());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_CROND) == 0)
		{
			action_result = rc_notify_merge_action_result(
				action_result, restart_crond());
		}
		else if (strcmp(entry->d_name, RCN_REAPPLY_VPNSVR) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, reapply_vpn_server());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_VPNSVR) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_vpn_server());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_VPNCLI) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_vpn_client());
		}
		else if (strcmp(entry->d_name, "start_vpn_client") == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, start_vpn_client());
		}
		else if (strcmp(entry->d_name, "stop_vpn_client") == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, stop_vpn_client());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_DDNS) == 0)
		{
			action_result = rc_notify_merge_action_result(
				action_result, restart_ddns());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_DI) == 0)
		{
			int is_ap_mode, ap_mode_status;

			ap_mode_status = get_ap_mode_status(&is_ap_mode);
			if (ap_mode_status != 0) {
				logmessage(LOGNAME,
					   "Internet detection skipped because AP/router mode cannot be verified (status=%d)",
					   ap_mode_status);
				action_result = rc_notify_merge_action_result(
					action_result, ap_mode_status);
			} else if (is_ap_mode) {
				action_result = rc_notify_merge_action_result(
					action_result, notify_run_detect_internet(2));
			} else {
				unsigned long wan_address;
				int wan_ip_available = 0, wan_ip_status;

				/* get_wan_ip4() reports checked identity/probe errors through errno. */
				errno = 0;
				wan_address = get_wan_ip4(0);
				wan_ip_status = rc_wan_ip4_lookup_status(
					(wan_address == INADDR_ANY && errno > 0) ? errno : 0,
					wan_address != INADDR_ANY, &wan_ip_available);
				if (wan_ip_status != 0) {
					logmessage(LOGNAME,
						   "Internet detection skipped because WAN address cannot be verified (status=%d)",
						   wan_ip_status);
					action_result = rc_notify_merge_action_result(
						action_result, wan_ip_status);
				} else if (wan_ip_available) {
					action_result = rc_notify_merge_action_result(
						action_result, notify_run_detect_internet(2));
				}
			}
		}
		else if (strcmp(entry->d_name, RCN_RESTART_DHCPD) == 0)
		{
			int is_ap_mode, ap_mode_status;

			ap_mode_status = get_ap_mode_status(&is_ap_mode);
			if (ap_mode_status != 0) {
				logmessage(LOGNAME,
					   "DHCP service restart skipped because AP/router mode cannot be verified (status=%d)",
					   ap_mode_status);
				action_result = rc_notify_merge_action_result(
					action_result, ap_mode_status);
			} else if (is_ap_mode) {
				int hosts_status = update_hosts_ap();

				action_result = rc_notify_merge_action_result(action_result, hosts_status);
				if (hosts_status == 0)
					action_result = rc_notify_merge_action_result(action_result, restart_dhcpd());
			} else {
				action_result = rc_notify_merge_action_result(action_result, restart_dhcpd());
			}
		}
		else if (strcmp(entry->d_name, RCN_RESTART_NETWORKMAP) == 0)
		{
			action_result = rc_notify_merge_action_result(
				action_result, restart_networkmap());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_UPNP) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_upnp());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_SWITCH_CFG) == 0)
		{
			int is_ap_mode, ap_mode_status;

			ap_mode_status = get_ap_mode_status(&is_ap_mode);
			if (ap_mode_status != 0) {
				logmessage(LOGNAME,
					   "bridge configuration skipped because AP/router mode cannot be verified (status=%d)",
					   ap_mode_status);
				action_result = rc_notify_merge_action_result(
					action_result, ap_mode_status);
			} else {
				action_result = rc_notify_merge_action_result(
					action_result, config_bridge(is_ap_mode));
			}
			action_result = rc_notify_merge_action_result(action_result, switch_config_base());
			action_result = rc_notify_merge_action_result(action_result, switch_config_storm());
			action_result = rc_notify_merge_action_result(action_result, switch_config_link());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_SWITCH_VLAN) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_switch_config_vlan());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_SYSLOG) == 0)
		{
			int logger_stop_status = stop_logger();
			if (logger_stop_status != 0) {
				logmessage(LOGNAME, "syslog restart aborted because existing logger daemons did not stop (status=%d)",
					   logger_stop_status);
				action_result = -1;
			} else if (start_logger(0) != 0) {
				logmessage(LOGNAME, "syslog restart failed while starting replacement logger daemons");
				action_result = -1;
			}
		}
		else if (strcmp(entry->d_name, RCN_RESTART_WDG) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, restart_watchdog_cpu());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_TWEAKS) == 0)
		{
			action_result = rc_notify_merge_action_result(action_result, notify_leds_detect_link());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_NETFILTER) == 0)
		{
			int conntrack_status;
			int nat_module_status = 0;
			int firewall_status = 0;
			int firewall_rules_status = 0;
			int current_is_ap_mode = 0;
			int current_mode_status;
			int listener_mode_status;
			int listener_firewall_status;
			int router_mode_status = update_router_mode();

			if (router_mode_status == 0) {
				nat_module_status = reload_nat_modules();
				action_result = rc_notify_merge_action_result(
					action_result, nat_module_status);
				firewall_status = restart_firewall_with_upnp_lifecycle_lock_status(
					&firewall_rules_status);
				action_result = rc_notify_merge_action_result(
					action_result, firewall_status);
			} else {
				logmessage(LOGNAME,
					   "skipping NAT/firewall reload because router-mode NVRAM refresh failed (status=%d)",
					   router_mode_status);
				action_result = rc_notify_merge_action_result(action_result, router_mode_status);
			}

			current_mode_status = get_ap_mode_status(&current_is_ap_mode);
			listener_mode_status = rc_first_service_start_status(
				router_mode_status, current_mode_status);
			listener_firewall_status = rc_first_service_start_status(
				nat_module_status, firewall_rules_status);
			action_result = rc_notify_merge_action_result(
				action_result,
				services_refresh_protected_listeners_runtime_policy(
					listener_mode_status, current_is_ap_mode,
					listener_firewall_status));

			/*
			 * Conntrack entries are invalidated only after a complete mode,
			 * helper-module and firewall refresh. A failed core ruleset apply
			 * restores prior tables; flushing then would destroy sessions
			 * that still belong to the restored ruleset.
			 */
			if (rc_conntrack_flush_should_run(router_mode_status,
						  nat_module_status, firewall_status)) {
				conntrack_status = flush_conntrack_table(NULL);
				if (conntrack_status != 0)
					logmessage(LOGNAME, "conntrack flush after netfilter restart failed (status=%d)",
						   conntrack_status);
				action_result = rc_notify_merge_action_result(action_result, conntrack_status);
			} else {
				logmessage(LOGNAME,
					   "skipping conntrack flush after incomplete netfilter refresh (mode=%d, NAT modules=%d, firewall=%d)",
					   router_mode_status, nat_module_status, firewall_status);
			}
		}
		else if (strcmp(entry->d_name, RCN_RESTART_FIREWALL) == 0)
		{
			int current_is_ap_mode = 0;
			int mode_status;
			int nat_module_status = reload_nat_modules();
			int firewall_rules_status = 0;
			int firewall_status = restart_firewall_with_upnp_lifecycle_lock_status(
				&firewall_rules_status);
			int listener_firewall_status;

			action_result = rc_notify_merge_action_result(
				action_result, nat_module_status);
			action_result = rc_notify_merge_action_result(
				action_result, firewall_status);
			mode_status = get_ap_mode_status(&current_is_ap_mode);
			listener_firewall_status = rc_first_service_start_status(
				nat_module_status, firewall_rules_status);
			action_result = rc_notify_merge_action_result(
				action_result,
				services_refresh_protected_listeners_runtime_policy(
					mode_status, current_is_ap_mode, listener_firewall_status));
		}
		else if (strcmp(entry->d_name, "restart_firewall_wan") == 0)
		{
			int current_is_ap_mode = 0;
			int firewall_rules_status = 0;
			int firewall_status = restart_firewall_with_upnp_lifecycle_lock_status(
				&firewall_rules_status);
			int mode_status = get_ap_mode_status(&current_is_ap_mode);

			action_result = rc_notify_merge_action_result(
				action_result, firewall_status);
			action_result = rc_notify_merge_action_result(
				action_result,
				services_refresh_protected_listeners_runtime_policy(
					mode_status, current_is_ap_mode, firewall_rules_status));
		}
		else if (strcmp(entry->d_name, RCN_RESTART_NTPC) == 0)
		{
			action_result = rc_notify_merge_action_result(
				action_result, notify_watchdog_time());
		}
		else if (strcmp(entry->d_name, RCN_RESTART_TIME) == 0)
		{
			int logger_stop_status = stop_logger();
			int crond_status;
			if (logger_stop_status != 0) {
				logmessage(LOGNAME, "time update could not restart logger because existing daemons did not stop (status=%d)",
					   logger_stop_status);
				action_result = -1;
			}
			{
				int timezone_status = set_timezone();

				action_result = rc_notify_merge_action_result(
					action_result, timezone_status);
			}
			action_result = rc_notify_merge_action_result(
				action_result, notify_watchdog_time());
			action_result = rc_notify_merge_action_result(
				action_result, notify_rstats_time());
			if (logger_stop_status == 0 && start_logger(0) != 0) {
				logmessage(LOGNAME, "time update failed while starting replacement logger daemons");
				action_result = -1;
			}
			crond_status = restart_crond();
			if (crond_status != 0) {
				logmessage(LOGNAME,
					   "time update failed while restarting crond (status=%d)",
					   crond_status);
				action_result = rc_notify_merge_action_result(
					action_result, crond_status);
			}
		}
		else if (strcmp(entry->d_name, RCN_RESTART_SYSCTL) == 0)
		{
			action_result = rc_notify_merge_action_result(
				action_result, restart_all_sysctl());
		}
		else if (!strcmp(entry->d_name, RCN_RESTART_WIFI5))
		{
			action_result = rc_notify_merge_action_result(
				action_result, restart_wifi_wl(0, 1));
		}
		else if (!strcmp(entry->d_name, RCN_RESTART_WIFI2))
		{
			action_result = rc_notify_merge_action_result(
				action_result, restart_wifi_rt(0, 1));
		}
		else if (!strcmp(entry->d_name, "control_wifi_guest_wl"))
		{
			int guest_on = 0;
			int guest_status = wireless_guest_allowed_status(1, &guest_on);
			if (guest_status != 0) {
				errno = guest_status;
				logmessage(LOGNAME,
					   "5GHz guest control skipped: cannot resolve scheduled target (status=%d)",
					   guest_status);
				action_result = rc_notify_merge_action_result(action_result, guest_status);
			} else if (control_guest_wl(guest_on, 1) < 0) {
				action_result = -1;
			}
		}
		else if (!strcmp(entry->d_name, "control_wifi_guest_rt"))
		{
			int guest_on = 0;
			int guest_status = wireless_guest_allowed_status(0, &guest_on);
			if (guest_status != 0) {
				errno = guest_status;
				logmessage(LOGNAME,
					   "2.4GHz guest control skipped: cannot resolve scheduled target (status=%d)",
					   guest_status);
				action_result = rc_notify_merge_action_result(action_result, guest_status);
			} else if (control_guest_rt(guest_on, 1) < 0) {
				action_result = -1;
			}
		}
		else if (!strcmp(entry->d_name, "control_wifi_guest_wl_on"))
		{
			if (control_guest_wl(1, 0) < 0)
				action_result = -1;
		}
		else if (!strcmp(entry->d_name, "control_wifi_guest_wl_off"))
		{
			if (control_guest_wl(0, 0) < 0)
				action_result = -1;
		}
		else if (!strcmp(entry->d_name, "control_wifi_guest_rt_on"))
		{
			if (control_guest_rt(1, 0) < 0)
				action_result = -1;
		}
		else if (!strcmp(entry->d_name, "control_wifi_guest_rt_off"))
		{
			if (control_guest_rt(0, 0) < 0)
				action_result = -1;
		}
		else if (!strcmp(entry->d_name, "control_wifi_radio_wl"))
		{
			int radio_on = 0;
			int radio_status = wireless_radio_restart_target_status(1, &radio_on);
			if (radio_status != 0) {
				errno = radio_status;
				logmessage(LOGNAME,
					   "5GHz radio control skipped: cannot resolve scheduled target (status=%d)",
					   radio_status);
				action_result = rc_notify_merge_action_result(action_result, radio_status);
			} else {
				action_result = rc_notify_merge_action_result(
					action_result, rc_notify_apply_radio_control(1, radio_on, 1));
			}
		}
		else if (!strcmp(entry->d_name, "control_wifi_radio_rt"))
		{
			int radio_on = 0;
			int radio_status = wireless_radio_restart_target_status(0, &radio_on);
			if (radio_status != 0) {
				errno = radio_status;
				logmessage(LOGNAME,
					   "2.4GHz radio control skipped: cannot resolve scheduled target (status=%d)",
					   radio_status);
				action_result = rc_notify_merge_action_result(action_result, radio_status);
			} else {
				action_result = rc_notify_merge_action_result(
					action_result, rc_notify_apply_radio_control(0, radio_on, 1));
			}
		}
		else if (!strcmp(entry->d_name, "control_wifi_radio_wl_on"))
		{
			action_result = rc_notify_merge_action_result(
				action_result, rc_notify_apply_radio_control(1, 1, 0));
		}
		else if (!strcmp(entry->d_name, "control_wifi_radio_wl_off"))
		{
			action_result = rc_notify_merge_action_result(
				action_result, rc_notify_apply_radio_control(1, 0, 0));
		}
		else if (!strcmp(entry->d_name, "control_wifi_radio_rt_on"))
		{
			action_result = rc_notify_merge_action_result(
				action_result, rc_notify_apply_radio_control(0, 1, 0));
		}
		else if (!strcmp(entry->d_name, "control_wifi_radio_rt_off"))
		{
			action_result = rc_notify_merge_action_result(
				action_result, rc_notify_apply_radio_control(0, 0, 0));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_RT_POWER_TOGGLE))
		{
			action_result = rc_notify_merge_action_result(action_result, rc_manual_toggle_radio_status(0, -1));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_RT_POWER_ON))
		{
			action_result = rc_notify_merge_action_result(action_result, rc_manual_toggle_radio_status(0, 1));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_RT_POWER_OFF))
		{
			action_result = rc_notify_merge_action_result(action_result, rc_manual_toggle_radio_status(0, 0));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_RT_ENABLE_TOGGLE))
		{
			action_result = rc_notify_merge_action_result(action_result, rc_manual_change_radio_status(0, -1));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_RT_ENABLE_ON))
		{
			action_result = rc_notify_merge_action_result(action_result, rc_manual_change_radio_status(0, 1));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_RT_ENABLE_OFF))
		{
			action_result = rc_notify_merge_action_result(action_result, rc_manual_change_radio_status(0, 0));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_RT_GUEST_TOGGLE))
		{
			int guest_status = manual_change_guest_rt(-1);
			action_result = rc_notify_merge_action_result(
				action_result, guest_status < 0 ? guest_status : 0);
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_RT_GUEST_ENABLE))
		{
			int guest_status = manual_change_guest_rt(1);
			action_result = rc_notify_merge_action_result(
				action_result, guest_status < 0 ? guest_status : 0);
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_RT_GUEST_DISABLE))
		{
			int guest_status = manual_change_guest_rt(0);
			action_result = rc_notify_merge_action_result(
				action_result, guest_status < 0 ? guest_status : 0);
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_WL_POWER_TOGGLE))
		{
			action_result = rc_notify_merge_action_result(action_result, rc_manual_toggle_radio_status(1, -1));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_WL_POWER_ON))
		{
			action_result = rc_notify_merge_action_result(action_result, rc_manual_toggle_radio_status(1, 1));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_WL_POWER_OFF))
		{
			action_result = rc_notify_merge_action_result(action_result, rc_manual_toggle_radio_status(1, 0));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_WL_ENABLE_TOGGLE))
		{
			action_result = rc_notify_merge_action_result(action_result, rc_manual_change_radio_status(1, -1));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_WL_ENABLE_ON))
		{
			action_result = rc_notify_merge_action_result(action_result, rc_manual_change_radio_status(1, 1));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_WL_ENABLE_OFF))
		{
			action_result = rc_notify_merge_action_result(action_result, rc_manual_change_radio_status(1, 0));
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_WL_GUEST_TOGGLE))
		{
			int guest_status = manual_change_guest_wl(-1);
			action_result = rc_notify_merge_action_result(
				action_result, guest_status < 0 ? guest_status : 0);
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_WL_GUEST_ENABLE))
		{
			int guest_status = manual_change_guest_wl(1);
			action_result = rc_notify_merge_action_result(
				action_result, guest_status < 0 ? guest_status : 0);
		}
		else if (!strcmp(entry->d_name, RCN_MANUAL_WIFI_WL_GUEST_DISABLE))
		{
			int guest_status = manual_change_guest_wl(0);
			action_result = rc_notify_merge_action_result(
				action_result, guest_status < 0 ? guest_status : 0);
		}
		else if (!strcmp(entry->d_name, "control_wifi_config_wl"))
		{
#if BOARD_HAS_5G_RADIO
			if (gen_ralink_config_5g(0) < 0)
				action_result = -1;
#endif
		}
		else if (!strcmp(entry->d_name, "control_wifi_config_rt"))
		{
			if (gen_ralink_config_2g(0) < 0)
				action_result = -1;
		}
		else
		{
			dbg("WARNING: rc notified of unrecognized event `%s'.\n", entry->d_name);
		}
		
		/*
		 * Keep the incomplete marker after failures or while a new safe
		 * request is queued. Only ENOENT or a positively identified unsafe
		 * queue entry permits completion; transient probe errors retry later.
		 */
		if (action_result < 0) {
			logmessage(LOGNAME, "Notification %s failed; completion marker retained", entry->d_name);
		} else {
			int completion_lock_fd = rc_notify_queue_lock_acquire(
				incomplete_dir_fd, 0);

			if (completion_lock_fd < 0) {
				marker_error = errno > 0 ? errno : EIO;
				if (queue_read_error == 0)
					queue_read_error = marker_error;
				logmessage(LOGNAME,
					   "Notification %s completion check deferred because marker lock failed (errno=%d)",
					   entry->d_name, marker_error);
			} else {
				marker_status = rc_notify_queue_marker_is_safe_at_ex(
					queue_fd, entry->d_name, 0, &marker_unsafe);
				if (marker_status != 0) {
					marker_error = errno > 0 ? errno : EIO;
					if (marker_error == ENOENT || marker_unsafe) {
						if (marker_unsafe &&
						    rc_notify_queue_unlinkat_retry(
							    queue_fd, entry->d_name, 0) != 0 &&
						    errno != ENOENT) {
							marker_error = errno > 0 ? errno : EIO;
							if (queue_read_error == 0)
								queue_read_error = marker_error;
						} else if (rc_notify_queue_unlinkat_retry(
							   incomplete_dir_fd, entry->d_name, 0) != 0 &&
							   errno != ENOENT) {
							marker_error = errno > 0 ? errno : EIO;
							if (queue_read_error == 0)
								queue_read_error = marker_error;
						}
					} else if (queue_read_error == 0) {
						queue_read_error = marker_error;
					}
				}
				if (rc_notify_queue_lock_release(completion_lock_fd) != 0) {
					marker_error = errno > 0 ? errno : EIO;
					if (queue_read_error == 0)
						queue_read_error = marker_error;
				}
				close(completion_lock_fd);
			}
		}
		if (stop_handle)
			break;
	}

	/*
	 * Standard signals coalesce. If a burst filled this bounded batch, the
	 * original SIGUSR1 may already have been consumed; explicitly reschedule
	 * one more pass when a safe request remains in the queue.
	 */
	if (i >= RC_NOTIFY_BATCH_LIMIT && !stop_handle) {
		for (;;) {
			int marker_error, marker_status, marker_unsafe;

			errno = 0;
			pending_entry = readdir(directory);
			if (!pending_entry) {
				if (errno != 0) {
					if (queue_read_error == 0)
						queue_read_error = errno;
					logmessage(LOGNAME,
							   "cannot inspect remaining RC notifications (errno=%d)",
							   queue_read_error);
				}
				break;
			}
			if (!rc_notify_event_name_is_safe(pending_entry->d_name))
				continue;

			marker_status = rc_notify_queue_marker_is_safe_at_ex(
				queue_fd, pending_entry->d_name, 0, &marker_unsafe);
			if (marker_status == 0) {
				queue_pending = 1;
				break;
			}
			marker_error = errno > 0 ? errno : EIO;
			if (marker_error == ENOENT)
				continue;
			if (marker_unsafe) {
				/*
				 * The bounded batch left this known-unsafe entry beyond
				 * the main drain loop. Remove it here rather than leaving
				 * stale symlinks or malformed markers indefinitely.
				 */
				if (rc_notify_queue_unlinkat_retry(
					    queue_fd, pending_entry->d_name, 0) != 0 &&
				    errno != ENOENT && queue_read_error == 0)
					queue_read_error = errno > 0 ? errno : EIO;
				continue;
			}
			if (queue_read_error == 0)
				queue_read_error = marker_error;
		}
	}
	if (rc_notify_batch_should_requeue(i, queue_pending, stop_handle)) {
		if (kill(1, SIGUSR1) != 0) {
			int reschedule_error = errno > 0 ? errno : EIO;

			logmessage(LOGNAME,
				   "cannot reschedule remaining RC notifications (errno=%d)",
				   reschedule_error);
			rc_notify_schedule_read_retry(
				"reschedule remaining notifications", reschedule_error);
		}
	}

	if (queue_read_error != 0)
		rc_notify_schedule_read_retry("read or inspect notification queue",
					      queue_read_error);

	closedir(directory);
	close(incomplete_dir_fd);
}

typedef struct {
	const char *name;
	int (*main)(int argc, char *argv[]);
} applet_rc_t;

static const applet_rc_t applets_rc[] = {
	{ "udhcpc.script",	udhcpc_main		},
	{ "udhcpc_lan.script",	udhcpc_lan_main		},
	{ "udhcpc_viptv.script",udhcpc_viptv_main	},
	{ "zcip.script",	zcip_main		},
	{ "zcip_viptv.script",	zcip_viptv_main		},
	{ "wpacli.script",	wpacli_main		},
	{ "ip-up",		ipup_main		},
	{ "ip-down",		ipdown_main		},
#if defined (USE_IPV6)
	{ "ipv6-up",		ipv6up_main		},
	{ "ipv6-down",		ipv6down_main		},
	{ "dhcp6c.script",	dhcp6c_main		},
#endif
	{ "ip-up.vpns",		ipup_vpns_main		},
	{ "ip-down.vpns",	ipdown_vpns_main	},
	{ "ip-up.vpnc",		ipup_vpnc_main		},
	{ "ip-down.vpnc",	ipdown_vpnc_main	},

#if defined (APP_OPENVPN)
	{ SCRIPT_OVPN_SERVER,	ovpn_server_script_main	},
	{ SCRIPT_OVPN_CLIENT,	ovpn_client_script_main	},
	{ "ovpn_export_client",	ovpn_server_expcli_main	},
#endif
#if defined (USE_MMC_SUPPORT)
	{ "mdev_mmc",		mdev_mmc_main		},
#endif
#if defined (USE_BLK_DEV_SD)
	{ "mdev_sd",		mdev_sd_main		},
#endif
#if defined (USE_USB_SUPPORT)
	{ "mdev_sg",		mdev_sg_main		},
	{ "mdev_sr",		mdev_sr_main		},
	{ "mdev_lp",		mdev_lp_main		},
	{ "mdev_tty",		mdev_tty_main		},
	{ "mdev_wdm",		mdev_wdm_main		},
	{ "mdev_net",		mdev_net_main		},
	{ "zerocd",		zerocd_main		},
#endif
	{ "ddns_updated",	ddns_updated_main	},
	{ "ntpc_updated",	ntpc_updated_main	},
	{ "ntpc_syncnow",	ntpc_syncnow_main	},

	{ "detect_wan",		detect_wan_main		},
	{ "detect_link",	detect_link_main	},
	{ "detect_internet",	detect_internet_main	},

	{ "watchdog",		watchdog_main		},
	{ "gpio_btn",		btn_main		},
	{ "rstats",		rstats_main		},

#if defined (USE_MTK_ESW) || defined (USE_MTK_GSW)
	{ "mtk_esw",		mtk_esw_main		},
#endif
#if defined (USE_RTL8367)
	{ "rtl8367",		rtl8367_main		},
#endif
#if defined (USE_RT3352_MII)
	{ "inicd",		inicd_main		},
#endif
	{ NULL, NULL }
};


#if defined(USE_STORAGE) || defined(USE_STORAGE_FILE_OPS)
static int
storage_file_ops_parse_mode(const char *text, mode_t *mode)
{
	unsigned long parsed;
	char *end;
	size_t length;
	size_t index;
	if (!text || !mode)
		return EINVAL;
	length = strlen(text);
	if (length == 0 || length > 4)
		return EINVAL;
	for (index = 0; index < length; ++index) {
		if (text[index] < '0' || text[index] > '7')
			return EINVAL;
	}
	errno = 0;
	parsed = strtoul(text, &end, 8);
	if (errno != 0 || !end || *end != '\0' || parsed > 07777UL)
		return EINVAL;
	*mode = (mode_t)parsed;
	return 0;
}

static int
storage_file_ops_parse_fd(const char *text)
{
	if (!text || strlen(text) != 1 || text[0] < '5' || text[0] > '9')
		return -1;
	return text[0] - '0';
}

static int
storage_file_ops_main(int argc, char **argv)
{
	int parent_fd;
	int status;
	mode_t mode = 0;

	if (!argv || argc < 3 || !argv[1] || !argv[2])
		return EINVAL;
	if ((strcmp(argv[1], "create-path") == 0 ||
	     strcmp(argv[1], "publish-path") == 0) && argc == 4) {
		int publish = strcmp(argv[1], "publish-path") == 0;
		if (storage_file_ops_parse_mode(argv[3], &mode) != 0)
			return EINVAL;
		if (storage_file_ops_stage_path(argv[2], mode, publish) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	if (strcmp(argv[1], "delete-path") == 0 && argc == 3) {
		if (storage_file_ops_delete_path(argv[2]) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	if (argc < 4 || !argv[3])
		return EINVAL;
	parent_fd = storage_file_ops_parse_fd(argv[2]);
	if (parent_fd < 0)
		return EINVAL;

	if (strcmp(argv[1], "exists") == 0 && argc == 4) {
		status = storage_file_ops_exists(parent_fd, argv[3]);
		return status == 0 || status == 1 ? status : (errno ? errno : EIO);
	}
	if (strcmp(argv[1], "read") == 0 && (argc == 4 || argc == 5)) {
		if (argc == 5 && storage_file_ops_parse_mode(argv[4], &mode) != 0)
			return EINVAL;
		if (storage_file_ops_read(parent_fd, argv[3], STDOUT_FILENO,
					  argc == 5, mode) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	if (strcmp(argv[1], "ensure") == 0 && argc == 5) {
		if (storage_file_ops_parse_mode(argv[4], &mode) != 0)
			return EINVAL;
		if (storage_file_ops_ensure(parent_fd, argv[3], mode) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	if (strcmp(argv[1], "ensure-dir") == 0 && argc == 5) {
		if (storage_file_ops_parse_mode(argv[4], &mode) != 0)
			return EINVAL;
		if (storage_file_ops_ensure_dir(parent_fd, argv[3], mode) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	if ((strcmp(argv[1], "create") == 0 ||
	     strcmp(argv[1], "publish") == 0) && argc == 5) {
		int publish = strcmp(argv[1], "publish") == 0;
		if (storage_file_ops_parse_mode(argv[4], &mode) != 0)
			return EINVAL;
		if (storage_file_ops_stage(parent_fd, argv[3], mode, publish) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	if (strcmp(argv[1], "exec-leaf") == 0 && argc >= 7 &&
	    (strcmp(argv[4], "nobody") == 0 ||
	     strcmp(argv[4], "current") == 0) &&
	    strcmp(argv[5], "--") == 0) {
		int chown_to_nobody = strcmp(argv[4], "nobody") == 0;
		if (storage_file_ops_exec_leaf(parent_fd, argv[3],
					       chown_to_nobody, &argv[6]) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	if ((strcmp(argv[1], "exec") == 0 ||
	     strcmp(argv[1], "exec-keep-fds") == 0) && argc >= 9 &&
	    (strcmp(argv[6], "nobody") == 0 ||
	     strcmp(argv[6], "current") == 0) &&
	    strcmp(argv[7], "--") == 0) {
		int chown_to_nobody = strcmp(argv[6], "nobody") == 0;
		int preserve_tls_fds = strcmp(argv[1], "exec-keep-fds") == 0;
		if (preserve_tls_fds && strcmp(argv[5], "-") != 0)
			return EINVAL;
		if (storage_file_ops_exec(parent_fd, argv[3], argv[4], argv[5],
					  chown_to_nobody, preserve_tls_fds,
					  &argv[8]) == 0)
			return 0;
		return errno ? errno : EIO;
	}
	return EINVAL;
}

#endif

#if defined(USE_STORAGE)
static int
storage_tree_permissions_main(int argc, char **argv)
{
	struct storage_tree_permissions_options options;
	struct passwd *account;
	unsigned long parsed_mode;
	char *mode_end;
	size_t mode_length;
	size_t index;
	int descriptor;
	int status;

	if (!argv || argc != 4 || !argv[1] || !argv[2] || !argv[3] ||
	    strlen(argv[1]) != 1) {
		errno = EINVAL;
		return EINVAL;
	}
	switch (argv[1][0]) {
	case '5':
	case '6':
	case '7':
	case '9':
		descriptor = argv[1][0] - '0';
		break;
	default:
		errno = EINVAL;
		return EINVAL;
	}

	memset(&options, 0, sizeof(options));
	if (strcmp(argv[2], "-") != 0) {
		account = getpwnam(argv[2]);
		if (!account) {
			errno = ENOENT;
			return ENOENT;
		}
		options.owner = account->pw_uid;
		options.set_owner = 1;
	}
	if (strcmp(argv[3], "-") != 0) {
		mode_length = strlen(argv[3]);
		if (mode_length == 0 || mode_length > 4) {
			errno = EINVAL;
			return EINVAL;
		}
		for (index = 0; index < mode_length; ++index) {
			if (argv[3][index] < '0' || argv[3][index] > '7') {
				errno = EINVAL;
				return EINVAL;
			}
		}
		errno = 0;
		parsed_mode = strtoul(argv[3], &mode_end, 8);
		if (errno != 0 || !mode_end || *mode_end != '\0' ||
		    parsed_mode > 07777UL) {
			errno = EINVAL;
			return EINVAL;
		}
		options.mode = (mode_t)parsed_mode;
		options.set_mode = 1;
	}
	if (!options.set_owner && !options.set_mode) {
		if (storage_tree_permissions_validate(descriptor) == 0)
			return 0;
		status = errno ? errno : EIO;
		logmessage("Storage",
			   "descriptor-safe tree validation failed (fd=%d): %s",
			   descriptor, strerror(status));
		return status;
	}

	if (storage_tree_permissions_apply(descriptor, &options) != 0) {
		status = errno ? errno : EIO;
		logmessage("Storage",
			   "descriptor-safe tree permission update failed (fd=%d): %s",
			   descriptor, strerror(status));
		return status;
	}
	return 0;
}

#endif

static int
notify_protected_listener_main(int argc, char **argv)
{
	if (argc != 2 || argv[1] == NULL || argv[1][0] == '\0')
		return EINVAL;

#if defined(APP_ADBYBY)
	if (strcmp(argv[1], "adbyby") == 0)
		return notify_rc_status(RCN_RESTART_ADBYBY);
#endif
#if defined(APP_ADGUARDHOME)
	if (strcmp(argv[1], "adguardhome") == 0)
		return notify_rc_status(RCN_RESTART_ADGUARDHOME);
#endif
#if defined(APP_SHADOWSOCKS)
	if (strcmp(argv[1], "shadowsocks") == 0)
		return notify_rc_status(RCN_RESTART_SHADOWSOCKS);
#endif
#if defined(APP_SMARTDNS)
	if (strcmp(argv[1], "smartdns") == 0)
		return notify_rc_status(RCN_RESTART_SMARTDNS);
#endif
#if defined(APP_ALDRIVER)
	if (strcmp(argv[1], "aldriver") == 0)
		return notify_rc_status(RCN_RESTART_ALDRIVER);
#endif
#if defined(APP_WIREGUARD)
	if (strcmp(argv[1], "wireguard") == 0)
		return notify_rc_status(RCN_RESTART_WIREGUARD);
#endif

	return EINVAL;
}

int
main(int argc, char **argv)
{
	int ret;
	int timezone_status;
	char *base = strrchr(argv[0], '/');
	const applet_rc_t *app;
	base = base ? base + 1 : argv[0];

	/* init */
	if (!strcmp(base, "init")) {
		if (getpid() != 1 ) {
			dbg("error: %s must be run as PID 1!\n", base);
			return -1;
		}
		init_main_loop();
		return 0;
	}

	/* stub for early kernel hotplug */
	if (!strcmp(base, "hotplug")) {
		return 0;
	}

	if (!strcmp(base, "reboot")) {
		return sys_exit();
	}

	if (!strcmp(base, "shutdown") || !strcmp(base, "halt")) {
		return sys_stop();
	}

	if (!strcmp(base, "rc")) {
		dbg("error: cannot run rc directly!\n");
		return EINVAL;
	}

	/* Set TZ for all rc programs; report setup failure after the command. */
	timezone_status = setenv_tz();

	/*
	 * Direct rc commands bypass PID 1's notification queue. Run the global
	 * containment transition before service wrappers acquire lifecycle locks.
	 */
	{
		int listener_policy_status =
			services_reconcile_protected_listener_boot_mode();
		if (listener_policy_status != 0) {
			int listener_policy_errno = errno > 0 ? errno : EIO;

			logmessage(LOGNAME,
				   "protected listener mode reconciliation failed before %s (status=%d, errno=%d)",
				   base, listener_policy_status, listener_policy_errno);
			errno = listener_policy_errno;
		}
	}

/* Optional add-on boot launchers must re-enter PID 1's live policy. */
	if (!strcmp(base, "notify_protected_listener"))
		return rc_timezone_command_result(
			notify_protected_listener_main(argc, argv), timezone_status);

	#if defined(APP_FRP)
	/* Queue PID1's checked FRP restart path from watchdog and boot launchers. */
	if (!strcmp(base, "notify_frp"))
		return rc_timezone_command_result(
			notify_rc_status(RCN_RESTART_FRP), timezone_status);
#endif

	/* Start applets */
	for (app = applets_rc; app->name; app++) {
		if (strcmp(base, app->name) == 0)
			return rc_timezone_command_result(
				app->main(argc, argv), timezone_status);
	}

	ret = 0;
	if (!strcmp(base, "reset_to_defaults")) {
		ret = rc_factory_reset_cli_argument_status(argc);
		if (ret != 0)
			return ret;
		if (erase_nvram() == 0)
			return sys_exit();
		ret = -1;
	}
	else if (!strcmp(base, "run_telnetd")) {
		ret = notify_rc_status(RCN_RESTART_TELNETD);
	}
	else if (!strcmp(base, "run_ftpsamba")) {
		/* Queue both storage listeners to PID 1: FTP uses the boot-policy snapshot. */
		ret = 0;
#if defined(APP_SMBD)
		ret = notify_rc_status(RCN_RESTART_SMBD);
#endif
#if defined(APP_FTPD)
		{
			int ftp_status = notify_rc_status(RCN_RESTART_FTPD);
			if (ret == 0)
				ret = ftp_status;
		}
#endif
	}
#if defined(APP_SMBD)
	else if (!strcmp(base, "run_samba")) {
		/* PID 1 owns the confirmed br0 readiness state used by Samba. */
		ret = notify_rc_status(RCN_RESTART_SMBD);
	}
#endif
#if defined(APP_FTPD)
	else if (!strcmp(base, "run_ftp")) {
		ret = notify_rc_status(RCN_RESTART_FTPD);
	}
#endif
#if defined(APP_NFSD)
	else if (!strcmp(base, "run_nfsd")) {
		ret = notify_rc_status(RCN_RUN_NFSD);
	}
#endif
#if defined(APP_MINIDLNA)
	else if (!strcmp(base, "run_minidlna")) {
		/* PID 1 owns the confirmed br0 readiness state used by MiniDLNA. */
		ret = notify_rc_status(RCN_RESTART_DMS);
	}
#endif
#if defined(APP_FIREFLY)
	else if (!strcmp(base, "run_firefly")) {
		ret = notify_rc_status(RCN_RESTART_ITUNES);
	}
#endif
#if defined(APP_TRMD)
	else if (!strcmp(base, "run_transmission")) {
		ret = notify_rc_status(RCN_RESTART_TRMD);
	}
#endif
#if defined(APP_ARIA)
	else if (!strcmp(base, "run_aria")) {
		ret = notify_rc_status(RCN_RESTART_ARIA);
	}
#endif
#if defined(APP_FTPD)
	else if (!strcmp(base, "stop_ftp")) {
		ret = stop_ftp();
	}
#endif
#if defined(APP_SMBD)
	else if (!strcmp(base, "stop_samba")) {
		ret = stop_samba(0);
	}
#endif
#if defined (USE_STORAGE)
	else if (!strcmp(base, "stop_ftpsamba")) {
		ret = stop_ftpsamba();
	}
#endif
#if defined(APP_NFSD)
	else if (!strcmp(base, "stop_nfsd")) {
		ret = stop_nfsd();
	}
#endif
#if defined(APP_MINIDLNA)
	else if (!strcmp(base, "stop_minidlna")) {
		ret = stop_dms();
	}
#endif
#if defined(APP_FIREFLY)
	else if (!strcmp(base, "stop_firefly")) {
		ret = stop_itunes();
	}
#endif
#if defined(APP_TRMD)
	else if (!strcmp(base, "stop_transmission")) {
		ret = stop_torrent();
	}
#endif
#if defined(APP_ARIA)
	else if (!strcmp(base, "stop_aria")) {
		ret = stop_aria();
	}
#endif
	else if (!strcmp(base, "start_ddns")) {
		ret = start_ddns(1);
	}
	else if (!strcmp(base, "stop_wan")) {
		ret = notify_rc_status("manual_wan_disconnect");
	}
	else if (!strcmp(base, "restart_wan")) {
		ret = notify_rc_status("manual_wan_reconnect");
	}
	else if (!strcmp(base, "restart_dns")) {
		ret = restart_dns();
	}
	else if (!strcmp(base, "restart_dhcpd")) {
		/* Run PID 1's AP-mode host refresh before restarting DNSMasq. */
		ret = notify_rc_status(RCN_RESTART_DHCPD);
	}
	else if (!strcmp(base, "restart_vpn_server")) {
		/* Run in PID 1 so VPN authorization uses the established boot snapshot. */
		ret = notify_rc_status(RCN_RESTART_VPNSVR);
	}
	else if (!strcmp(base, "restart_vpn_client")) {
		/* Its firewall refresh must share PID 1's UPnP boot authorization. */
		ret = notify_rc_status(RCN_RESTART_VPNCLI);
	}
	else if (!strcmp(base, "restart_networkmap")) {
		/* PID 1 owns the confirmed br0 readiness state for networkmap. */
		ret = notify_rc_status(RCN_RESTART_NETWORKMAP);
	}
	else if (!strcmp(base, "restart_firewall")) {
		/* Run in PID 1 so runtime policy uses the established boot snapshot. */
		ret = notify_rc_status(RCN_RESTART_FIREWALL);
	}
	else if (!strcmp(base, "radio2_toggle")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_RT_POWER_TOGGLE);
	}
	else if (!strcmp(base, "radio2_toggle_on")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_RT_POWER_ON);
	}
	else if (!strcmp(base, "radio2_toggle_off")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_RT_POWER_OFF);
	}
	else if (!strcmp(base, "radio2_enable")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_RT_ENABLE_ON);
	}
	else if (!strcmp(base, "radio2_disable")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_RT_ENABLE_OFF);
	}
	else if (!strcmp(base, "radio2_guest_enable")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_RT_GUEST_ENABLE);
	}
	else if (!strcmp(base, "radio2_guest_disable")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_RT_GUEST_DISABLE);
	}
	else if (!strcmp(base, "radio2_eeprom_mac")) {
		int mac_action;

		ret = rc_eeprom_mac_cli_action(argc, argc == 2 ? argv[1] : NULL,
					      &mac_action);
		if (ret != 0) {
			printf("Usage: %s XX:XX:XX:XX:XX:XX\n\n", base);
		} else if (mac_action == RC_EEPROM_MAC_ACTION_WRITE) {
			ret = set_wireless_mac(0, argv[1]);
		} else {
			ret = get_wireless_mac(0);
		}
	}
	else if (!strcmp(base, "radio2_restart")) {
		/* Serialize the full radio/config transition with PID 1 notifications. */
		ret = notify_rc_status(RCN_RESTART_WIFI2);
	}
#if BOARD_HAS_5G_RADIO
	else if (!strcmp(base, "radio5_toggle")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_WL_POWER_TOGGLE);
	}
	else if (!strcmp(base, "radio5_toggle_on")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_WL_POWER_ON);
	}
	else if (!strcmp(base, "radio5_toggle_off")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_WL_POWER_OFF);
	}
	else if (!strcmp(base, "radio5_enable")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_WL_ENABLE_ON);
	}
	else if (!strcmp(base, "radio5_disable")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_WL_ENABLE_OFF);
	}
	else if (!strcmp(base, "radio5_guest_enable")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_WL_GUEST_ENABLE);
	}
	else if (!strcmp(base, "radio5_guest_disable")) {
		/* PID 1 serializes this transition with scheduled and restart actions. */
		ret = notify_rc_status(RCN_MANUAL_WIFI_WL_GUEST_DISABLE);
	}
	else if (!strcmp(base, "radio5_eeprom_mac")) {
		int mac_action;

		ret = rc_eeprom_mac_cli_action(argc, argc == 2 ? argv[1] : NULL,
					      &mac_action);
		if (ret != 0) {
			printf("Usage: %s XX:XX:XX:XX:XX:XX\n\n", base);
		} else if (mac_action == RC_EEPROM_MAC_ACTION_WRITE) {
			ret = set_wireless_mac(1, argv[1]);
		} else {
			ret = get_wireless_mac(1);
		}
	}
	else if (!strcmp(base, "radio5_restart")) {
		/* Serialize the full radio/config transition with PID 1 notifications. */
		ret = notify_rc_status(RCN_RESTART_WIFI5);
	}
#endif
	else if (!strcmp(base, "lan_eeprom_mac")) {
		int mac_action;

		ret = rc_eeprom_mac_cli_action(argc, argc == 2 ? argv[1] : NULL,
					      &mac_action);
		if (ret != 0) {
			printf("Usage: %s XX:XX:XX:XX:XX:XX\n\n", base);
		} else if (mac_action == RC_EEPROM_MAC_ACTION_WRITE) {
			ret = set_wired_mac(0, argv[1]);
		} else {
			ret = get_wired_mac(0);
		}
	}
	else if (!strcmp(base, "wan_eeprom_mac")) {
		int mac_action;

		ret = rc_eeprom_mac_cli_action(argc, argc == 2 ? argv[1] : NULL,
					      &mac_action);
		if (ret != 0) {
			printf("Usage: %s XX:XX:XX:XX:XX:XX\n\n", base);
		} else if (mac_action == RC_EEPROM_MAC_ACTION_WRITE) {
			ret = set_wired_mac(1, argv[1]);
		} else {
			ret = get_wired_mac(1);
		}
	}
	else if (!strcmp(base, "leds_front")) {
		int argument_status;
		int power_on;

		argument_status = rc_led_cli_argument_status(
			argc, argc == 2 ? argv[1] : NULL);
		if (argument_status != 0) {
			printf("Usage: %s <show>\n\n", base);
			ret = argument_status;
		} else if (rc_atoi_checked(argv[1], &power_on) != 0) {
			ret = errno > 0 ? errno : EINVAL;
		} else {
			ret = show_hide_front_leds(power_on);
		}
	}
	else if (!strcmp(base, "leds_ether")) {
		int argument_status;
		int power_on;

		argument_status = rc_led_cli_argument_status(
			argc, argc == 2 ? argv[1] : NULL);
		if (argument_status != 0) {
			printf("Usage: %s <show>\n\n", base);
			ret = argument_status;
		} else if (rc_atoi_checked(argv[1], &power_on) != 0) {
			ret = errno > 0 ? errno : EINVAL;
		} else {
			ret = show_hide_ether_leds(power_on);
		}
	}
	#if defined (USE_USB_SUPPORT)
	else if (!strcmp(base, "ejusb")) {
		int port = 0;
		unsigned int parsed_port = 0;
		char *devn = NULL;

		if (argc > 3)
			ret = EINVAL;
		else if (argc > 1) {
			if (strncmp(argv[1], "sd", 2) == 0) {
				if (argc > 2)
					ret = EINVAL;
				else
					devn = argv[1];
			} else if (storage_hotplug_parse_decimal_token(
					   argv[1], 0, BOARD_NUM_USB_PORTS,
					   &parsed_port) != 0) {
				ret = EINVAL;
			} else {
				port = (int)parsed_port;
				if (argc > 2)
					devn = argv[2];
			}
		}
		if (ret == 0)
			ret = safe_remove_usb_device(port, devn);
	}
	else if (!strcmp(base, "ejusb1")) {
		char *devn = (argc > 1) ? argv[1] : NULL;
		ret = (argc > 2) ? EINVAL : safe_remove_usb_device(1, devn);
	}
#if (BOARD_NUM_USB_PORTS > 1)
	else if (!strcmp(base, "ejusb2")) {
		char *devn = (argc > 1) ? argv[1] : NULL;
		ret = (argc > 2) ? EINVAL : safe_remove_usb_device(2, devn);
	}
#endif
#endif
#if defined (USE_ATA_SUPPORT)
	else if (!strcmp(base, "ejata")) {
		ret = storage_ata_eject_cli_argument_status(argc);
		if (ret == 0) {
			char *devn = (argc == 2) ? argv[1] : NULL;
			ret = safe_remove_stor_device(ATA_VIRT_PORT_ID, ATA_VIRT_PORT_ID, devn, 1);
		}
	}
#endif
#if defined (USE_MMC_SUPPORT)
	else if (!strcmp(base, "ejmmc")) {
		ret = storage_bulk_eject_cli_argument_status(argc);
		if (ret == 0)
			ret = safe_remove_stor_device(MMC_VIRT_PORT_ID, MMC_VIRT_PORT_ID, NULL, 0);
	}
#endif

#if defined (USE_STORAGE)
	else if (!strcmp(base, "storage_tree_permissions")) {
		ret = storage_tree_permissions_main(argc, argv);
	}
	else if (!strcmp(base, "ejall")) {
		ret = storage_bulk_eject_cli_argument_status(argc);
		if (ret == 0)
			ret = safe_remove_all_stor_devices(1);
}
#endif
#if defined(USE_STORAGE) || defined(USE_STORAGE_FILE_OPS)
	else if (!strcmp(base, "storage_file")) {
		ret = storage_file_ops_main(argc, argv);
	}
#endif
	else if (!strcmp(base, "pids")) {
		if (argc > 1)
			ret = pids_main(argv[1]);
		else
			ret = EINVAL;
	}
	else {
		printf("Unknown applet: %s\n", base);
		ret = EINVAL;
	}

	return rc_timezone_command_result(ret, timezone_status);
}


void
rc_notify_retry_deferred_read_error(void)
{
	if (rc_notify_read_retry_state_is_pending(&rc_notify_read_retry_state))
		handle_notifications();
}
