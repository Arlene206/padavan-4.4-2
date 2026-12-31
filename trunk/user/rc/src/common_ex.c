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

#include <stdlib.h>
#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <errno.h>
#include <time.h>
#include <signal.h>
#include <string.h>
#include <sys/time.h>
#include <sys/sysinfo.h>
#include <sys/stat.h>
#include <sys/mount.h>
#include <syslog.h>
#include <stdarg.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <dirent.h>
#include <fcntl.h>
#include <sys/wait.h>

#include "storage_optware_start_policy.h"
#include "storage_optware_revoke_policy.h"
#include "storage_optware_revoke_policy.h"
#include "hotplug_action_policy.h"
#include "storage_rwfs_mount_policy.h"
#include "service_start_status.h"
#include "file_presence_policy.h"

#include <ralink_priv.h>
#include <flash_mtd.h>

#include "rc.h"
#include "eeprom_mtd_read_policy.h"
#include "rc_user_config_copy_policy.h"
#include "dnsmasq_safe_read.h"
#include "char_to_ascii_policy.h"
#include "mac_address_conversion_policy.h"
#include "module_refcount_policy.h"
#include "wireless_module_load_policy.h"
#include "nvram_linux.h"
#include "router_mode_nvram_policy.h"
#include "network_sysctl.h"
#include "network_sysctl_policy.h"
#include "service_lifecycle_policy.h"
#include "service_wait_policy.h"
#include "rc_io_retry_policy.h"
#include "rc_child_signal_reset_policy.h"
#include <process_pidfile.h>
#include <file_write_status.h>
#include "create_file_policy.h"
#include "ralink_config_file.h"
#include "pagecache_reclaim_policy.h"

#define XSTR(s) STR(s)
#define STR(s) #s

long
uptime(void)
{
	struct sysinfo info;
	sysinfo(&info);

	return info.uptime;
}

int
rand_seed_by_time(void)
{
	time_t atime;

	/* make a random number and set the top and bottom bits */
	time(&atime);
	srand((unsigned long)atime);

	return rand();
}

/* convert mac address format from XXXXXXXXXXXX to XX:XX:XX:XX:XX:XX */
char *
mac_conv(const char *mac_nvkey, int idx, char *buf)
{
	char *mac, name[32];
	int i, j;

	if (idx < 0)
		snprintf(name, sizeof(name), "%s", mac_nvkey);
	else
		snprintf(name, sizeof(name), "%s%d", mac_nvkey, idx);

	mac = nvram_safe_get(name);

	buf[0] = 0;
	if (mac_address_compact_text_conversion_allowed(mac)) {
		for (i = 0, j = 0; i < 12; i++) {
			if (i != 0 && (i%2) == 0)
				buf[j++] = ':';
			buf[j++] = mac[i];
		}
		buf[j] = 0;	// oleg patch
	}


	return (buf);
}

/* convert mac address format from XX:XX:XX:XX:XX:XX to XXXXXXXXXXXX */
char *
mac_conv2(const char *mac_nvkey, int idx, char *buf)
{
	char *mac, name[32];
	int i, j;

	if (idx < 0)
		snprintf(name, sizeof(name), "%s", mac_nvkey);
	else
		snprintf(name, sizeof(name), "%s%d", mac_nvkey, idx);

	mac = nvram_safe_get(name);

	buf[0] = 0;
	if (mac_address_text_conversion_allowed(mac)) {
		for(i = 0, j = 0; i < 17; ++i) {
			if (i%3 != 2){
				buf[j] = mac[i];
				++j;
			}
			buf[j] = 0;
		}
	}

	return (buf);
}

int
valid_subver(char subfs)
{
	printf("validate subfs: %c\n", subfs);	// tmp test
	if(((subfs >= 'a') && (subfs <= 'z' )) || ((subfs >= 'A') && (subfs <= 'Z' )))
		return 1;
	else
		return 0;
}

/*
 * Initialize both wireless country codes under one NVRAM transaction.
 * A checked-read failure is not an empty value: replacing an existing
 * regulatory domain with the factory fallback on I/O failure is unsafe.
 * SET operations are individually applied, so the policy also compensates
 * all attempted writes if either band cannot be updated.
 */
/* Normalize NVRAM ioctl failures immediately so later independent writes
 * cannot replace the primary errno before the caller aborts initialization. */
static int
eeprom_nvram_set_temp_checked(const char *name, const char *value)
{
	int result;

	errno = 0;
	result = nvram_set_temp(name, value);
	return eeprom_nvram_set_temp_status(result, errno);
}

static int
eeprom_country_code_nvram_set(void *context, const char *name,
			      const char *value)
{
	struct nvram_transaction *transaction = context;
	int result, saved_errno;

	if (!transaction)
		return EINVAL;
	errno = 0;
	result = nvram_transaction_set(transaction, name, value, 0);
	saved_errno = errno;
	return eeprom_nvram_write_status(result, saved_errno);
}

static int
eeprom_initialize_wireless_country_codes(const char *factory_code)
{
	struct nvram_transaction transaction;
	char *rt_value = NULL, *wl_value = NULL;
	const char *rt_original = NULL, *wl_original = NULL;
	int api_result, saved_errno, status = 0;
	int end_result, end_errno, rollback_status = 0;
	int rt_needs_default = 0, wl_needs_default = 0;

	if (!eeprom_factory_country_code_valid(factory_code))
		return EINVAL;

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}

	/* Decide both defaults before making either change. */
	errno = 0;
	api_result = nvram_transaction_get(&transaction, "rt_country_code",
					   &rt_value);
	saved_errno = errno;
	status = eeprom_factory_country_code_needs_default(
		api_result, saved_errno, rt_value, &rt_needs_default);
	if (status == 0 && rt_needs_default)
		rt_original = rt_value != NULL ? "" : NULL;
	if (status == 0) {
		errno = 0;
		api_result = nvram_transaction_get(&transaction, "wl_country_code",
						   &wl_value);
		saved_errno = errno;
		status = eeprom_factory_country_code_needs_default(
			api_result, saved_errno, wl_value, &wl_needs_default);
		if (status == 0 && wl_needs_default)
			wl_original = wl_value != NULL ? "" : NULL;
	}

	/* The helper restores attempted keys in reverse order on any SET error. */
	if (status == 0)
		status = eeprom_country_code_apply_defaults(
			eeprom_country_code_nvram_set, &transaction, factory_code,
			rt_needs_default, rt_original,
			wl_needs_default, wl_original, &rollback_status);

	/* Always release a started transaction; retain the primary write error. */
	errno = 0;
	end_result = nvram_transaction_end(&transaction);
	end_errno = errno;
	if (status == 0 && end_result != 0)
		status = end_errno > 0 ? end_errno : EIO;
	if (rollback_status != 0)
		logmessage(LOGNAME,
			   "wireless country-code rollback incomplete (primary_status=%d rollback_status=%d)",
			   status, rollback_status);
	if (status != 0)
		goto failed;

	return 0;

failed:
	errno = status;
	return status;
}

int
get_eeprom_params(void)
{
#if defined (VENDOR_ASUS)
	int i;
#endif
	int i_offset, i_ret, nvram_write_status = 0;
#if defined(USE_RT3352_MII)
	int inic_eeprom_status;
#endif
	unsigned char buffer[32];
	unsigned char ea[ETHER_ADDR_LEN];
	char macaddr_wl[]  = "00:11:22:33:44:55";
	char macaddr_rt[]  = "00:11:22:33:44:56";
	char macaddr_lan[] = "00:11:22:33:44:55";
	char macaddr_wan[] = "00:11:22:33:44:56";
	char country_code[4];
	char regspec_code[8];
	char wps_pin[12];
	char productid[16];
	char fwver[16], fwver_sub[32];

#if (BOARD_5G_IN_SOC || !BOARD_HAS_5G_RADIO)
	i_offset = OFFSET_MAC_ADDR_WSOC;
#else
	i_offset = OFFSET_MAC_ADDR_INIC;
#endif
	/* flash_mtd_read returns zero only after the complete requested read. */
	memset(buffer, 0xff, ETHER_ADDR_LEN);
	i_ret = flash_mtd_read(MTD_PART_NAME_FACTORY, i_offset, buffer, ETHER_ADDR_LEN);
	if (eeprom_mtd_read_complete(i_ret) && eeprom_factory_mac_valid(buffer))
		ether_etoa(buffer, macaddr_wl);

#if BOARD_2G_AS_WSOC
	i_offset = OFFSET_MAC_ADDR_WSOC;
#else
	i_offset = OFFSET_MAC_ADDR_INIC;
#endif
	memset(buffer, 0xff, ETHER_ADDR_LEN);
	i_ret = flash_mtd_read(MTD_PART_NAME_FACTORY, i_offset, buffer, ETHER_ADDR_LEN);
	if (eeprom_mtd_read_complete(i_ret) && eeprom_factory_mac_valid(buffer))
		ether_etoa(buffer, macaddr_rt);

	i_offset = get_wired_mac_e2p_offset(0);
	memset(buffer, 0xff, ETHER_ADDR_LEN);
	i_ret = flash_mtd_read(MTD_PART_NAME_FACTORY, i_offset, buffer, ETHER_ADDR_LEN);
	if (!eeprom_mtd_read_complete(i_ret) || !eeprom_factory_mac_valid(buffer)) {
		if (ether_atoe(macaddr_wl, ea)) {
			memcpy(buffer, ea, ETHER_ADDR_LEN);
			strcpy(macaddr_lan, macaddr_wl);
			if (eeprom_mtd_read_complete(i_ret))
				flash_mtd_write(MTD_PART_NAME_FACTORY, i_offset, ea, ETHER_ADDR_LEN);
		}
	} else {
		ether_etoa(buffer, macaddr_lan);
	}

	/* store wired LAN MAC */
	memcpy(buffer+ETHER_ADDR_LEN, buffer, ETHER_ADDR_LEN);

	if (get_wired_mac_is_single()) {
		buffer[5] |= 0x03;	// last 2 bits reserved for MBSSID, use 0x03 for WAN (ra1: 0x01, apcli0: 0x02)
		ether_etoa(buffer, macaddr_wan);
	} else {
		i_offset = get_wired_mac_e2p_offset(1);
		memset(buffer, 0xff, ETHER_ADDR_LEN);
		i_ret = flash_mtd_read(MTD_PART_NAME_FACTORY, i_offset, buffer, ETHER_ADDR_LEN);
		if (!eeprom_mtd_read_complete(i_ret) || !eeprom_factory_mac_valid(buffer)
#if defined (USE_SINGLE_MAC)
		    /* compare LAN/WAN MAC OID */
		    || memcmp(buffer, buffer+ETHER_ADDR_LEN, 3) != 0
#endif
		    ) {
			memcpy(buffer, buffer+ETHER_ADDR_LEN, ETHER_ADDR_LEN);
			buffer[5] |= 0x03;
			ether_etoa(buffer, macaddr_wan);
#if !defined (USE_SINGLE_MAC)
			if (eeprom_mtd_read_complete(i_ret))
				flash_mtd_write(MTD_PART_NAME_FACTORY, i_offset, buffer, ETHER_ADDR_LEN);
#endif
		} else {
			ether_etoa(buffer, macaddr_wan);
		}
	}

	nvram_write_status = eeprom_record_first_status(
		nvram_write_status, eeprom_nvram_set_temp_checked("il0macaddr", macaddr_lan)); // LAN
	nvram_write_status = eeprom_record_first_status(
		nvram_write_status, eeprom_nvram_set_temp_checked("il1macaddr", macaddr_wan)); // WAN
	nvram_write_status = eeprom_record_first_status(
		nvram_write_status, eeprom_nvram_set_temp_checked("wl_macaddr", macaddr_wl));  // 5GHz
	nvram_write_status = eeprom_record_first_status(
		nvram_write_status, eeprom_nvram_set_temp_checked("rt_macaddr", macaddr_rt));  // 2.4GHz

	/* Avoid wireless startup with a partial factory MAC snapshot. */
	if (nvram_write_status != 0)
		return nvram_write_status;

#if defined (VENDOR_ASUS)
	/* reserved for Ralink. used as ASUS country code. */
	memset(country_code, 0, sizeof(country_code));
	i_ret = flash_mtd_read(MTD_PART_NAME_FACTORY, OFFSET_COUNTRY_CODE, country_code, 2);
	if (!eeprom_mtd_read_complete(i_ret)) {
		strcpy(country_code, "GB");
	} else {
		country_code[2] = 0;
		if (!eeprom_factory_country_code_valid(country_code))
			strcpy(country_code, "GB");
	}
#else
	strcpy(country_code, "GB");
#endif

	nvram_write_status = eeprom_record_first_status(
		nvram_write_status,
		eeprom_initialize_wireless_country_codes(country_code));
	if (nvram_write_status != 0) {
		errno = nvram_write_status;
		logmessage(LOGNAME,
			   "cannot initialize factory wireless country codes (status=%d)",
			   nvram_write_status);
		errno = nvram_write_status;
		return nvram_write_status;
	}

#if defined (VENDOR_ASUS)
	/* reserved for Ralink. used as ASUS RegSpec code. */
	memset(regspec_code, 0, sizeof(regspec_code));
	i_ret = flash_mtd_read(MTD_PART_NAME_FACTORY, OFFSET_REGSPEC_CODE, regspec_code, 4);
	if (!eeprom_mtd_read_complete(i_ret)) {
		strcpy(regspec_code, "CE");
	} else {
		regspec_code[4] = 0;
		for (i = 3; i >= 0; i--) {
			if ((unsigned char)regspec_code[i] > 0x7f)
				regspec_code[i] = 0;
		}
		if (!check_regspec_code(regspec_code))
			strcpy(regspec_code, "CE");
	}
#else
	strcpy(regspec_code, "CE");
#endif
	/* The SKU resolver consumes this key; never continue with a stale value. */
	nvram_write_status = eeprom_record_first_status(
		nvram_write_status,
		eeprom_nvram_set_temp_checked("regspec_code", regspec_code));

#if defined (VENDOR_ASUS)
	/* reserved for Ralink. used as ASUS pin code. */
	memset(wps_pin, 0, sizeof(wps_pin));
	i_ret = flash_mtd_read(MTD_PART_NAME_FACTORY, OFFSET_PIN_CODE, wps_pin, 8);
	if (!eeprom_mtd_read_complete(i_ret)) {
		strcpy(wps_pin, "12345670");
	} else {
		wps_pin[8] = 0;
		if (!eeprom_factory_wps_pin_valid(wps_pin))
			strcpy(wps_pin, "12345670");
	}
#else
	strcpy(wps_pin, "12345670");
#endif
	/* Wireless configuration reads this key for the generated WPS PIN. */
	nvram_write_status = eeprom_record_first_status(
		nvram_write_status,
		eeprom_nvram_set_temp_checked("secret_code", wps_pin));
	if (nvram_write_status != 0) {
		errno = nvram_write_status;
		logmessage(LOGNAME,
			   "cannot publish factory wireless regulatory/WPS settings (status=%d)",
			   nvram_write_status);
		errno = nvram_write_status;
		return nvram_write_status;
	}

#if defined(USE_RT3352_MII)
 #define EEPROM_INIC_SIZE (512)
 #define EEPROM_INIC_ADDR 0x8000
	{
		char eeprom[EEPROM_INIC_SIZE];
		i_ret = flash_mtd_read(MTD_PART_NAME_FACTORY, EEPROM_INIC_ADDR, eeprom, sizeof(eeprom));
		if (!eeprom_mtd_read_complete(i_ret)) {
			dbg("READ iNIC EEPROM: Out of scope!\n");
		} else {
			inic_eeprom_status = ralink_config_write_atomic(
				"/etc/Wireless/iNIC/iNIC_e2p.bin", eeprom, sizeof(eeprom));
			if (inic_eeprom_status != 0) {
				inic_eeprom_status = errno > 0 ? errno : EIO;
				errno = inic_eeprom_status;
				logmessage(LOGNAME,
					   "cannot atomically publish factory iNIC EEPROM (status=%d)",
					   inic_eeprom_status);
				errno = inic_eeprom_status;
				return inic_eeprom_status;
			}
		}
	}
#endif

	/* read firmware header */
	strcpy(fwver, "3.0.0.0");
	strcpy(fwver_sub, fwver);
	snprintf(productid, sizeof(productid), "%s", BOARD_PID);
	memset(buffer, 0, sizeof(buffer));
	i_ret = flash_mtd_read(MTD_PART_NAME_KERNEL, 0x20, buffer, 32);
	if (eeprom_mtd_read_complete(i_ret)) {
		strncpy(productid, buffer + 4, 12);
		productid[12] = 0;
		
		if(valid_subver(buffer[27]))
			sprintf(fwver_sub, "%d.%d.%d.%d%c", buffer[0], buffer[1], buffer[2], buffer[3], buffer[27]);
		else
			sprintf(fwver_sub, "%d.%d.%d.%d", buffer[0], buffer[1], buffer[2], buffer[3]);
		
		sprintf(fwver, "%d.%d.%d.%d", buffer[0], buffer[1], buffer[2], buffer[3]);
	}

#if defined(FWBLDSTR)
	if (strlen(FWBLDSTR) > 0 && strlen(FWBLDSTR) <= 4) {
		strcat(fwver_sub, "-");
		strcat(fwver_sub, FWBLDSTR);
	}
#endif
#if defined(FWREVSTR)
	if (strlen(FWREVSTR) > 0 && strlen(FWREVSTR) <= 8) {
		strcat(fwver_sub, "_");
		strcat(fwver_sub, FWREVSTR);
	}
#endif
	nvram_write_status = eeprom_record_first_status(
		nvram_write_status,
		eeprom_nvram_set_temp_checked("productid", trim_r(productid)));
	nvram_write_status = eeprom_record_first_status(
		nvram_write_status,
		eeprom_nvram_set_temp_checked("firmver", trim_r(fwver)));
	nvram_write_status = eeprom_record_first_status(
		nvram_write_status,
		eeprom_nvram_set_temp_checked("firmver_sub", trim_r(fwver_sub)));
	if (nvram_write_status != 0) {
		errno = nvram_write_status;
		logmessage(LOGNAME,
			   "cannot publish firmware identity NVRAM settings (status=%d)",
			   nvram_write_status);
		errno = nvram_write_status;
		return nvram_write_status;
	}

#if 0
#if defined (VENDOR_ASUS)
	memset(buffer, 0, 4);
	i_ret = flash_mtd_read(MTD_PART_NAME_FACTORY, OFFSET_BOOT_VER, buffer, 4);
	if (i_ret == 0) {
		char blver[32];
		snprintf(blver, sizeof(blver), "%s-0%c-0%c-0%c-0%c", trim_r(productid), buffer[0], buffer[1], buffer[2], buffer[3]);
		nvram_set_temp("blver", trim_r(blver));
	}
#endif
#endif

	// TXBF, not used yet: use the board-specific MT76x2 phase EEPROM offset.
	{
		int txbf_enabled;
		unsigned char txbf_para[EEPROM_FACTORY_TXBF_PHASE_DATA_SIZE];

		memset(txbf_para, 0, sizeof(txbf_para));
		i_ret = flash_mtd_read(MTD_PART_NAME_FACTORY, OFFSET_TXBF_PARA,
				       txbf_para, sizeof(txbf_para));
		if (!eeprom_mtd_read_complete(i_ret))
			dbg("READ TXBF PARA address: Out of scope\n");

		txbf_enabled = eeprom_factory_txbf_should_enable(
			i_ret, txbf_para, sizeof(txbf_para));

		/* Do not let an ignored NVRAM write error enable stale radio state. */
		i_ret = nvram_wlan_set_int_status(1, "txbf_en", txbf_enabled);
		if (i_ret != 0) {
			errno = i_ret;
			logmessage(LOGNAME,
				   "cannot publish factory wireless TXBF state (status=%d)",
				   i_ret);
			errno = i_ret;
			return i_ret;
		}
	}
	return 0;
}

int
update_router_mode(void)
{
	struct nvram_transaction transaction;
	char *sw_mode_value = NULL, *wan_nat_value = NULL;
	const char *target_value;
	int api_result, saved_errno, status;
	int end_result, end_errno;
	int update_needed = 0, target_mode = 0;

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}

	/* Consume the cache-backed mode value before the next NVRAM read. */
	errno = 0;
	api_result = nvram_transaction_get(&transaction, "sw_mode",
					   &sw_mode_value);
	saved_errno = errno;
	status = rc_router_mode_update_needed(api_result, saved_errno,
					      sw_mode_value, &update_needed);
	if (status == 0 && update_needed) {
		errno = 0;
		api_result = nvram_transaction_get(&transaction, "wan_nat_x",
						   &wan_nat_value);
		saved_errno = errno;
		status = rc_router_mode_update_target(api_result, saved_errno,
						      wan_nat_value, &target_mode);
	}

	if (status == 0 && update_needed) {
		target_value = target_mode == 4 ? "4" : "1";
		errno = 0;
		api_result = nvram_transaction_set(&transaction, "sw_mode",
						   target_value, 0);
		saved_errno = errno;
		status = rc_router_mode_nvram_write_status(api_result,
							    saved_errno);
	}

	/* Keep the first operation error, but always release a started transaction. */
	errno = 0;
	end_result = nvram_transaction_end(&transaction);
	end_errno = errno;
	if (status == 0 && end_result != 0)
		status = rc_router_mode_nvram_write_status(end_result, end_errno);
	if (status != 0)
		goto failed;

	return 0;

failed:
	logmessage(LOGNAME, "router-mode refresh aborted or incomplete (status=%d)",
		   status);
	errno = status;
	return status;
}

int
set_pagecache_reclaim(void)
{
	char *pagecache_reclaim_value = NULL;
	int api_result, saved_errno, reclaim_mode = 0;
	int pagecache_ratio, status;

	errno = 0;
	api_result = nvram_get_checked("pcache_reclaim", &pagecache_reclaim_value);
	saved_errno = errno;
	status = rc_pagecache_reclaim_read_status(
		api_result, saved_errno, pagecache_reclaim_value, &reclaim_mode);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot read page-cache reclaim setting; preserving kernel value (status=%d)",
			   status);
		errno = status;
		return status;
	}

	pagecache_ratio = rc_pagecache_reclaim_ratio(reclaim_mode);
	errno = 0;
	status = fput_int("/proc/sys/vm/pagecache_ratio", pagecache_ratio);
	saved_errno = errno;
	status = rc_pagecache_reclaim_write_status(status, saved_errno);
	if (status != 0) {
		logmessage(LOGNAME,
			   "cannot update kernel page-cache reclaim ratio to %d (status=%d)",
			   pagecache_ratio, status);
		errno = status;
	}
	return status;
}

int
restart_all_sysctl(void)
{
	int restart_status = 0;
	int restart_failure_errno = 0;
	int is_ap_mode = 0, ap_mode_status;

	errno = 0;
	ap_mode_status = get_ap_mode_status(&is_ap_mode);
	restart_failure_errno = rc_service_start_first_negative_errno(
		restart_status, restart_failure_errno, ap_mode_status, errno);
	if (ap_mode_status != 0) {
		restart_status = ap_mode_status;
		logmessage(LOGNAME,
			   "cannot determine router/AP mode; refusing router-specific sysctl refresh (status=%d)",
			   ap_mode_status);
		errno = ap_mode_status;
	} else if (!is_ap_mode) {
		int operation_status;
		int passthrough_status;
		int syncookies_enabled = 1;
		int syncookies_status = 0;
		int syncookies_read_result, syncookies_read_errno;
		char *syncookies_value = NULL;
		int stop_wan_status;

		errno = 0;
		operation_status = set_nf_conntrack();
		restart_failure_errno = rc_service_start_first_negative_errno(
			restart_status, restart_failure_errno, operation_status, errno);
		if (operation_status != 0)
			logmessage(LOGNAME, "nf_conntrack_max configuration failed (status=%d)",
				   operation_status);
		restart_status = rc_first_service_start_status(restart_status, operation_status);

		errno = 0;
		syncookies_read_result = nvram_get_checked("fw_syn_cook", &syncookies_value);
		syncookies_read_errno = errno;
		operation_status = rc_network_sysctl_parse_syncookies_status(
			syncookies_read_result, syncookies_read_errno,
			syncookies_value, &syncookies_enabled);
		if (operation_status != 0) {
			/* Unknown policy must not be mistaken for an explicit disable. */
			syncookies_status = operation_status;
			logmessage(LOGNAME,
				   "cannot read TCP SYN-cookie policy; refusing WAN admission (status=%d)",
				   operation_status);
		} else {
			errno = 0;
			operation_status = set_tcp_syncookies(syncookies_enabled,
							      &syncookies_status);
			restart_failure_errno = rc_service_start_first_negative_errno(
				restart_status, restart_failure_errno, operation_status, errno);
			if (operation_status != 0)
				logmessage(LOGNAME,
					   "TCP/ICMP security sysctl configuration failed (status=%d)",
					   operation_status);
		}
		restart_status = rc_first_service_start_status(restart_status, operation_status);

		errno = 0;
		operation_status = set_igmp_mld_version();
		restart_failure_errno = rc_service_start_first_negative_errno(
			restart_status, restart_failure_errno, operation_status, errno);
		if (operation_status != 0)
			logmessage(LOGNAME, "IGMP/MLD version sysctl configuration failed (status=%d)",
				   operation_status);
		restart_status = rc_first_service_start_status(restart_status, operation_status);

		if (!rc_network_sysctl_tcp_syncookies_allows_wan(
			syncookies_enabled, syncookies_status)) {
			logmessage(LOGNAME,
				   "configured TCP SYN cookies could not be applied; stopping the active WAN (status=%d)",
				   syncookies_status);
			errno = 0;
			stop_wan_status = stop_wan();
			restart_failure_errno = rc_service_start_first_negative_errno(
				restart_status, restart_failure_errno, stop_wan_status, errno);
			if (stop_wan_status != 0)
				logmessage(LOGNAME,
					   "WAN shutdown after SYN-cookie configuration failure was incomplete (status=%d)",
					   stop_wan_status);
			restart_status = rc_first_service_start_status(
				restart_status, stop_wan_status);
		} else {
			errno = 0;
			passthrough_status = set_passthrough_pppoe(1);
			restart_failure_errno = rc_service_start_first_negative_errno(
				restart_status, restart_failure_errno, passthrough_status, errno);
			if (passthrough_status != 0) {
				logmessage(LOGNAME,
					   "system control refresh could not reconcile PPPoE relay (status=%d)",
					   passthrough_status);
				restart_status = rc_first_service_start_status(
					restart_status, passthrough_status);
			}
		}
	}

#if defined(APP_SMBD)
	{
		int fastpath_status;

		/*
		 * The status-returning variant still publishes the safe disabled
		 * state on failure, but a rejected refresh must remain visible to
		 * PID 1 so the restart notification can be retried.
		 */
		errno = 0;
		fastpath_status = config_smb_fastpath_status(1);
		restart_failure_errno = rc_service_start_first_negative_errno(
			restart_status, restart_failure_errno, fastpath_status, errno);
		if (fastpath_status != 0)
			logmessage(LOGNAME,
				   "system control refresh could not reconcile SMB fastpath state (status=%d)",
				   fastpath_status);
		restart_status = rc_first_service_start_status(
			restart_status, fastpath_status);
	}
#endif

	if (restart_status < 0 && restart_failure_errno > 0)
		rc_service_lifecycle_restore_errno(restart_failure_errno);
	return restart_status;
}

int
char_to_ascii(char *output, size_t output_size, const char *input)
{
	return rc_char_to_ascii_encode(output, output_size, input);
}

int
fput_string(const char *name, const char *value)
{
	FILE *fp;

	fp = fopen(name, "w");
	if (!fp)
		return errno ? errno : EIO;

	return fput_string_stream(fp, value);
}

int
fput_int(const char *name, int value)
{
	char svalue[32];
	sprintf(svalue, "%d", value);
	return fput_string(name, svalue);
}

unsigned int
get_param_int_hex(const char *param)
{
	unsigned int retVal = 0;

	/* check HEX */
	if (strlen(param) > 2 && param[0] == '0' && (param[1] == 'x' || param[1] == 'X'))
		retVal = strtoul(param+2, NULL, 16);
	else
		retVal = atoi(param);

	return retVal;
}

static int
is_param_forbidden(const char *line, const char **forbid_list)
{
	while (*forbid_list) {
		if (strncmp(line, *forbid_list, strlen(*forbid_list)) == 0)
			return 1;
		forbid_list++;
	}
	return 0;
}

int
load_user_config(FILE *fp, const char *dir_name, const char *file_name,
                 const char **forbid_list)
{
    FILE *fp_user;
    char real_path[128];
    int path_len, status;

    if (!fp || !dir_name || !file_name)
        return EINVAL;

    path_len = snprintf(real_path, sizeof(real_path), "%s/%s",
                        dir_name, file_name);
    if (path_len < 0 || path_len >= (int)sizeof(real_path))
        return ENAMETOOLONG;

    fp_user = dnsmasq_file_open_safe_read(real_path);
    if (!fp_user) {
        if (errno == ENOENT)
            return 0;
        return errno ? errno : EIO;
    }

    status = rc_user_config_copy_stream(fp, fp_user, forbid_list,
                                        is_param_forbidden);
    if (fclose(fp_user) != 0 && status == 0)
        status = errno ? errno : EIO;

    return status;
}

static int
is_safe_module_name(const char *name)
{
	const unsigned char *p = (const unsigned char *)name;

	if (!p || !*p)
		return 0;
	for (; *p; p++) {
		if (!isalnum(*p) && *p != '_' && *p != '-')
			return 0;
	}
	return 1;
}

static int
module_parameter_path(char *path, size_t path_size,
		      const char *module_name, const char *module_param)
{
	char normalized_module_name[64];
	int path_len;

	if (!is_safe_module_name(module_param) ||
	    rc_module_name_sysfs_normalize(module_name, normalized_module_name,
				   sizeof(normalized_module_name)) != 0)
		return -1;
	path_len = snprintf(path, path_size, "/sys/module/%s/parameters/%s",
			    normalized_module_name, module_param);
	if (path_len < 0 || path_len >= (int)path_size)
		return -1;
	return 0;
}

int
is_module_loaded_status(const char *module_name)
{
	DIR *dir_to_open;
	char mod_path[64], normalized_module_name[64];
	int path_len, normalize_status;

	normalize_status = rc_module_name_sysfs_normalize(
		module_name, normalized_module_name, sizeof(normalized_module_name));
	if (normalize_status != 0)
		return -normalize_status;
	path_len = snprintf(mod_path, sizeof(mod_path), "/sys/module/%s",
			    normalized_module_name);
	if (path_len < 0)
		return -EIO;
	if (path_len >= (int)sizeof(mod_path))
		return -ENAMETOOLONG;

	/* Treat ENOENT as absence only after verifying the sysfs module root. */
	dir_to_open = opendir("/sys/module");
	if (!dir_to_open)
		return -(errno ? errno : EIO);
	closedir(dir_to_open);

	dir_to_open = opendir(mod_path);
	if (dir_to_open) {
		closedir(dir_to_open);
		return 1;
	}
	if (errno == ENOENT)
		return 0;
	return -(errno ? errno : EIO);
}

int
is_module_loaded(const char *module_name)
{
	return is_module_loaded_status(module_name) > 0;
}
int
get_module_refcount(const char *module_name)
{
	FILE *fp;
	char mod_path[64], mod_refval[16], *newline;
	char normalized_module_name[64];
	int refcount, path_len, read_status = 0, trailing_char;

	if (rc_module_name_sysfs_normalize(
		    module_name, normalized_module_name,
		    sizeof(normalized_module_name)) != 0)
		return -1;
	path_len = snprintf(mod_path, sizeof(mod_path), "/sys/module/%s/refcnt",
			    normalized_module_name);
	if (path_len < 0 || path_len >= (int)sizeof(mod_path))
		return -1;
	fp = fopen(mod_path, "r");
	if (!fp)
		return -1;

	if (!fgets(mod_refval, sizeof(mod_refval), fp))
		read_status = -1;
	if (ferror(fp))
		read_status = -1;

	if (read_status == 0) {
		/* Require EOF after this one complete line; reject truncation and tails. */
		newline = strchr(mod_refval, '\n');
		if (newline)
			*newline = '\0';
		trailing_char = fgetc(fp);
		if (trailing_char != EOF || ferror(fp))
			read_status = -1;
	}
	if (fclose(fp) != 0)
		read_status = -1;
	if (read_status != 0)
		return -1;

	if (module_refcount_parse(mod_refval, &refcount) != 0)
		return -1;
	return refcount;
}

int
module_smart_load(const char *module_name, const char *module_param)
{
	char *param_copy = NULL, *cursor, *token;
	char *argv[32];
	int argc = 0, ret, module_status;

	if (!is_safe_module_name(module_name))
		return 0;
	module_status = is_module_loaded_status(module_name);
	if (!rc_module_load_probe_allows_attempt(module_status))
		return 0;

	argv[argc++] = "modprobe";
	argv[argc++] = "-q";
	argv[argc++] = (char *)module_name;

	if (module_param && *module_param) {
		param_copy = strdup(module_param);
		if (!param_copy)
			return 0;
		cursor = param_copy;
		while ((token = strsep(&cursor, " \t\r\n")) != NULL) {
			const unsigned char *p;
			if (!*token)
				continue;
			if (token[0] == '-' || argc >= (int)(sizeof(argv) / sizeof(argv[0])) - 1) {
				free(param_copy);
				return 0;
			}
			for (p = (const unsigned char *)token; *p; p++) {
				if (*p < 32 || *p == 127) {
					free(param_copy);
					return 0;
				}
			}
			argv[argc++] = token;
		}
	}
	argv[argc] = NULL;
	ret = _eval(argv, NULL, 0, NULL);
	free(param_copy);

	return (ret == 0) ? 1 : 0;
}

int
module_smart_load_verified(const char *module_name, const char *module_param)
{
	static const rc_module_load_ops_t ops = {
		module_smart_load,
		is_module_loaded_status
	};
	int status;

	status = rc_module_load_verified(module_name, module_param, &ops);
	if (status != 0)
		errno = status;
	return status;
}

int
module_smart_unload(const char *module_name, int recurse_unload)
{
	int ret, refcount;
	char *modprobe_argv[] = { "modprobe", "-r", (char *)module_name, NULL };
	char *rmmod_argv[] = { "rmmod", (char *)module_name, NULL };

	if (!is_safe_module_name(module_name))
		return 0;
	refcount = get_module_refcount(module_name);

	/* check module not loaded */
	if (refcount < 0)
		return 0;

	/* check module is used */
	if (refcount > 0)
		return 1;

	ret = recurse_unload ? _eval(modprobe_argv, NULL, 0, NULL) :
		_eval(rmmod_argv, NULL, 0, NULL);

	return (ret == 0) ? 1 : 0;
}

int
module_smart_unload_verified(const char *module_name, int recurse_unload)
{
	static const rc_module_unload_ops_t ops = {
		module_smart_unload,
		is_module_loaded_status
	};
	int status;

	status = rc_module_unload_verified(module_name, recurse_unload, &ops);
	if (status != 0)
		errno = status;
	return status;
}

int
module_param_get(const char *module_name, const char *module_param, char *param_value, size_t param_value_size)
{
	FILE *fp;
	char mod_path[256];
	size_t len;
	int next_char;

	if (!param_value || param_value_size < 2 || param_value_size > INT_MAX ||
	    module_parameter_path(mod_path, sizeof(mod_path), module_name, module_param) < 0)
		return -1;

	fp = fopen(mod_path, "r");
	if (!fp)
		return -1;

	if (!fgets(param_value, (int)param_value_size, fp)) {
		fclose(fp);
		return -1;
	}

	len = strlen(param_value);
	if (len > 0 && param_value[len - 1] == '\n') {
		param_value[--len] = '\0';
	} else if (len == param_value_size - 1) {
		next_char = fgetc(fp);
		if (next_char != EOF && next_char != '\n') {
			fclose(fp);
			param_value[0] = '\0';
			return -1;
		}
	}

	if (ferror(fp)) {
		fclose(fp);
		param_value[0] = '\0';
		return -1;
	}
	fclose(fp);

	return 0;
}
int
module_param_set_int(const char *module_name, const char *module_param, int param_value)
{
	char mod_path[256];

	if (module_parameter_path(mod_path, sizeof(mod_path), module_name, module_param) < 0)
		return -1;

	return fput_int(mod_path, param_value);
}

void
oom_score_adjust(pid_t pid, int oom_score_adj)
{
	char proc_path[40];
	int path_len;

	if (pid <= 0)
		return;
	path_len = snprintf(proc_path, sizeof(proc_path), "/proc/%u/oom_score_adj", (unsigned int)pid);
	if (path_len < 0 || path_len >= (int)sizeof(proc_path))
		return;
	fput_int(proc_path, oom_score_adj);
}

#if defined (USE_NAND_FLASH)
static int rwfs_mount_ready;
static int rwfs_mountpoint_created;

static int rwfs_ubi_attachment_presence(int mtd_rwfs, int *presence);

static void
rwfs_mount_load_ubi(void *context)
{
	(void)context;
	(void)module_smart_load("ubi", NULL);
}

static int
rwfs_mount_ubi_module_status(void *context)
{
	(void)context;
	return is_module_loaded_status("ubi");
}

static int
rwfs_mount_ubi_attachment_status(void *context, int mtd_rwfs, int *presence)
{
	(void)context;
	return rwfs_ubi_attachment_presence(mtd_rwfs, presence);
}

static int
rwfs_mount_attach_ubi(void *context, int mtd_rwfs)
{
	(void)context;
	if (doSystem("ubiattach -p /dev/mtd%d -d %d", mtd_rwfs, mtd_rwfs) != 0)
		return EIO;
	return 0;
}

static int
rwfs_mount_prepare_mountpoint(void *context, const char *mountpoint)
{
	struct stat st;

	(void)context;
	if (mkdir(mountpoint, 0755) == 0) {
		rwfs_mountpoint_created = 1;
	} else if (errno != EEXIST) {
		return errno ? errno : EIO;
	}
	if (lstat(mountpoint, &st) != 0)
		return errno ? errno : EIO;
	if (S_ISLNK(st.st_mode))
		return ELOOP;
	if (!S_ISDIR(st.st_mode))
		return ENOTDIR;
	return 0;
}

static int
rwfs_mount_ubifs(void *context, int mtd_rwfs, const char *mountpoint)
{
	char device[16];
	int path_len;

	(void)context;
	path_len = snprintf(device, sizeof(device), "/dev/ubi%d_0", mtd_rwfs);
	if (path_len < 0 || path_len >= (int)sizeof(device))
		return ENAMETOOLONG;
	if (mount(device, mountpoint, "ubifs", 0, NULL) != 0)
		return errno ? errno : EIO;
	return 0;
}

int mount_rwfs_partition(void)
{
	static const rc_rwfs_mount_ops_t ops = {
		rwfs_mount_load_ubi,
		rwfs_mount_ubi_module_status,
		rwfs_mount_ubi_attachment_status,
		rwfs_mount_attach_ubi,
		rwfs_mount_prepare_mountpoint,
		rwfs_mount_ubifs
	};
	int mtd_rwfs;
	int mount_status;
	int mtd_lookup_errno, mtd_lookup_status;
	int mount_nvram_result, mount_nvram_errno, mount_enabled = 0;
	char *mount_nvram_value = NULL;
	const char *mp_rwfs = MP_MTD_RWFS;

	rwfs_mount_ready = 0;
	rwfs_mountpoint_created = 0;
	errno = 0;
	mount_nvram_result = nvram_get_checked("mtd_rwfs_mount", &mount_nvram_value);
	mount_nvram_errno = errno;
	mount_status = storage_rwfs_mount_nvram_status(
		mount_nvram_result, mount_nvram_errno,
		mount_nvram_value, &mount_enabled);
	if (mount_status != 0) {
		errno = mount_status;
		logmessage(LOGNAME,
			   "cannot read configured RWFS mount policy (status=%d)",
			   mount_status);
		errno = mount_status;
		return mount_status;
	}
	if (!mount_enabled)
		return 0;

	errno = 0;
	mtd_rwfs = mtd_dev_idx(MTD_PART_NAME_RWFS);
	mtd_lookup_errno = errno;
	mtd_lookup_status = storage_rwfs_mtd_lookup_status(
		mtd_rwfs, mtd_lookup_errno);
	if (mtd_lookup_status != 0) {
		errno = mtd_lookup_status;
		logmessage(LOGNAME,
			   "cannot identify configured RWFS MTD partition (status=%d)",
			   mtd_lookup_status);
		errno = mtd_lookup_status;
		return mtd_lookup_status;
	}
	if (mtd_rwfs < 3)
		return 0;

	mount_status = rc_rwfs_mount_execute(1, mtd_rwfs, mp_rwfs, &ops, NULL);
	if (mount_status != 0) {
		if (rwfs_mountpoint_created && rmdir(mp_rwfs) != 0 && errno != ENOENT) {
			logmessage(LOGNAME, "cannot remove unused RWFS mountpoint %s (errno %d)",
				   mp_rwfs, errno ? errno : EIO);
		}
		errno = mount_status;
		logmessage(LOGNAME, "cannot mount configured RWFS at %s on MTD%d (status=%d)",
			   mp_rwfs, mtd_rwfs, mount_status);
		errno = mount_status;
		return mount_status;
	}
	rwfs_mountpoint_created = 0;
	rwfs_mount_ready = 1;
	logmessage(LOGNAME, "mounted RWFS UBIFS from MTD%d at %s", mtd_rwfs, mp_rwfs);
	return 0;
}

static int
rwfs_ubi_attachment_presence(int mtd_rwfs, int *presence)
{
	char ubi_path[80], mtd_path[96];
	struct stat st;
	FILE *fp;
	int attached_mtd, path_len;
	int class_stat_status, class_stat_errno, class_status;
	int mtd_num_scan_result, mtd_num_scan_errno, mtd_num_scan_status;

	if (mtd_rwfs < 0 || !presence)
		return EINVAL;
	*presence = STORAGE_OPTWARE_STOP_UNKNOWN;
	/*
	 * Only a missing device beneath an existing UBI class is an absent
	 * attachment. A missing/unmounted class directory makes the probe UNKNOWN.
	 */
	errno = 0;
	class_stat_status = stat("/sys/class/ubi", &st);
	class_stat_errno = errno;
	class_status = storage_rwfs_ubi_sysfs_class_status(
		class_stat_status, class_stat_errno,
		class_stat_status == 0 && S_ISDIR(st.st_mode));
	if (class_status != 0)
		return class_status;

	path_len = snprintf(ubi_path, sizeof(ubi_path), "/sys/class/ubi/ubi%d", mtd_rwfs);
	if (path_len < 0 || path_len >= (int)sizeof(ubi_path))
		return ENAMETOOLONG;
	if (stat(ubi_path, &st) != 0) {
		if (errno == ENOENT) {
			*presence = STORAGE_OPTWARE_STOP_ABSENT;
			return 0;
		}
		return errno ? errno : EIO;
	}
	if (!S_ISDIR(st.st_mode))
		return ENOTDIR;

	path_len = snprintf(mtd_path, sizeof(mtd_path), "%s/mtd_num", ubi_path);
	if (path_len < 0 || path_len >= (int)sizeof(mtd_path))
		return ENAMETOOLONG;
	fp = fopen(mtd_path, "r");
	if (!fp)
		return errno ? errno : EIO;
	errno = 0;
	mtd_num_scan_result = fscanf(fp, "%d", &attached_mtd);
	mtd_num_scan_errno = errno;
	mtd_num_scan_status = storage_rwfs_mtd_num_read_status(
		mtd_num_scan_result, mtd_num_scan_errno);
	if (mtd_num_scan_status != 0) {
		(void)fclose(fp);
		errno = mtd_num_scan_status;
		return mtd_num_scan_status;
	}
	if (fclose(fp) != 0)
		return errno ? errno : EIO;
	if (attached_mtd != mtd_rwfs)
		return EBUSY;
	*presence = STORAGE_OPTWARE_STOP_RUNNING;
	return 0;
}

int umount_rwfs_partition(void)
{
	int mtd_rwfs;
	int operation_status;
	int mtd_lookup_errno, mtd_lookup_status;
	int detach_command_status = 0;
	int ubi_before, ubi_after;
	int mountpoint_check_status, rwfs_is_dir = 0;
	const char *mp_rwfs = MP_MTD_RWFS;

	mountpoint_check_status = check_if_dir_exist_status(
		mp_rwfs, &rwfs_is_dir);
	if (mountpoint_check_status != 0) {
		if (mountpoint_check_status < 0)
			mountpoint_check_status = errno > 0 ? errno : EIO;
		errno = mountpoint_check_status;
		logmessage(LOGNAME,
			   "cannot inspect RWFS mountpoint %s; refusing UBI detach (status=%d)",
			   mp_rwfs, mountpoint_check_status);
		errno = mountpoint_check_status;
		return mountpoint_check_status;
	}

	if (rwfs_is_dir) {
		/*
		 * opt-umount uses the nonblocking lifecycle lock. If MTD startup
		 * still owns it, preserve the mounted filesystem and UBI attachment.
		 */
		if (doSystem("/usr/bin/opt-umount.sh %s %s", "/dev/ubi", mp_rwfs) != 0) {
			errno = EIO;
			logmessage(LOGNAME, "refusing to unmount RWFS: Optware teardown did not complete");
			errno = EIO;
			return EIO;
		}

		if (umount(mp_rwfs) == 0) {
			rmdir(mp_rwfs);
		} else if (errno != EINVAL && errno != ENOENT) {
			operation_status = errno ? errno : EIO;
			errno = operation_status;
			logmessage(LOGNAME, "cannot unmount RWFS at %s (errno %d); keeping UBI attached",
				   mp_rwfs, operation_status);
			errno = operation_status;
			return operation_status;
		}
	}

	errno = 0;
	mtd_rwfs = mtd_dev_idx(MTD_PART_NAME_RWFS);
	mtd_lookup_errno = errno;
	mtd_lookup_status = storage_rwfs_mtd_lookup_status(
		mtd_rwfs, mtd_lookup_errno);
	if (mtd_lookup_status != 0) {
		errno = mtd_lookup_status;
		logmessage(LOGNAME,
			   "cannot identify RWFS MTD partition; refusing storage persistence (status=%d)",
			   mtd_lookup_status);
		errno = mtd_lookup_status;
		return mtd_lookup_status;
	}
	if (mtd_rwfs < 3)
		return 0;

	operation_status = rwfs_ubi_attachment_presence(mtd_rwfs, &ubi_before);
	if (operation_status != 0) {
		errno = operation_status;
		logmessage(LOGNAME, "cannot verify RWFS UBI attachment on MTD%d (status=%d)",
			   mtd_rwfs, operation_status);
		errno = operation_status;
		return operation_status;
	}

	ubi_after = ubi_before;
	if (ubi_before == STORAGE_OPTWARE_STOP_RUNNING) {
		detach_command_status = doSystem("ubidetach -p /dev/mtd%d 2>/dev/null", mtd_rwfs);
		operation_status = rwfs_ubi_attachment_presence(mtd_rwfs, &ubi_after);
		if (operation_status != 0) {
			errno = operation_status;
			logmessage(LOGNAME, "cannot verify RWFS UBI detach postcondition on MTD%d (status=%d, command=%d)",
				   mtd_rwfs, operation_status, detach_command_status);
			errno = operation_status;
			return operation_status;
		}
	}

	if (!storage_optware_ubi_detach_complete(ubi_before, ubi_after)) {
		errno = EIO;
		logmessage(LOGNAME, "RWFS UBI remains attached or has unknown state on MTD%d (before=%d, after=%d, command=%d)",
			   mtd_rwfs, ubi_before, ubi_after, detach_command_status);
		errno = EIO;
		return EIO;
	}
	return 0;
}

static int rwfs_optware_result_fd = -1;
/* Hold the worker alive as the private process-group identity until stop. */
static int rwfs_optware_control_fd = -1;
static int rwfs_optware_start_pending = 0;
static int rwfs_optware_revoke_pending = 0;
static int rwfs_optware_revoke_contained = 0;
static int rwfs_optware_revoke_restart_pending = 0;
static int rwfs_optware_revoke_worker_active = 0;
static int rwfs_optware_revoke_worker_result = STORAGE_OPTWARE_START_CHILD_NONE;
static long rwfs_optware_revoke_worker_deadline = 0;
static int rwfs_optware_revoke_retry_backoff = 0;
static pid_t rwfs_optware_worker_pid = -1;
static unsigned int rwfs_optware_retry_delay =
	STORAGE_OPTWARE_RETRY_INITIAL_SECONDS;
static long rwfs_optware_retry_at = 0;
static char rwfs_optware_device[16];

static void
rwfs_optware_record_stop_error(int *stop_status, int error)
{
	if (*stop_status == 0)
		*stop_status = error > 0 ? error : EIO;
}

static int
rwfs_optware_worker_presence(pid_t child, int *presence)
{
	pid_t waited;
	int child_status;
	unsigned int interruptions = 0;

	if (child <= 0 || !presence)
		return EINVAL;

	do {
		waited = waitpid(child, &child_status, WNOHANG);
	} while (waited < 0 &&
		 rc_io_retry_on_eintr(errno, &interruptions));

	if (waited == 0) {
		*presence = STORAGE_OPTWARE_STOP_RUNNING;
		return 0;
	}
	if (waited == child || (waited < 0 && errno == ECHILD)) {
		*presence = STORAGE_OPTWARE_STOP_ABSENT;
		return 0;
	}

	*presence = STORAGE_OPTWARE_STOP_UNKNOWN;
	return errno ? errno : EIO;
}

static int
rwfs_optware_group_presence(pid_t process_group, int *presence)
{
	if (process_group <= 0 || !presence)
		return EINVAL;

	if (kill(-process_group, 0) == 0) {
		*presence = STORAGE_OPTWARE_STOP_RUNNING;
		return 0;
	}
	if (errno == ESRCH) {
		*presence = STORAGE_OPTWARE_STOP_ABSENT;
		return 0;
	}

	*presence = STORAGE_OPTWARE_STOP_UNKNOWN;
	return errno ? errno : EIO;
}

static void
rwfs_optware_schedule_retry(void)
{
	if (rwfs_optware_retry_at != 0)
		return;

	rwfs_optware_retry_at = uptime() + (long)rwfs_optware_retry_delay;
	rwfs_optware_retry_delay =
		storage_optware_retry_next_delay(rwfs_optware_retry_delay);
}

static int
rwfs_optware_close_fd_adapter(int fd, void *context)
{
	(void)context;
	return close(fd);
}

static int
rwfs_optware_start_result_read(void)
{
	unsigned char child_status = 1;
	ssize_t bytes_read;
	unsigned int interruptions = 0;
	int result, saved_errno, close_status;

	if (rwfs_optware_result_fd < 0)
		return STORAGE_OPTWARE_START_CHILD_NONE;

	do {
		bytes_read = read(rwfs_optware_result_fd, &child_status,
				  sizeof(child_status));
	} while (bytes_read < 0 &&
		 rc_io_retry_on_eintr(errno, &interruptions));

	if (bytes_read < 0) {
		saved_errno = errno > 0 ? errno : EIO;
		result = storage_optware_start_read_error_result(saved_errno);
		if (result == STORAGE_OPTWARE_START_CHILD_UNKNOWN) {
			logmessage(LOGNAME,
				   "cannot read MTD Optware startup result; retaining worker identity and result channel (errno %d)",
				   saved_errno);
			errno = saved_errno;
		}
		/* Preserve the child PID and descriptor until its result is readable. */
		return result;
	}

	result = storage_optware_start_decode_result((int)bytes_read,
						     (int)child_status);
	close_status = storage_optware_close_fd_once(
		&rwfs_optware_result_fd, rwfs_optware_close_fd_adapter, NULL);
	if (close_status != 0)
		logmessage(LOGNAME,
			   "cannot close MTD Optware result channel (errno %d)",
			   close_status);
	/*
	 * This byte reports hook-start completion, not process-group completion.
	 * PID 1's generic SIGCHLD reaper may already have reaped the group leader
	 * while daemonized hooks still run. Keep its PID as the PGID until the
	 * shutdown path verifies that both the child and its group are absent.
	 */

	return result;
}

static int
rwfs_optware_start_worker(int revoke_mode)
{
	int pipe_fd[2] = { -1, -1 };
	int control_pipe_fd[2] = { -1, -1 };
	int command_status, command_len;
	int saved_errno, restore_errno;
	int child_mask_blocked = 0;
	char command[128];
	unsigned char child_result;
	ssize_t written;
	unsigned int interruptions = 0;
	pid_t child;
	long revoke_started_at;
	sigset_t child_mask, old_mask;

	/* Do not overwrite either pipe or an unretired process-group identity. */
	if (rwfs_optware_result_fd >= 0 || rwfs_optware_control_fd >= 0 ||
	    rwfs_optware_worker_pid > 0) {
		errno = EBUSY;
		return -1;
	}

	errno = 0;
	if (revoke_mode)
		command_len = snprintf(command, sizeof(command), "%s",
				       "/usr/bin/opt-revoke.sh");
	else
		command_len = snprintf(command, sizeof(command),
				       "/usr/bin/opt-mount.sh %s %s",
				       rwfs_optware_device, MP_MTD_RWFS);
	saved_errno = storage_optware_start_command_errno(
		command_len, (int)sizeof(command), errno);
	if (saved_errno != 0) {
		if (command_len < 0)
			logmessage(LOGNAME,
				   "cannot format MTD Optware startup command (errno %d)",
				   saved_errno);
		else
			logmessage(LOGNAME,
				   "MTD Optware startup command is too long (errno %d)",
				   saved_errno);
		rc_service_lifecycle_restore_errno(saved_errno);
		return -1;
	}


	if (pipe(pipe_fd) != 0)
		goto failed;
	if (pipe(control_pipe_fd) != 0)
		goto failed;

	if (storage_optware_configure_result_pipe(pipe_fd[0], pipe_fd[1]) != 0 ||
	    storage_optware_configure_control_pipe(control_pipe_fd[0],
						    control_pipe_fd[1]) != 0)
		goto failed;

	/*
	 * PID 1's SIGCHLD handler reaps every child. Keep this worker unreapable
	 * until its PID, result pipe and lifetime-control pipe are published;
	 * otherwise an early setup failure can leave a recycled PID in PGID state.
	 */
	if (sigemptyset(&child_mask) != 0 ||
	    sigaddset(&child_mask, SIGCHLD) != 0 ||
	    sigprocmask(SIG_BLOCK, &child_mask, &old_mask) != 0)
		goto failed;
	child_mask_blocked = 1;

	child = fork();
	if (child < 0)
		goto failed;

	if (child == 0) {
		int signal_reset_status;
		int worker_exit_status = 0;
		char control_token;
		ssize_t control_bytes;

		close(pipe_fd[0]);
		close(control_pipe_fd[1]);
		if (setpgid(0, 0) != 0) {
			child_result = 1;
			worker_exit_status = 1;
			goto child_publish_result;
		}
		signal_reset_status = rc_child_signal_reset_status();
		if (signal_reset_status != 0) {
			logmessage(LOGNAME,
				   "cannot reset inherited signal state for MTD Optware worker (status %d)",
				   signal_reset_status);
			child_result = 1;
			worker_exit_status = 1;
			goto child_publish_result;
		}

		command_status = system(command);
		child_result = (command_status != -1 &&
				WIFEXITED(command_status) &&
				WEXITSTATUS(command_status) == 0) ? 0 : 1;

child_publish_result:
		do {
			written = write(pipe_fd[1], &child_result, sizeof(child_result));
		} while (written < 0 &&
			 rc_io_retry_on_eintr(errno, &interruptions));
		close(pipe_fd[1]);
		/*
		 * Even setup failures stay alive until PID 1 releases the control
		 * pipe. This keeps the exact child PID from being recycled between
		 * publication and stop, whether or not setpgid succeeded.
		 */
		(void)kill(1, SIGALRM);
		goto child_wait_for_release;
child_wait_for_release:
		for (;;) {
			control_bytes = read(control_pipe_fd[0], &control_token,
					     sizeof(control_token));
			if (control_bytes == 0)
				break;
			if (control_bytes < 0 && errno == EINTR)
				continue;
			if (control_bytes < 0)
				break;
		}
		close(control_pipe_fd[0]);
		_exit(worker_exit_status);
	}

	/* Create a private process group so shutdown can stop the whole hook tree. */
	if (setpgid(child, child) != 0 && errno != EACCES && errno != ESRCH)
		logmessage(LOGNAME, "cannot set MTD Optware worker process group (errno %d)", errno);
	close(pipe_fd[1]);
	close(control_pipe_fd[0]);
	rwfs_optware_result_fd = pipe_fd[0];
	rwfs_optware_control_fd = control_pipe_fd[1];
	rwfs_optware_worker_pid = child;
	if (revoke_mode) {
		rwfs_optware_revoke_worker_active = 1;
		rwfs_optware_revoke_worker_result = STORAGE_OPTWARE_START_CHILD_RUNNING;
		revoke_started_at = uptime();
		if (revoke_started_at < 0 ||
		    revoke_started_at > LONG_MAX -
			(long)STORAGE_OPTWARE_REVOKE_TIMEOUT_SECONDS)
			rwfs_optware_revoke_worker_deadline = 0;
		else
			rwfs_optware_revoke_worker_deadline = revoke_started_at +
				(long)STORAGE_OPTWARE_REVOKE_TIMEOUT_SECONDS;
	}

	if (sigprocmask(SIG_SETMASK, &old_mask, NULL) != 0) {
		saved_errno = errno > 0 ? errno : EIO;
		/*
		 * Restore only SIGCHLD as a fallback when it was enabled before this
		 * launch. If the caller already blocked it, preserve that contract.
		 */
		if (sigismember(&old_mask, SIGCHLD) == 0 &&
		    sigprocmask(SIG_UNBLOCK, &child_mask, NULL) != 0) {
			logmessage(LOGNAME,
				   "cannot unblock SIGCHLD after publishing MTD Optware worker (errno %d)",
				   errno > 0 ? errno : EIO);
		}
		logmessage(LOGNAME,
			   "cannot restore signal mask after publishing MTD Optware worker (errno %d)",
			   saved_errno);
		errno = saved_errno;
		return -1;
	}
	child_mask_blocked = 0;
	logmessage(LOGNAME, "started MTD Optware %s worker (pid %d)",
		   revoke_mode ? "firewall-revocation" : "startup", (int)child);
	return 0;

failed:
	saved_errno = errno > 0 ? errno : EIO;
	if (child_mask_blocked &&
	    sigprocmask(SIG_SETMASK, &old_mask, NULL) != 0) {
		restore_errno = errno > 0 ? errno : EIO;
		if (sigismember(&old_mask, SIGCHLD) == 0 &&
		    sigprocmask(SIG_UNBLOCK, &child_mask, NULL) != 0)
			logmessage(LOGNAME,
				   "cannot unblock SIGCHLD after failed MTD Optware worker launch (errno %d)",
				   errno > 0 ? errno : EIO);
		logmessage(LOGNAME,
			   "cannot restore signal mask after failed MTD Optware worker launch (errno %d)",
			   restore_errno);
	}
	logmessage(LOGNAME, "cannot launch MTD Optware startup worker (errno %d)",
		   saved_errno);
	if (pipe_fd[0] >= 0)
		close(pipe_fd[0]);
	if (pipe_fd[1] >= 0)
		close(pipe_fd[1]);
	if (control_pipe_fd[0] >= 0)
		close(control_pipe_fd[0]);
	if (control_pipe_fd[1] >= 0)
		close(control_pipe_fd[1]);
	errno = saved_errno;
	return -1;
}

/*
 * The deferred result poll is called by retry_rwfs_optware() before its
 * implementation below; keep the prototype visible to GNU89 compilers.
 */
static void rwfs_optware_schedule_result_poll(void);

/*
 * Called only in PID 1's deferred event loop; never blocks on external hooks.
 * Poll every five seconds, but exponentially back off actual relaunch attempts.
 */
int
retry_rwfs_optware(void)
{
	int child_result, saved_errno, stop_status, start_status;
	long now;

	/*
	 * Revisit runtime containment after asynchronous completion. Other
	 * protected listener groups may still be pending from the same refresh.
	 */
	if (rwfs_optware_revoke_contained)
		(void)services_reconcile_protected_listener_boot_mode();

	/*
	 * Firewall revocation must run user-owned init.d stop hooks, not merely
	 * terminate the worker that launched opt-mount.sh. PID 1 retires the old
	 * startup worker, runs opt-revoke.sh in a fresh private worker, and only
	 * clears revoke state after hook success and worker-group retirement.
	 */
	if (rwfs_optware_revoke_pending) {
		if (!rwfs_optware_revoke_worker_active) {
			if (rwfs_optware_worker_pid > 0 ||
			    rwfs_optware_result_fd >= 0 ||
			    rwfs_optware_control_fd >= 0) {
				stop_status = stop_rwfs_optware();
				if (stop_status != 0) {
					logmessage(LOGNAME,
						   "MTD Optware startup worker is not yet retired for firewall revocation (status=%d); refusing restart",
						   stop_status);
					rwfs_optware_schedule_retry();
					rwfs_optware_schedule_result_poll();
					return 1;
				}
				rwfs_optware_retry_at = 0;
				rwfs_optware_retry_delay = STORAGE_OPTWARE_RETRY_INITIAL_SECONDS;
				rwfs_optware_revoke_retry_backoff = 0;
			} else if (rwfs_optware_revoke_retry_backoff) {
				now = uptime();
				if (now < rwfs_optware_retry_at) {
					rwfs_optware_schedule_result_poll();
					return 1;
				}
				rwfs_optware_retry_at = 0;
				rwfs_optware_revoke_retry_backoff = 0;
			} else {
				/* The initial callback wakeup is not a retry backoff. */
				rwfs_optware_retry_at = 0;
				rwfs_optware_retry_delay = STORAGE_OPTWARE_RETRY_INITIAL_SECONDS;
			}

			start_status = rwfs_optware_start_worker(1);
			if (start_status != 0) {
				saved_errno = errno > 0 ? errno : EIO;
				logmessage(LOGNAME,
					   "cannot launch MTD Optware firewall-revocation worker (status=%d)",
					   saved_errno);
				/* A restore error may be reported after child publication. */
				if (!rwfs_optware_revoke_worker_active) {
					rwfs_optware_revoke_retry_backoff = 1;
					rwfs_optware_schedule_retry();
				}
			}
			rwfs_optware_schedule_result_poll();
			return 1;
		}

		if (rwfs_optware_revoke_worker_result == STORAGE_OPTWARE_START_CHILD_RUNNING) {
			child_result = rwfs_optware_start_result_read();
			if (child_result == STORAGE_OPTWARE_START_CHILD_RUNNING ||
			    child_result == STORAGE_OPTWARE_START_CHILD_UNKNOWN) {
				now = uptime();
				if (storage_optware_revoke_worker_timeout_required(
					    rwfs_optware_revoke_worker_active, 1, now,
					    rwfs_optware_revoke_worker_deadline)) {
					rwfs_optware_revoke_worker_result =
						STORAGE_OPTWARE_START_CHILD_FAILURE;
					logmessage(LOGNAME,
						   "MTD Optware firewall-revocation hooks exceeded %u seconds or lost their deadline; terminating private process group",
						   STORAGE_OPTWARE_REVOKE_TIMEOUT_SECONDS);
				} else if (child_result == STORAGE_OPTWARE_START_CHILD_RUNNING) {
					rwfs_optware_schedule_result_poll();
					return 1;
				} else {
					saved_errno = errno > 0 ? errno : EIO;
					logmessage(LOGNAME,
						   "MTD Optware firewall-revocation result is unreadable; retaining worker identity (status=%d)",
						   saved_errno);
					rwfs_optware_schedule_retry();
					rwfs_optware_schedule_result_poll();
					errno = saved_errno;
					return 1;
				}
			} else {
				rwfs_optware_revoke_worker_deadline = 0;
				rwfs_optware_revoke_worker_result =
					child_result == STORAGE_OPTWARE_START_CHILD_SUCCESS ?
					STORAGE_OPTWARE_START_CHILD_SUCCESS :
					STORAGE_OPTWARE_START_CHILD_FAILURE;
			}
		}

		/* Hook execution ended; retire the private worker group as well. */
		stop_status = stop_rwfs_optware();
		if (stop_status != 0) {
			logmessage(LOGNAME,
				   "MTD Optware firewall-revocation worker group is not confirmed absent (status=%d); refusing restart",
				   stop_status);
			rwfs_optware_schedule_retry();
			rwfs_optware_schedule_result_poll();
			return 1;
		}
		rwfs_optware_revoke_worker_deadline = 0;
		if (!storage_optware_revoke_hooks_complete(
			    rwfs_optware_revoke_worker_result, stop_status)) {
			logmessage(LOGNAME,
				   "MTD Optware init.d stop hooks failed (worker=%d, status=%d); preserving revoke state for retry",
				   rwfs_optware_revoke_worker_result, stop_status);
			rwfs_optware_revoke_worker_active = 0;
			rwfs_optware_revoke_worker_result = STORAGE_OPTWARE_START_CHILD_NONE;
			rwfs_optware_revoke_retry_backoff = 1;
			rwfs_optware_schedule_retry();
			rwfs_optware_schedule_result_poll();
			return 1;
		}

		rwfs_optware_revoke_worker_active = 0;
		rwfs_optware_revoke_worker_result = STORAGE_OPTWARE_START_CHILD_NONE;
		rwfs_optware_revoke_retry_backoff = 0;
		rwfs_optware_revoke_pending = 0;
		rwfs_optware_revoke_contained = 1;
		rwfs_optware_start_pending =
			storage_optware_mtd_revoke_resume_allowed(
				rwfs_optware_revoke_restart_pending, stop_status);
		rwfs_optware_revoke_restart_pending = 0;
		rwfs_optware_retry_at = 0;
		rwfs_optware_retry_delay = STORAGE_OPTWARE_RETRY_INITIAL_SECONDS;
		if (rwfs_optware_start_pending) {
			rwfs_optware_schedule_retry();
			rwfs_optware_schedule_result_poll();
		}
		(void)services_reconcile_protected_listener_boot_mode();
		return 1;
	}

	if (!rwfs_optware_start_pending)
		return 0;

	/*
	 * Keep a five-second fallback poll armed until startup completes. The
	 * worker's SIGALRM is the fast path; it must not be the only wakeup,
	 * because unrelated alarm users or a failed signal can consume that edge.
	 */
	child_result = rwfs_optware_start_result_read();
	if (child_result == STORAGE_OPTWARE_START_CHILD_RUNNING) {
		rwfs_optware_schedule_result_poll();
		return 1;
	}
	if (child_result == STORAGE_OPTWARE_START_CHILD_UNKNOWN) {
		saved_errno = errno > 0 ? errno : EIO;
		logmessage(LOGNAME,
			   "MTD Optware worker result is unreadable; retaining its channel and scheduling another read (status=%d)",
			   saved_errno);
		rwfs_optware_schedule_retry();
		rwfs_optware_schedule_result_poll();
		errno = saved_errno;
		return 1;
	}
	if (child_result == STORAGE_OPTWARE_START_CHILD_SUCCESS) {
		rwfs_optware_start_pending = 0;
		rwfs_optware_retry_at = 0;
		rwfs_optware_retry_delay = STORAGE_OPTWARE_RETRY_INITIAL_SECONDS;
		logmessage(LOGNAME, "MTD Optware startup completed successfully");
		return 0;
	}
	if (child_result == STORAGE_OPTWARE_START_CHILD_FAILURE)
		logmessage(LOGNAME, "MTD Optware startup failed; preserving pending state for retry");

	rwfs_optware_schedule_retry();
	if (uptime() < rwfs_optware_retry_at) {
		rwfs_optware_schedule_result_poll();
		return 1;
	}

	rwfs_optware_retry_at = 0;
	/*
	 * A failed attempt may have left daemonized hooks in its private group.
	 * Retire that group before replacing its PID/PGID with a new worker.
	 */
	if (rwfs_optware_worker_pid > 0) {
		stop_status = stop_rwfs_optware();
		rwfs_optware_start_pending = 1;
		if (stop_status != 0) {
			logmessage(LOGNAME,
				   "previous MTD Optware worker group is not confirmed stopped (status=%d); delaying retry",
				   stop_status);
			rwfs_optware_schedule_retry();
			rwfs_optware_schedule_result_poll();
			return 1;
		}
	}
	start_status = services_protected_listener_start_status("MTD Optware services");
	if (start_status != 0) {
		logmessage(LOGNAME,
			   "deferring MTD Optware retry because router firewall authorization is not verified (status=%d)",
			   start_status);
		rwfs_optware_schedule_retry();
		rwfs_optware_schedule_result_poll();
		return 1;
	}
	rwfs_optware_revoke_contained = 0;
	if (rwfs_optware_start_worker(0) != 0) {
		logmessage(LOGNAME, "MTD Optware startup worker could not be relaunched; will retry");
		rwfs_optware_schedule_retry();
	}
	rwfs_optware_schedule_result_poll();

	return 1;
}

/*
 * Use PID 1's shared precise-deadline scheduler for the asynchronous Optware
 * result-channel fallback poll; do not round-trip through alarm()'s seconds.
 */
static void
rwfs_optware_schedule_result_poll(void)
{
	init_schedule_alarm_earliest(5U);
}

int start_rwfs_optware(void)
{
	int mtd_rwfs;
	int start_status, mtd_lookup_errno;
	int mtd_start_allowed;
	int mountpoint_check_status, rwfs_is_dir = 0;

	/* No RWFS mount, pending attempt, or unretired worker group is a no-op. */
	if (!rwfs_mount_ready || rwfs_optware_start_pending ||
	    rwfs_optware_revoke_pending || rwfs_optware_revoke_worker_active ||
	    rwfs_optware_worker_pid > 0)
		return 0;

	mountpoint_check_status = check_if_dir_exist_status(
		MP_MTD_RWFS, &rwfs_is_dir);
	if (mountpoint_check_status != 0) {
		if (mountpoint_check_status < 0)
			mountpoint_check_status = errno > 0 ? errno : EIO;
		logmessage(LOGNAME,
			   "cannot inspect RWFS mountpoint %s; refusing Optware startup (status=%d)",
			   MP_MTD_RWFS, mountpoint_check_status);
		errno = mountpoint_check_status;
		return mountpoint_check_status;
	}
	if (!rwfs_is_dir)
		return 0;

	/* A failed lookup is not the same as a valid unsupported MTD index. */
	errno = 0;
	mtd_rwfs = mtd_dev_idx(MTD_PART_NAME_RWFS);
	mtd_lookup_errno = errno;
	start_status = storage_optware_mtd_start_status(
		mtd_rwfs, mtd_lookup_errno, &mtd_start_allowed);
	if (start_status != 0) {
		logmessage(LOGNAME,
			   "cannot identify RWFS MTD partition; refusing Optware startup (status=%d)",
			   start_status);
		errno = start_status;
		return start_status;
	}
	if (!mtd_start_allowed)
		return 0;

	snprintf(rwfs_optware_device, sizeof(rwfs_optware_device),
		 "/dev/ubi%d_0", mtd_rwfs);
	start_status = services_protected_listener_start_status("MTD Optware services");
	if (start_status != 0) {
		/*
		 * Preserve the MTD request and let PID 1 retry after firewall/mode
		 * authorization becomes available; this is a deferred start, not a
		 * failed router boot operation.
		 */
		rwfs_optware_start_pending = 1;
		logmessage(LOGNAME,
			   "deferring MTD Optware startup because router firewall authorization is not verified (status=%d)",
			   start_status);
		rwfs_optware_schedule_retry();
		rwfs_optware_schedule_result_poll();
		return 0;
	}
	rwfs_optware_revoke_contained = 0;
	rwfs_optware_start_pending = 1;
	start_status = rwfs_optware_start_worker(0);
	if (start_status != 0) {
		logmessage(LOGNAME, "initial MTD Optware startup launch failed; will retry");
		rwfs_optware_schedule_retry();
	}
	/* Poll even if the worker does not signal, without delaying other work. */
	rwfs_optware_schedule_result_poll();
	return start_status;
}

/*
 * Stop the boot worker before ordinary services during shutdown. The worker
 * and its shell/hooks share a private process group; terminate that group
 * before stopping router services. RWFS teardown remains the fail-closed
 * backstop if a hook cannot be stopped or the lifecycle lock stays busy.
 */
int
stop_rwfs_optware(void)
{
	sigset_t child_mask, old_mask;
	pid_t child;
	int worker_presence = STORAGE_OPTWARE_STOP_ABSENT;
	int group_presence = STORAGE_OPTWARE_STOP_ABSENT;
	int stop_status = 0;
	int operation_status;
	int attempt;
	int result;
	int saved_errno;
	int restore_status;
	int restore_how;
	int fallback_errno;

	sigemptyset(&child_mask);
	sigaddset(&child_mask, SIGCHLD);
	if (sigprocmask(SIG_BLOCK, &child_mask, &old_mask) != 0) {
		stop_status = errno > 0 ? errno : EIO;
		logmessage(LOGNAME, "cannot block SIGCHLD while stopping MTD Optware startup (errno %d)", stop_status);
		rc_service_lifecycle_restore_errno(stop_status);
		return stop_status;
	}

	/* Do not discard the worker identity until its process and private group
	 * have both been observed absent. */
	rwfs_optware_start_pending = 0;
	rwfs_optware_retry_at = 0;
	rwfs_optware_retry_delay = STORAGE_OPTWARE_RETRY_INITIAL_SECONDS;
	child = rwfs_optware_worker_pid;

	if (child > 0) {
		operation_status = rwfs_optware_worker_presence(child, &worker_presence);
		if (operation_status != 0)
			rwfs_optware_record_stop_error(&stop_status, operation_status);
		operation_status = rwfs_optware_group_presence(child, &group_presence);
		if (operation_status != 0)
			rwfs_optware_record_stop_error(&stop_status, operation_status);

		/*
		 * A group existence probe is not an ownership proof once the direct
		 * child has been reaped. Require both the unreaped worker and its group
		 * before signalling the group; otherwise signal only the exact live
		 * child (when known) and leave any unowned group untouched.
		 */
		if (storage_optware_group_signal_allowed(worker_presence, group_presence)) {
			if (kill(-child, SIGTERM) != 0 && errno != ESRCH)
				rwfs_optware_record_stop_error(&stop_status, errno);
		} else if (worker_presence == STORAGE_OPTWARE_STOP_RUNNING) {
			if (kill(child, SIGTERM) != 0 && errno != ESRCH)
				rwfs_optware_record_stop_error(&stop_status, errno);
		}

		/*
		 * Closing the control endpoint also releases the worker if it reaches
		 * its pipe wait before SIGTERM takes effect. SIGCHLD remains blocked,
		 * so the direct child stays waitable until both group signals finish.
		 */
		if (rwfs_optware_control_fd >= 0) {
			int control_fd = rwfs_optware_control_fd;

			rwfs_optware_control_fd = -1;
			if (close(control_fd) != 0)
				rwfs_optware_record_stop_error(&stop_status, errno);
		}
		operation_status = service_wait_seconds(1);
		if (operation_status != 0)
			rwfs_optware_record_stop_error(
				&stop_status, errno > 0 ? errno : EIO);

		/*
		 * SIGCHLD remains blocked. Do not call waitpid-based worker_presence
		 * here: an exited child must remain an unreaped PGID anchor until the
		 * final group signal has been sent or ruled out.
		 */
		operation_status = rwfs_optware_group_presence(child, &group_presence);
		if (operation_status != 0)
			rwfs_optware_record_stop_error(&stop_status, operation_status);

		if (storage_optware_group_signal_allowed(worker_presence, group_presence)) {
			if (kill(-child, SIGKILL) != 0 && errno != ESRCH)
				rwfs_optware_record_stop_error(&stop_status, errno);
		} else if (worker_presence == STORAGE_OPTWARE_STOP_RUNNING) {
			if (kill(child, SIGKILL) != 0 && errno != ESRCH)
				rwfs_optware_record_stop_error(&stop_status, errno);
		}

		/*
		 * Never reap a process group by numeric ID: after the leader is reaped that numeric group
		 * can be reused, and group-wide waitpid could consume unrelated
		 * children. Once the final group signal is sent, however, PID 1 must
		 * let its central SIGCHLD reaper collect adopted hook zombies. A zombie
		 * still makes kill(-pgid, 0) report the group as present, even though
		 * it can no longer access storage.
		 */
		if (getpid() == 1) {
			if (sigprocmask(SIG_UNBLOCK, &child_mask, NULL) != 0) {
				rwfs_optware_record_stop_error(
					&stop_status, errno > 0 ? errno : EIO);
			} else {
				for (attempt = 0; attempt < 3; attempt++) {
					/*
					 * The SIGCHLD handler performs the shared child-drain
					 * drain and updates PID 1's tracked console-child state.
					 * Prompt another bounded sweep in case a prior sweep hit
					 * its child-count budget.
					 */
					if (kill(getpid(), SIGCHLD) != 0)
						rwfs_optware_record_stop_error(
							&stop_status, errno > 0 ? errno : EIO);
					operation_status = rwfs_optware_group_presence(
						child, &group_presence);
					if (operation_status != 0)
						rwfs_optware_record_stop_error(
							&stop_status, operation_status);
					if (group_presence == STORAGE_OPTWARE_STOP_ABSENT)
						break;
					if (attempt < 2) {
						operation_status = service_wait_seconds(1);
						if (operation_status != 0)
							rwfs_optware_record_stop_error(
								&stop_status,
								errno > 0 ? errno : EIO);
					}
				}
			}
		} else {
			/* Non-PID-1 callers have no authority to invoke PID 1's reaper. */
			for (attempt = 0; attempt < 3; attempt++) {
				operation_status = rwfs_optware_group_presence(
					child, &group_presence);
				if (operation_status != 0)
					rwfs_optware_record_stop_error(
						&stop_status, operation_status);
				if (group_presence == STORAGE_OPTWARE_STOP_ABSENT)
					break;
				if (attempt < 2) {
					operation_status = service_wait_seconds(1);
					if (operation_status != 0)
						rwfs_optware_record_stop_error(
							&stop_status, errno > 0 ? errno : EIO);
				}
			}
		}

		/*
		 * No process-group signal or group-wide wait is allowed beyond this
		 * point. The central reaper may already have collected the worker;
		 * an exact waitpid is safe and treats that case as ECHILD/absent.
		 */
		if (worker_presence != STORAGE_OPTWARE_STOP_ABSENT) {
			operation_status = rwfs_optware_worker_presence(child, &worker_presence);
			if (operation_status != 0)
				rwfs_optware_record_stop_error(&stop_status, operation_status);
		}
		operation_status = rwfs_optware_group_presence(child, &group_presence);
		if (operation_status != 0)
			rwfs_optware_record_stop_error(&stop_status, operation_status);

		if (worker_presence != STORAGE_OPTWARE_STOP_ABSENT)
			rwfs_optware_record_stop_error(&stop_status, ETIMEDOUT);
		if (group_presence != STORAGE_OPTWARE_STOP_ABSENT)
			rwfs_optware_record_stop_error(&stop_status, ETIMEDOUT);
	}

	if (rwfs_optware_control_fd >= 0) {
		int control_fd = rwfs_optware_control_fd;

		rwfs_optware_control_fd = -1;
		if (close(control_fd) != 0)
			rwfs_optware_record_stop_error(&stop_status, errno);
	}
	result = storage_optware_stop_policy_result(worker_presence,
						    group_presence, stop_status);
	if (result == 0) {
		rwfs_optware_worker_pid = -1;
		if (rwfs_optware_result_fd >= 0) {
			operation_status = storage_optware_close_fd_once(
				&rwfs_optware_result_fd, rwfs_optware_close_fd_adapter, NULL);
			if (operation_status != 0)
				rwfs_optware_record_stop_error(&stop_status, operation_status);
		}
	}

	if (sigprocmask(SIG_SETMASK, &old_mask, NULL) != 0) {
		restore_status = errno > 0 ? errno : EIO;
		rwfs_optware_record_stop_error(&stop_status, restore_status);
		/* PID 1 may have unblocked SIGCHLD above to reap adopted hook zombies. */
		errno = 0;
		restore_how = storage_optware_sigchld_restore_how(
			sigismember(&old_mask, SIGCHLD));
		if (restore_how < 0) {
			fallback_errno = errno > 0 ? errno : EIO;
			rwfs_optware_record_stop_error(&stop_status, fallback_errno);
			logmessage(LOGNAME,
				   "cannot inspect prior SIGCHLD mask after Optware stop (errno %d)",
				   fallback_errno);
		} else if (sigprocmask(restore_how, &child_mask, NULL) != 0) {
			fallback_errno = errno > 0 ? errno : EIO;
			rwfs_optware_record_stop_error(&stop_status, fallback_errno);
			logmessage(LOGNAME,
				   "cannot restore prior SIGCHLD delivery after Optware stop (errno %d)",
				   fallback_errno);
		}
		logmessage(LOGNAME,
			   "cannot restore full SIGCHLD mask after stopping MTD Optware startup (errno %d)",
			   restore_status);
	}

	result = storage_optware_stop_policy_result(worker_presence, group_presence,
						    stop_status);
	saved_errno = storage_optware_stop_result_errno(result);
	if (result != 0) {
		logmessage(LOGNAME,
			   "MTD Optware startup worker stop incomplete (worker=%d, group=%d, status=%d); refusing storage persistence",
			   worker_presence, group_presence, result);
		rc_service_lifecycle_restore_errno(saved_errno);
	}
	return result;
}

int
rwfs_optware_firewall_revoke_status(void)
{
	int stop_required = rwfs_optware_revoke_pending ||
		rwfs_optware_revoke_worker_active || rwfs_optware_worker_pid > 0 ||
		rwfs_optware_result_fd >= 0 || rwfs_optware_control_fd >= 0;
	int stop_complete = rwfs_optware_revoke_contained &&
		!rwfs_optware_revoke_worker_active && rwfs_optware_worker_pid <= 0 &&
		rwfs_optware_result_fd < 0 && rwfs_optware_control_fd < 0;
	int status = storage_optware_revoke_listener_stop_status(
		stop_required, stop_complete);

	if (status != 0)
		errno = status;
	return status;
}

/*
 * Firewall callbacks only queue work. PID 1's deferred retry loop later
 * retires the owned private process group without executing user stop hooks.
 */
int
request_rwfs_optware_firewall_revoke(void)
{
	if (rwfs_optware_revoke_contained)
		return storage_optware_revoke_listener_stop_status(1, 1);
	if (rwfs_optware_revoke_pending) {
		errno = EBUSY;
		return storage_optware_revoke_listener_stop_status(1, 0);
	}

	rwfs_optware_revoke_restart_pending =
		rwfs_optware_start_pending || rwfs_optware_worker_pid > 0 ||
		rwfs_optware_result_fd >= 0 || rwfs_optware_control_fd >= 0;
	if (!rwfs_optware_revoke_restart_pending)
		return 0;

	rwfs_optware_revoke_pending = 1;
	logmessage(LOGNAME,
		   "queuing deferred MTD Optware stop after protected-listener authorization was revoked");
	rwfs_optware_schedule_retry();
	rwfs_optware_schedule_result_poll();
	errno = EBUSY;
	return storage_optware_revoke_listener_stop_status(1, 0);
}
#else
inline int mount_rwfs_partition(void) { return 0; }
inline int umount_rwfs_partition(void) { return 0; }
inline int start_rwfs_optware(void) { return 0; }
inline int retry_rwfs_optware(void) { return 0; }
inline int stop_rwfs_optware(void) { return 0; }
inline int request_rwfs_optware_firewall_revoke(void) { return 0; }
#endif

static enum process_presence
service_lifecycle_scan(void *context, const char *service_name,
		       struct process_snapshot *snapshot)
{
	(void)context;
	return process_inventory_scan(service_name, snapshot);
}

static enum process_presence
service_lifecycle_validate(void *context, const char *service_name,
			   const struct process_identity *identity)
{
	(void)context;
	return process_identity_validate(service_name, identity);
}

static int
service_lifecycle_send_signal(void *context,
			      const struct process_identity *identity,
			      int signal_number)
{
	(void)context;
	if (!identity || identity->pid <= 0 ||
	    (signal_number != SIGTERM && signal_number != SIGKILL &&
	     !service_lifecycle_notification_allowed(signal_number))) {
		errno = EINVAL;
		return -1;
	}
	/* Let the lifecycle engine confirm ESRCH against the captured generation. */
	return kill(identity->pid, signal_number);
}

static int
service_lifecycle_sleep(void *context, unsigned int seconds)
{
	(void)context;
	return service_wait_seconds(seconds);
}

static enum process_presence
service_lifecycle_read_pidfile(void *context, const char *path,
			       const char *process_name,
			       struct process_identity *identity)
{
	const char *expected_argv2 = (const char *)context;

	if (expected_argv2)
		return process_pidfile_read_identity_argv2(
			path, process_name, expected_argv2, identity);
	return process_pidfile_read_identity(path, process_name, identity);
}

int
signal_services_by_identity(char *svc_name[], int signal_number)
{
	static const struct service_lifecycle_ops ops = {
		service_lifecycle_scan,
		service_lifecycle_validate,
		service_lifecycle_send_signal,
		service_lifecycle_sleep,
		service_lifecycle_read_pidfile
	};
	enum service_lifecycle_result result;
	int saved_errno;
	int i;

	errno = 0;
	result = service_lifecycle_notify(svc_name, signal_number, &ops, NULL);
	saved_errno = service_lifecycle_result_errno(result, errno);
	if (result != SERVICE_LIFECYCLE_STOPPED) {
		for (i = 0; svc_name && svc_name[i] && *svc_name[i]; i++)
			logmessage(LOGNAME,
				   "identity-bound notification %d for %s incomplete (status=%d, errno=%d)",
				   signal_number, svc_name[i], result, saved_errno);
	}
	errno = saved_errno;
	return result;
}

int
signal_services_with_pidfiles(const char *pidfile_paths[],
			      const char *pidfile_process_name, int signal_number)
{
	static const struct service_lifecycle_ops ops = {
		service_lifecycle_scan,
		service_lifecycle_validate,
		service_lifecycle_send_signal,
		service_lifecycle_sleep,
		service_lifecycle_read_pidfile
	};
	struct service_lifecycle_target *targets;
	size_t count = 0, i;
	enum service_lifecycle_result result;
	int saved_errno;

	if (!pidfile_paths || !pidfile_process_name || !*pidfile_process_name ||
	    !service_lifecycle_notification_allowed(signal_number)) {
		errno = EINVAL;
		return SERVICE_LIFECYCLE_FAILED;
	}
	while (pidfile_paths[count])
		count++;
	if (count == 0) {
		errno = 0;
		return SERVICE_LIFECYCLE_STOPPED;
	}
	if (count > (size_t)-1 / sizeof(*targets)) {
		errno = EOVERFLOW;
		return SERVICE_LIFECYCLE_FAILED;
	}
	targets = (struct service_lifecycle_target *)calloc(count, sizeof(*targets));
	if (!targets) {
		errno = ENOMEM;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}
	for (i = 0; i < count; i++) {
		if (!pidfile_paths[i][0]) {
			service_lifecycle_release_targets(targets, count);
			errno = EINVAL;
			return SERVICE_LIFECYCLE_FAILED;
		}
		targets[i].name = pidfile_process_name;
		targets[i].pidfile = pidfile_paths[i];
	}

	errno = 0;
	result = service_lifecycle_notify_targets(targets, count, &ops, NULL,
						  signal_number);
	saved_errno = service_lifecycle_result_errno(result, errno);
	if (result != SERVICE_LIFECYCLE_STOPPED) {
		for (i = 0; i < count; i++)
			logmessage(LOGNAME,
				   "identity-bound PID-file notification %d for %s (%s) incomplete (status=%d, errno=%d)",
				   signal_number, pidfile_process_name, pidfile_paths[i],
				   result, saved_errno);
	}
	service_lifecycle_release_targets(targets, count);
	errno = saved_errno;
	return result;
}


int
signal_services_with_pidfiles_argv2(const char *pidfile_paths[],
				     const char *pidfile_process_name,
				     const char *expected_argv2,
				     int signal_number)
{
	static const struct service_lifecycle_ops ops = {
		service_lifecycle_scan,
		service_lifecycle_validate,
		service_lifecycle_send_signal,
		service_lifecycle_sleep,
		service_lifecycle_read_pidfile
	};
	struct service_lifecycle_target *targets;
	size_t count = 0, i;
	enum service_lifecycle_result result;
	int saved_errno;

	if (!pidfile_paths || !pidfile_process_name || !*pidfile_process_name ||
	    !expected_argv2 || !*expected_argv2 ||
	    !service_lifecycle_notification_allowed(signal_number)) {
		errno = EINVAL;
		return SERVICE_LIFECYCLE_FAILED;
	}
	while (pidfile_paths[count])
		count++;
	if (count == 0) {
		errno = 0;
		return SERVICE_LIFECYCLE_STOPPED;
	}
	if (count > (size_t)-1 / sizeof(*targets)) {
		errno = EOVERFLOW;
		return SERVICE_LIFECYCLE_FAILED;
	}
	targets = (struct service_lifecycle_target *)calloc(count, sizeof(*targets));
	if (!targets) {
		errno = ENOMEM;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}
	for (i = 0; i < count; i++) {
		if (!pidfile_paths[i][0]) {
			service_lifecycle_release_targets(targets, count);
			errno = EINVAL;
			return SERVICE_LIFECYCLE_FAILED;
		}
		targets[i].name = pidfile_process_name;
		targets[i].pidfile = pidfile_paths[i];
	}

	errno = 0;
	result = service_lifecycle_notify_targets(
		targets, count, &ops, (void *)expected_argv2, signal_number);
	saved_errno = service_lifecycle_result_errno(result, errno);
	if (result != SERVICE_LIFECYCLE_STOPPED) {
		for (i = 0; i < count; i++)
			logmessage(LOGNAME,
				   "identity-bound PID-file notification %d for %s (%s, argv[2]=%s) incomplete (status=%d, errno=%d)",
				   signal_number, pidfile_process_name, pidfile_paths[i],
				   expected_argv2, result, saved_errno);
	}
	service_lifecycle_release_targets(targets, count);
	errno = saved_errno;
	return result;
}

int
kill_services(char* svc_name[], int wtimeout, int forcekill)
{
	static const struct service_lifecycle_ops ops = {
		service_lifecycle_scan,
		service_lifecycle_validate,
		service_lifecycle_send_signal,
		service_lifecycle_sleep,
		service_lifecycle_read_pidfile
	};
	int i, result, saved_errno;

	errno = 0;
	result = service_lifecycle_stop(svc_name, wtimeout, forcekill, &ops, NULL);
	saved_errno = service_lifecycle_result_errno(result, errno);
	if (result != SERVICE_LIFECYCLE_STOPPED) {
		for (i = 0; svc_name && svc_name[i] && *svc_name[i]; i++) {
			struct process_snapshot snapshot;
			enum process_presence state;

			state = process_inventory_scan(svc_name[i], &snapshot);
			if (state == PROCESS_PRESENCE_UNKNOWN)
				logmessage(LOGNAME, "service inventory unknown: %s (errno %d)",
					   svc_name[i], snapshot.error);
			else if (state == PROCESS_PRESENCE_RUNNING)
				logmessage(LOGNAME, "service stop incomplete: %s has %lu process(es)",
					   svc_name[i], (unsigned long)snapshot.count);
			process_snapshot_release(&snapshot);
		}
	}
	errno = saved_errno;
	return result;
}

int
kill_services_with_pidfiles(char *svc_name[], const char *pidfile_paths[],
			    const char *pidfile_process_name, int pidfile_force_only,
			    int wtimeout, int forcekill)
{
	static const struct service_lifecycle_ops ops = {
		service_lifecycle_scan,
		service_lifecycle_validate,
		service_lifecycle_send_signal,
		service_lifecycle_sleep,
		service_lifecycle_read_pidfile
	};
	struct service_lifecycle_target *targets;
	size_t service_count = 0, pidfile_count = 0, count, i;
	enum service_lifecycle_result result;
	int saved_errno;

	if (!svc_name && !pidfile_paths) {
		errno = EINVAL;
		return SERVICE_LIFECYCLE_FAILED;
	}
	while (svc_name && svc_name[service_count] && *svc_name[service_count])
		service_count++;
	while (pidfile_paths && pidfile_paths[pidfile_count])
		pidfile_count++;
	if (pidfile_count && (!pidfile_process_name || !*pidfile_process_name)) {
		errno = EINVAL;
		return SERVICE_LIFECYCLE_FAILED;
	}
	if (service_count > (size_t)-1 - pidfile_count) {
		errno = EOVERFLOW;
		return SERVICE_LIFECYCLE_FAILED;
	}
	count = service_count + pidfile_count;
	if (count == 0) {
		errno = 0;
		return SERVICE_LIFECYCLE_STOPPED;
	}
	if (count > (size_t)-1 / sizeof(*targets)) {
		errno = EOVERFLOW;
		return SERVICE_LIFECYCLE_FAILED;
	}
	targets = (struct service_lifecycle_target *)calloc(count, sizeof(*targets));
	if (!targets) {
		errno = ENOMEM;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}
	for (i = 0; i < service_count; i++)
		targets[i].name = svc_name[i];
	for (i = 0; i < pidfile_count; i++) {
		targets[service_count + i].name = pidfile_process_name;
		targets[service_count + i].pidfile = pidfile_paths[i];
		targets[service_count + i].force_only = pidfile_force_only;
		if (!pidfile_paths[i] || !*pidfile_paths[i]) {
			service_lifecycle_release_targets(targets, count);
			errno = EINVAL;
			return SERVICE_LIFECYCLE_FAILED;
		}
	}
	errno = 0;
	result = service_lifecycle_stop_targets(targets, count, &ops, NULL,
						wtimeout, forcekill);
	saved_errno = service_lifecycle_result_errno(result, errno);
	if (result != SERVICE_LIFECYCLE_STOPPED)
		logmessage(LOGNAME, "service/PID-file stop transaction incomplete (status=%d)", result);
	service_lifecycle_release_targets(targets, count);
	errno = saved_errno;
	return result;
}

static int
create_file_open_adapter(const char *path, int flags, mode_t mode)
{
	return open(path, flags, mode);
}

static int
create_file_close_adapter(int fd)
{
	return close(fd);
}


int
kill_services_with_pidfiles_argv2(char *svc_name[],
				   const char *pidfile_paths[],
				   const char *pidfile_process_name,
				   const char *expected_argv2,
				   int pidfile_force_only, int wtimeout,
				   int forcekill)
{
	static const struct service_lifecycle_ops ops = {
		service_lifecycle_scan,
		service_lifecycle_validate,
		service_lifecycle_send_signal,
		service_lifecycle_sleep,
		service_lifecycle_read_pidfile
	};
	struct service_lifecycle_target *targets;
	size_t service_count = 0, pidfile_count = 0, count, i;
	enum service_lifecycle_result result;
	int saved_errno;

	if ((!svc_name && !pidfile_paths) ||
	    !expected_argv2 || !*expected_argv2) {
		errno = EINVAL;
		return SERVICE_LIFECYCLE_FAILED;
	}
	while (svc_name && svc_name[service_count] && *svc_name[service_count])
		service_count++;
	while (pidfile_paths && pidfile_paths[pidfile_count])
		pidfile_count++;
	if (pidfile_count && (!pidfile_process_name || !*pidfile_process_name)) {
		errno = EINVAL;
		return SERVICE_LIFECYCLE_FAILED;
	}
	if (service_count > (size_t)-1 - pidfile_count) {
		errno = EOVERFLOW;
		return SERVICE_LIFECYCLE_FAILED;
	}
	count = service_count + pidfile_count;
	if (count == 0) {
		errno = 0;
		return SERVICE_LIFECYCLE_STOPPED;
	}
	if (count > (size_t)-1 / sizeof(*targets)) {
		errno = EOVERFLOW;
		return SERVICE_LIFECYCLE_FAILED;
	}
	targets = (struct service_lifecycle_target *)calloc(count, sizeof(*targets));
	if (!targets) {
		errno = ENOMEM;
		return SERVICE_LIFECYCLE_UNKNOWN;
	}
	for (i = 0; i < service_count; i++)
		targets[i].name = svc_name[i];
	for (i = 0; i < pidfile_count; i++) {
		if (!pidfile_paths[i] || !*pidfile_paths[i]) {
			service_lifecycle_release_targets(targets, count);
			errno = EINVAL;
			return SERVICE_LIFECYCLE_FAILED;
		}
		targets[service_count + i].name = pidfile_process_name;
		targets[service_count + i].pidfile = pidfile_paths[i];
		targets[service_count + i].force_only = pidfile_force_only;
	}
	errno = 0;
	result = service_lifecycle_stop_targets(
		targets, count, &ops, (void *)expected_argv2, wtimeout, forcekill);
	saved_errno = service_lifecycle_result_errno(result, errno);
	if (result != SERVICE_LIFECYCLE_STOPPED)
		logmessage(LOGNAME,
			   "interface-scoped service/PID-file stop transaction incomplete (argv[2]=%s, status=%d)",
			   expected_argv2, result);
	service_lifecycle_release_targets(targets, count);
	errno = saved_errno;
	return result;
}

int
create_file(const char *fn)
{
	return create_file_with_ops(fn, create_file_open_adapter,
				    create_file_close_adapter);
}

int
check_if_dir_exist_status(const char *dirpath, int *exists)
{
	struct stat stat_buf;
	int stat_result, saved_errno, status;

	if (!dirpath || !exists) {
		errno = EINVAL;
		return EINVAL;
	}
	errno = 0;
	stat_result = stat(dirpath, &stat_buf);
	saved_errno = errno;
	status = rc_directory_presence_status(
		stat_result, saved_errno,
		stat_result == 0 && S_ISDIR(stat_buf.st_mode), exists);
	if (status != 0)
		errno = status;
	return status;
}

int
check_if_dir_exist(const char *dirpath)
{
	int exists = 0;

	return check_if_dir_exist_status(dirpath, &exists) == 0 ? exists : 0;
}

int
check_if_file_exist(const char *filepath)
{
	struct stat stat_buf;

	if (!stat(filepath, &stat_buf))
		return S_ISREG(stat_buf.st_mode);
	else
		return 0;
}

int
check_if_file_exist_status(const char *filepath, int *exists)
{
	struct stat stat_buf;
	int stat_result, saved_errno, status;

	if (!filepath || !exists) {
		errno = EINVAL;
		return EINVAL;
	}
	errno = 0;
	stat_result = stat(filepath, &stat_buf);
	saved_errno = errno;
	status = rc_regular_file_presence_status(
		stat_result, saved_errno,
		stat_result == 0 && S_ISREG(stat_buf.st_mode), exists);
	if (status != 0)
		errno = status;
	return status;
}

int
check_if_dev_exist_status(const char *devpath, int *exists)
{
	struct stat stat_buf;
	int stat_result, saved_errno, status;

	if (!devpath || !exists) {
		errno = EINVAL;
		return EINVAL;
	}
	errno = 0;
	stat_result = stat(devpath, &stat_buf);
	saved_errno = errno;
	status = rc_device_node_presence_status(
		stat_result, saved_errno,
		stat_result == 0 &&
		(S_ISCHR(stat_buf.st_mode) || S_ISBLK(stat_buf.st_mode)), exists);
	if (status != 0)
		errno = status;
	return status;
}

int
check_if_dev_exist(const char *devpath)
{
	int exists = 0;

	return check_if_dev_exist_status(devpath, &exists) == 0 ? exists : 0;
}

static int
mkdir_component_if_missing(const char *path, mode_t mode, int *created)
{
	struct stat st;

	if (created)
		*created = 0;
	if (mkdir(path, mode) == 0) {
		if (created)
			*created = 1;
		return 0;
	}
	if (errno != EEXIST)
		return -1;
	if (stat(path, &st) < 0)
		return -1;
	if (!S_ISDIR(st.st_mode)) {
		errno = ENOTDIR;
		return -1;
	}
	return 0;
}

int
mkdir_if_none(const char *dirpath, const char *mode)
{
	char *path, *p, *end;
	struct stat st;
	unsigned long parsed_mode;
	size_t len;
	int ret = 0, created;

	if (!dirpath || !*dirpath || !mode || !*mode)
		return 0;

	errno = 0;
	parsed_mode = strtoul(mode, &end, 8);
	if (errno == ERANGE || end == mode || *end || parsed_mode > 07777)
		return 0;

	path = strdup(dirpath);
	if (!path)
		return 0;

	len = strlen(path);
	while (len > 1 && path[len - 1] == '/')
		path[--len] = '\0';

	if (stat(path, &st) == 0) {
		free(path);
		return 0;
	}
	if (errno != ENOENT) {
		free(path);
		return 0;
	}

	if (len == 1 && path[0] == '/') {
		free(path);
		return 0;
	}

	for (p = path + (path[0] == '/' ? 1 : 0); *p; p++) {
		if (*p == '/') {
			*p = '\0';
			if (*path && mkdir_component_if_missing(path, 0777, NULL) < 0)
				goto out;
			*p = '/';
		}
	}

	if (mkdir_component_if_missing(path, (mode_t)parsed_mode, &created) == 0)
		ret = created;

out:
	free(path);
	return ret;
}

int
rename_if_dir_exist(const char *dir, const char *subdir)
{
	DIR *dirp;
	struct dirent *direntp;
	char oldpath[257], newpath[257];
	int old_len, new_len, renamed;

	if (!dir || !subdir)
		return 0;

	dirp = opendir(dir);
	if (!dirp)
		return 0;

	while ((direntp = readdir(dirp))) {
		if (!strcasecmp(direntp->d_name, subdir) && strcmp(direntp->d_name, subdir)) {
			old_len = snprintf(oldpath, sizeof(oldpath), "%s/%s", dir, direntp->d_name);
			new_len = snprintf(newpath, sizeof(newpath), "%s/%s", dir, subdir);
			renamed = 0;
			if (old_len >= 0 && old_len < (int)sizeof(oldpath) &&
			    new_len >= 0 && new_len < (int)sizeof(newpath))
				renamed = (rename(oldpath, newpath) == 0);
			closedir(dirp);
			return renamed;
		}
	}

	closedir(dirp);
	return 0;
}

char *
if_dircase_exist(const char *dir, const char *subdir)
{
	DIR *dirp;
	struct dirent *direntp;
	char oldpath[257];
	int path_len;
	char *result;

	if (!dir || !subdir)
		return NULL;

	dirp = opendir(dir);
	if (!dirp)
		return NULL;

	while ((direntp = readdir(dirp))) {
		if (!strcasecmp(direntp->d_name, subdir) && strcmp(direntp->d_name, subdir)) {
			path_len = snprintf(oldpath, sizeof(oldpath), "%s/%s", dir, direntp->d_name);
			if (path_len < 0 || path_len >= (int)sizeof(oldpath)) {
				closedir(dirp);
				return NULL;
			}
			result = strdup(oldpath);
			closedir(dirp);
			return result;
		}
	}

	closedir(dirp);
	return NULL;
}

unsigned long
file_size(const char *filepath)
{
	struct stat stat_buf;

	if (!stat(filepath, &stat_buf) && S_ISREG(stat_buf.st_mode))
		return ((unsigned long) stat_buf.st_size);

	return 0;
}

// 1: add, 0: remove.
int
get_hotplug_action(const char *action)
{
	return hotplug_action_parse(action);
}
