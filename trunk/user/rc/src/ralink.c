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
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <net/if_arp.h>
#include <sys/signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <dirent.h>

#include <ralink_priv.h>
#include <iwlib.h>
#include <flash_mtd.h>

#include "rc.h"
#include "ralink_config_file.h"
#include "ralink_config_mode_policy.h"
#include "ralink_country_region_policy.h"
#include "wireless_ioctl_policy.h"
#include "wireless_radio_policy.h"
#include "eeprom_mtd_read_policy.h"

#define MAX_FRW 64

static const struct regspec_t {
	const char *regspec;
	unsigned char cc_2g;
	unsigned char cc_5g;
} asus_regspec_table[] = {
	{ "CE",   1,  1 }, // 0
	{ "AU",   1,  0 }, // 1
	{ "SG",   1,  0 }, // 2
	{ "CN",   1,  4 }, // 3
	{ "JP",   1,  9 }, // 4
	{ "FCC",  0,  0 }, // 5
	{ "NCC",  0,  3 }, // 6
	{ "NCC2", 0,  3 }, // 7
};

static const ralink_country_region_entry_t ralink_cc_table[] = {
	{ "AE",  1,  0,  0 },
	{ "AL",  1,  0,  0 },
	{ "AR",  1,  3,  0 },
	{ "AT",  1,  1,  0 },
	{ "AM",  1,  2,  0 },
	{ "AU",  1,  0,  1 }, // AU
	{ "AZ",  1,  2,  0 },
	{ "BE",  1,  1,  0 },
	{ "BH",  1,  0,  0 },
	{ "BY",  1,  0,  0 },
	{ "BO",  1,  4,  0 },
	{ "BR",  1,  1,  0 },
	{ "BN",  1,  4,  0 },
	{ "BG",  1,  1,  0 },
	{ "BZ",  1,  4,  0 },
	{ "CA",  0,  0,  5 }, // FCC
	{ "CH",  1,  1,  0 },
	{ "CL",  1,  0,  0 },
	{ "CN",  1,  0,  3 }, // CN
	{ "CO",  0,  0,  0 },
	{ "CR",  1,  0,  0 },
	{ "CY",  1,  1,  0 },
	{ "CZ",  1,  2,  0 },
	{ "DE",  1,  1,  0 },
	{ "DK",  1,  1,  0 },
	{ "DO",  0,  0,  0 },
	{ "DZ",  1,  0,  0 },
	{ "EC",  1,  0,  0 },
	{ "EG",  1,  2,  0 },
	{ "EE",  1,  1,  0 },
	{ "ES",  1,  1,  0 },
	{ "FI",  1,  1,  0 },
	{ "FR",  1,  2,  0 },
	{ "GE",  1,  2,  0 },
	{ "GB",  1,  1,  0 },
	{ "GR",  1,  1,  0 },
	{ "GT",  0,  0,  0 },
	{ "HN",  1,  0,  0 },
	{ "HK",  1,  0,  0 },
	{ "HU",  1,  1,  0 },
	{ "HR",  1,  2,  0 },
	{ "IS",  1,  1,  0 },
	{ "IN",  1,  0,  0 },
	{ "ID",  1,  4,  0 },
	{ "IR",  1,  4,  0 },
	{ "IE",  1,  1,  0 },
	{ "IL",  1,  0,  0 },
	{ "IT",  1,  1,  0 },
	{ "JP",  1,  9,  4 }, // JP
	{ "JO",  1,  0,  0 },
	{ "KP",  1,  5,  0 },
	{ "KR",  1,  5,  0 },
	{ "KW",  1,  0,  0 },
	{ "KZ",  1,  0,  0 },
	{ "LB",  1,  0,  0 },
	{ "LI",  1,  1,  0 },
	{ "LT",  1,  1,  0 },
	{ "LU",  1,  1,  0 },
	{ "LV",  1,  1,  0 },
	{ "MA",  1,  0,  0 },
	{ "MC",  1,  2,  0 },
	{ "MO",  1,  0,  0 },
	{ "MK",  1,  0,  0 },
	{ "MX",  0,  0,  0 },
	{ "MY",  1,  0,  0 },
	{ "NL",  1,  1,  0 },
	{ "NO",  0,  0,  0 },
	{ "NZ",  1,  0,  0 },
	{ "OM",  1,  0,  0 },
	{ "PA",  0,  0,  0 },
	{ "PE",  1,  4,  0 },
	{ "PH",  1,  4,  0 },
	{ "PL",  1,  1,  0 },
	{ "PK",  1,  0,  0 },
	{ "PT",  1,  1,  0 },
	{ "PR",  0,  0,  0 },
	{ "QA",  1,  0,  0 },
	{ "RO",  1,  0,  0 },
	{ "RU",  1,  0,  0 },
	{ "SA",  1,  0,  0 },
	{ "SG",  1,  0,  2 }, // SG
	{ "SK",  1,  1,  0 },
	{ "SI",  1,  1,  0 },
	{ "SV",  1,  0,  0 },
	{ "SE",  1,  1,  0 },
	{ "SY",  1,  0,  0 },
	{ "TH",  1,  0,  0 },
	{ "TN",  1,  2,  0 },
	{ "TR",  1,  2,  0 },
	{ "TT",  1,  2,  0 },
	{ "TW",  0,  3,  6 }, // NCC
	{ "UA",  1,  0,  0 },
	{ "US",  0,  0,  5 }, // FCC
	{ "UY",  1,  5,  0 },
	{ "UZ",  0,  1,  0 },
	{ "VE",  1,  5,  0 },
	{ "VN",  1,  0,  0 },
	{ "YE",  1,  0,  0 },
	{ "ZA",  1,  1,  0 },
	{ "ZW",  1,  0,  0 },

	/* debug code */
	{ "DB",  5,  7,  0 }
};

inline int
get_wired_mac_is_single(void)
{
#if defined (BOARD_N14U) || defined (BOARD_N11P) || defined (BOARD_MZ_R13) || defined (BOARD_MZ_R13P) || defined (BOARD_CR660x) || defined (BOARD_Q20) || defined (BOARD_RM2100) || defined (BOARD_RE_CP_02) || defined (BOARD_360_T6M)
	return 1;
#else
	return 0;
#endif
}

inline int
get_wired_mac_e2p_offset(int is_wan)
{
#if defined (BOARD_N14U) || defined (BOARD_N11P)
	return 0x018E;
#elif defined (BOARD_MZ_R13) || defined (BOARD_MZ_R13P) || defined (BOARD_MIR3G)
	return 0xe000;
#elif defined (BOARD_RM2100) || defined (BOARD_NEWIFI) 
	return 0xe006;	
#elif defined (BOARD_CR660x) || defined (BOARD_Q20) || defined (BOARD_RE_CP_02) || defined (BOARD_360_T6M)
	return 0x3FFFA;
#else
	return (is_wan) ? OFFSET_MAC_GMAC2 : OFFSET_MAC_GMAC0;
#endif
}

int
get_wired_mac(int is_wan)
{
	char macaddr[18] = {0};
	unsigned char buffer[ETHER_ADDR_LEN] = {0};
	int i_offset;

	i_offset = get_wired_mac_e2p_offset(is_wan);
	if (!eeprom_mtd_read_complete(flash_mtd_read(MTD_PART_NAME_FACTORY, i_offset, buffer, ETHER_ADDR_LEN))) {
		puts("Unable to read MAC from EEPROM!");
		return -1;
	}
	if (!eeprom_factory_mac_valid(buffer)) {
		puts("Invalid MAC in EEPROM!");
		return -1;
	}

	if (is_wan && get_wired_mac_is_single())
		buffer[5] |= 0x03;	// last 2 bits reserved for MBSSID, use 0x03 for WAN (ra1: 0x01, apcli0: 0x02)

	ether_etoa(buffer, macaddr);

	printf("%s EEPROM MAC address: %s\n", (is_wan) ? "WAN" : "LAN", macaddr);

	return 0;
}

int
set_wired_mac(int is_wan, const char *mac)
{
	unsigned char ea[ETHER_ADDR_LEN] = {0};
	int i_offset, write_status, verify_status, status;

	if (is_wan && get_wired_mac_is_single()) {
		printf("This device has only single wired MAC-address!\n");
		return EINVAL;
	}

	if (!mac || !ether_atoe(mac, ea) || !eeprom_factory_mac_valid(ea)) {
		printf("MAC [%s] is not a valid unicast MAC address!\n",
		       mac ? mac : "(null)");
		return EINVAL;
	}

	i_offset = get_wired_mac_e2p_offset(is_wan);
	write_status = flash_mtd_write(MTD_PART_NAME_FACTORY, i_offset, ea, ETHER_ADDR_LEN);
	if (!eeprom_mtd_write_complete(write_status)) {
		puts("Write MAC to EEPROM FAILED!");
		return eeprom_mtd_write_verify_status(write_status, 0);
	}

	verify_status = get_wired_mac(is_wan);
	status = eeprom_mtd_write_verify_status(write_status, verify_status);
	if (status != 0) {
		puts("Verify MAC from EEPROM FAILED!");
		return status;
	}

	puts("\nPlease reboot router!");
	return 0;
}

inline int
get_wireless_mac_e2p_offset(int is_5ghz)
{
#if BOARD_5G_IN_SOC
	return (is_5ghz) ? OFFSET_MAC_ADDR_WSOC : OFFSET_MAC_ADDR_INIC;
#else
#if BOARD_HAS_5G_RADIO
	return (is_5ghz) ? OFFSET_MAC_ADDR_INIC : OFFSET_MAC_ADDR_WSOC;
#else
	return OFFSET_MAC_ADDR_WSOC;
#endif
#endif
}

int
get_wireless_mac(int is_5ghz)
{
	char macaddr[18] = {0};
	unsigned char buffer[ETHER_ADDR_LEN] = {0};
	int i_offset;

	i_offset = get_wireless_mac_e2p_offset(is_5ghz);
	if (!eeprom_mtd_read_complete(flash_mtd_read(MTD_PART_NAME_FACTORY, i_offset, buffer, ETHER_ADDR_LEN))) {
		puts("Unable to read MAC from EEPROM!");
		return -1;
	}
	if (!eeprom_factory_mac_valid(buffer)) {
		puts("Invalid MAC in EEPROM!");
		return -1;
	}

	ether_etoa(buffer, macaddr);
#if BOARD_HAS_5G_RADIO
	printf("%s EEPROM MAC address: %s\n", (is_5ghz) ? "5GHz" : "2.4GHz", macaddr);
#else
	printf("%s EEPROM MAC address: %s\n", "2.4GHz", macaddr);
#endif

	return 0;
}

int
set_wireless_mac(int is_5ghz, const char *mac)
{
	unsigned char ea[ETHER_ADDR_LEN] = {0};
	int i_offset, write_status, verify_status, status;

	if (!mac || !ether_atoe(mac, ea) || !eeprom_factory_mac_valid(ea)) {
		printf("MAC [%s] is not a valid unicast MAC address!\n",
		       mac ? mac : "(null)");
		return EINVAL;
	}

	i_offset = get_wireless_mac_e2p_offset(is_5ghz);
	write_status = flash_mtd_write(MTD_PART_NAME_FACTORY, i_offset, ea, ETHER_ADDR_LEN);
	if (!eeprom_mtd_write_complete(write_status)) {
		puts("Write MAC to EEPROM FAILED!");
		return eeprom_mtd_write_verify_status(write_status, 0);
	}

	verify_status = get_wireless_mac(is_5ghz);
	status = eeprom_mtd_write_verify_status(write_status, verify_status);
	if (status != 0) {
		puts("Verify MAC from EEPROM FAILED!");
		return status;
	}

	puts("\nPlease reboot router!");
	return 0;
}

int
get_wireless_cc(void)
{
	unsigned char CC[4] = {0};

	if (!eeprom_mtd_read_complete(flash_mtd_read(MTD_PART_NAME_FACTORY, OFFSET_COUNTRY_CODE, CC, 2))) {
		puts("Unable to read Country Code from EEPROM!");
		return -1;
	}

	if (CC[0] == 0xff && CC[1] == 0xff)	// 0xffff is default
		printf("EEPROM CC: %s\n", "Undefined");
	else if (eeprom_factory_country_code_valid((const char *)CC))
		printf("EEPROM CC: %s\n", (char *)CC);
	else {
		puts("Invalid country code in EEPROM!");
		return -1;
	}

	return 0;
}

int
set_wireless_cc(const char *cc)
{
	int i, cc_valid, write_status, verify_status, status;
	unsigned char CC[4];

	if (!cc) {
		puts("Invalid input Country Code!");
		return EINVAL;
	}

	cc_valid = 0;
	for (i = 0; i < ARRAY_SIZE(ralink_cc_table); i++) {
		if (strcasecmp(ralink_cc_table[i].cc, cc) == 0) {
			cc_valid = 1;
			break;
		}
	}

	if (!cc_valid) {
		puts("Invalid input Country Code!");
		return EINVAL;
	}

	memset(&CC[0], toupper(cc[0]), 1);
	memset(&CC[1], toupper(cc[1]), 1);

	write_status = flash_mtd_write(MTD_PART_NAME_FACTORY, OFFSET_COUNTRY_CODE, CC, 2);
	if (!eeprom_mtd_write_complete(write_status)) {
		puts("Write Country Code to EEPROM FAILED!");
		return eeprom_mtd_write_verify_status(write_status, 0);
	}

	verify_status = get_wireless_cc();
	status = eeprom_mtd_write_verify_status(write_status, verify_status);
	if (status != 0) {
		puts("Verify Country Code from EEPROM FAILED!");
		return status;
	}

	return 0;
}

int
atoh(const char *a, unsigned char *e)
{
	char *c = (char *) a;
	int i = 0;

	memset(e, 0, MAX_FRW);
	for (;;) {
		e[i++] = (unsigned char) strtoul(c, &c, 16);
		if (!*c++ || i == MAX_FRW)
			break;
	}
	return i;
}

char*
htoa(const unsigned char *e, char *a, int len)
{
	char *c = a;
	int i;

	for (i = 0; i < len; i++) {
		if (i)
			*c++ = ':';
		c += sprintf(c, "%02X", e[i] & 0xff);
	}
	return a;
}

int
pincheck(const char *a)
{
	unsigned char *c = (char *) a;
	int i = 0;

	for (;;) {
		if (*c>0x39 || *c<0x30)
			break;
		else
			i++;
		if (!*c++ || i == 8)
			break;
	}
	return (i == 8);
}

int
pinvalidate(const char *pin_string)
{
	unsigned long PIN = strtoul(pin_string, NULL, 10);
	unsigned long int accum = 0;
	unsigned int len = strlen(pin_string);

	if (len != 4 && len != 8)
		return  -1;

	if (len == 8) {
		accum += 3 * ((PIN / 10000000) % 10);
		accum += 1 * ((PIN / 1000000) % 10);
		accum += 3 * ((PIN / 100000) % 10);
		accum += 1 * ((PIN / 10000) % 10);
		accum += 3 * ((PIN / 1000) % 10);
		accum += 1 * ((PIN / 100) % 10);
		accum += 3 * ((PIN / 10) % 10);
		accum += 1 * ((PIN / 1) % 10);

		if (0 == (accum % 10))
			return 0;
	}
	else if (len == 4)
		return 0;

	return -1;
}

int
setPIN(const char *pin)
{
	char PIN[9];

	if (!pin || !pincheck(pin) || pinvalidate(pin) != 0)
		return EINVAL;

	if (!eeprom_mtd_write_complete(
		    flash_mtd_write(MTD_PART_NAME_FACTORY, OFFSET_PIN_CODE,
				    (unsigned char *)pin, 8))) {
		puts("Write PIN to EEPROM FAILED!");
		return -1;
	}

	memset(PIN, 0, sizeof(PIN));
	memcpy(PIN, pin, 8);
	puts(PIN);
	return 0;
}

int
getBootVer(void)
{
	unsigned char bootv[5] = {0};

	if (!eeprom_mtd_read_complete(
		    flash_mtd_read(MTD_PART_NAME_FACTORY, OFFSET_BOOT_VER, bootv, 4))) {
		puts("Unable to read boot version from EEPROM!");
		return -1;
	}
	puts(bootv);

	return 0;
}

int
getPIN(void)
{
	unsigned char PIN[9] = {0};

	if (!eeprom_mtd_read_complete(
		    flash_mtd_read(MTD_PART_NAME_FACTORY, OFFSET_PIN_CODE, PIN, 8))) {
		puts("Unable to read WPS PIN from EEPROM!");
		return -1;
	}
	if (PIN[0] != 0xff) {
		if (!eeprom_factory_wps_pin_valid((const char *)PIN)) {
			puts("Invalid WPS PIN in EEPROM!");
			return -1;
		}
		puts(PIN);
	}
	return 0;
}

int
check_regspec_code(const char *spec)
{
	int i;

	if (!spec || !*spec)
		return 0;

	for (i = 0; i < ARRAY_SIZE(asus_regspec_table); i++) {
		if (strcasecmp(asus_regspec_table[i].regspec, spec) == 0)
			return 1;
	}

	return 0;
}

static const char *
get_country_regspec(const char *cc)
{
	int i, idx;

	if (!cc)
		return asus_regspec_table[0].regspec;

	for (i = 0; i < ARRAY_SIZE(ralink_cc_table); i++) {
		if (strcasecmp(ralink_cc_table[i].cc, cc) == 0) {
			idx = (int)ralink_cc_table[i].regspec_idx;
			if (idx >= ARRAY_SIZE(asus_regspec_table))
				idx = 0;
			return asus_regspec_table[idx].regspec;
		}
	}

	/* use CE as fallback */
	return asus_regspec_table[0].regspec;
}

static int
get_country_region(const char *cc, int is_aband)
{
	return ralink_country_region_lookup(cc, is_aband,
					    ralink_cc_table,
					    ARRAY_SIZE(ralink_cc_table));
}

static int
sku_file_status(const char *path, int *exists)
{
	struct stat info;

	if (!path || !*path || !exists) {
		errno = EINVAL;
		return -1;
	}
	*exists = 0;
	if (stat(path, &info) == 0) {
		if (!S_ISREG(info.st_mode)) {
			errno = EINVAL;
			return -1;
		}
		*exists = 1;
		return 0;
	}
	if (errno == ENOENT)
		return 0;
	return -1;
}

static int
check_sku_file_exist(const char *prefix, const char *spec,
		     char *out_buff, size_t out_size, int *exists)
{
	int path_length;

	if (!prefix || !spec || !out_buff || out_size == 0 || !exists) {
		errno = EINVAL;
		return -1;
	}
	*exists = 0;
	if (!check_regspec_code(spec)) {
		out_buff[0] = '\0';
		return 0;
	}
	path_length = snprintf(out_buff, out_size,
			       "/etc_ro/Wireless/SingleSKU%s_%s.dat",
			       prefix, spec);
	if (path_length < 0 || path_length >= (int)out_size) {
		out_buff[0] = '\0';
		errno = ENAMETOOLONG;
		return -1;
	}
	return sku_file_status(out_buff, exists);
}

static int
symlink_sku_file(const char *sku_file, const char *prefix,
		 const char *cc, int region, int is_aband,
		 ralink_config_symlink_transaction_t *transaction)
{
	int i, sku_exist = 0;
	int path_length, status, read_result, read_errno;
	char sku_link[64];
	char *regspec = NULL;
	const char *cc_regspec;

	if (!sku_file || !*sku_file || !prefix || !transaction) {
		errno = EINVAL;
		goto failed;
	}
	path_length = snprintf(sku_link, sizeof(sku_link),
			       "%s/SingleSKU%s.dat", "/etc/storage/wlan",
			       prefix);
	if (path_length < 0 || path_length >= (int)sizeof(sku_link)) {
		errno = ENAMETOOLONG;
		goto failed;
	}
	status = sku_file_status(sku_link, &sku_exist);
	if (status != 0)
		goto failed;

	if (!sku_exist) {
		cc_regspec = get_country_regspec(cc);
		status = check_sku_file_exist(prefix, cc_regspec, sku_link,
					      sizeof(sku_link), &sku_exist);
		if (status != 0)
			goto failed;

		if (!sku_exist) {
			/* Missing override is optional; a failed read is not. */
			errno = 0;
			read_result = nvram_get_checked("regspec_code", &regspec);
			read_errno = errno;
			status = ralink_config_nvram_read_status(
				read_result, read_errno, regspec);
			if (status != 0) {
				errno = status;
				goto failed;
			}
			if (read_result == 1 && check_regspec_code(regspec)) {
				status = check_sku_file_exist(prefix, regspec, sku_link,
							      sizeof(sku_link),
							      &sku_exist);
				if (status != 0)
					goto failed;
			}
		}

		if (!sku_exist) {
			int region_regspec;

			for (i = 0; i < ARRAY_SIZE(asus_regspec_table); i++) {
				if (is_aband)
					region_regspec = (int)asus_regspec_table[i].cc_5g;
				else
					region_regspec = (int)asus_regspec_table[i].cc_2g;
				if (region_regspec == region) {
					status = check_sku_file_exist(
						prefix, asus_regspec_table[i].regspec,
						sku_link, sizeof(sku_link), &sku_exist);
					if (status != 0)
						goto failed;
					if (sku_exist)
						break;
				}
			}
		}

		if (!sku_exist) {
			status = check_sku_file_exist(
				prefix, asus_regspec_table[0].regspec,
				sku_link, sizeof(sku_link), &sku_exist);
			if (status != 0)
				goto failed;
		}
	}

	if (ralink_config_symlink_transaction_begin(sku_file, transaction) != 0)
		goto failed;
	status = ralink_config_symlink_transaction_publish(
		transaction, sku_exist ? sku_link : NULL);
	if (status != 0)
		goto failed;
	return 0;

failed:
	status = errno ? errno : EIO;
	if (transaction && transaction->active &&
	    ralink_config_symlink_transaction_rollback(transaction) != 0) {
		logmessage(LOGNAME,
			   "wireless SKU rollback failed for %s (status=%d)",
			   sku_file ? sku_file : "(null)", errno ? errno : EIO);
	}
	logmessage(LOGNAME,
		   "cannot select or publish wireless SKU link %s (status=%d)",
		   sku_file ? sku_file : "(null)", status);
	errno = status;
	return -1;
}


#define RALINK_AUTH_SELECTOR_SIZE 32
#define RALINK_WPA_PSK_SIZE (RALINK_CONFIG_WPA_PSK_MAX_LENGTH + 1U)
#define RALINK_WEP_KEY_SIZE (RALINK_CONFIG_WEP_KEY_MAX_LENGTH + 1U)
#define RALINK_SSID_SIZE (RALINK_CONFIG_SSID_MAX_LENGTH + 1U)

typedef struct {
	int gmode;
	int channel;
	int stream_tx;
	int stream_rx;
	int beacon_period;
	int dtim_period;
	int tx_preamble;
	int rts_threshold;
	int frag_threshold;
	int tx_burst;
	int pkt_aggregate;
	int bg_protection;
	int ht_bw;
	int wme;
	char wme_no_ack[RALINK_AUTH_SELECTOR_SIZE];
	int apsd_capable;
	int ht_rdg;
	int ht_opmode;
	int ht_mpdu_density;
	int ht_auto_ba;
	int ht_ba_win_size;
	int ht_stbc;
	int vht_stbc;
	int ht_ldpc;
	int vht_ldpc;
	int flag_greenap;
	int turbo_qam;
	int igmp_sn_enable;
	int mumimo;
	int band_steering;
	int txbf;
	int txbf_en;
	int txbf_enabled;
	int mcs_mode;
	int guest_mcs_mode;
	int mrate;
	int ht_extcha;
	int ht_amsdu;
	int ht_80211kv;
	int ht_80211r;
	int pmf_required;
	int pmf_sha256;
	char auth_mode[RALINK_AUTH_SELECTOR_SIZE];
	int wpa_mode;
	char guest_auth_mode[RALINK_AUTH_SELECTOR_SIZE];
	int guest_wpa_mode;
	int wep_x;
	char wep_keys[4][RALINK_WEP_KEY_SIZE];
	int wep_key_index;
	int wep_key_type;
	int update_wep_key_type;
	char crypto[RALINK_AUTH_SELECTOR_SIZE];
	char guest_crypto[RALINK_AUTH_SELECTOR_SIZE];
	char ssid[RALINK_SSID_SIZE];
	char guest_ssid[RALINK_SSID_SIZE];
	char radius_ipaddr[16];
	char radius_key[RALINK_WPA_PSK_SIZE];
	char own_ip_addr[16];
	int radius_port;
	char sta_ssid[RALINK_SSID_SIZE];
	char sta_auth_mode[RALINK_AUTH_SELECTOR_SIZE];
	char sta_crypto[RALINK_AUTH_SELECTOR_SIZE];
	char sta_wpa_psk[RALINK_WPA_PSK_SIZE];
	int sta_wpa_mode;
	int sta_auto;
	char wpa_psk[RALINK_WPA_PSK_SIZE];
	char guest_wpa_psk[RALINK_WPA_PSK_SIZE];
	char country_code_2g[RALINK_AUTH_SELECTOR_SIZE];
	char country_code_5g[RALINK_AUTH_SELECTOR_SIZE];
	char mac_mode[RALINK_AUTH_SELECTOR_SIZE];
	char mac_list[RALINK_CONFIG_ACL_LIST_SIZE];
	char wds_list[RALINK_CONFIG_ACL_LIST_SIZE];
	int wds_count;
	int mode_x;
	int wds_apply;
	char wps_pin[9];
	int ap_isolate;
	int guest_ap_isolate;
	int guest_lan_isolate;
	int closed;
	int guest_closed;
	int access_policy;
	int mac_count;
	int guest_macrule;
	int tx_power;
	int gtk_rekey;
} ralink_auth_config_snapshot_t;

/* Read one bounded selector from the same NVRAM generation. */
static int
ralink_config_snapshot_text(struct nvram_transaction *transaction,
			    const char *key, char *value, size_t value_size)
{
	char *source = NULL;
	size_t source_len;
	int read_result, read_errno, status;

	if (!transaction || !key || !value || value_size == 0)
		return EINVAL;
	value[0] = '\0';

	errno = 0;
	read_result = nvram_transaction_get(transaction, key, &source);
	read_errno = errno;
	status = ralink_config_nvram_read_status(
		read_result, read_errno, source);
	if (status != 0)
		return status;
	if (read_result == 0)
		return 0;

	source_len = strlen(source);
	if (source_len >= value_size)
		return ENAMETOOLONG;
	memcpy(value, source, source_len + 1);
	return 0;
}

static int
ralink_config_snapshot_int(struct nvram_transaction *transaction,
			   const char *key, int *value)
{
	char text[32];
	int status;

	if (!value)
		return EINVAL;
	*value = 0;
	status = ralink_config_snapshot_text(
		transaction, key, text, sizeof(text));
	if (status != 0 || text[0] == '\0')
		return status;
	return wireless_radio_nvram_int_status(1, 0, text, 0, value);
}

/* Missing GTK rekey values use the firmware default; read failures do not. */
static int
ralink_config_snapshot_int_default(struct nvram_transaction *transaction,
				   const char *key, int default_value,
				   int *value)
{
	char text[32];
	int status;

	if (!value)
		return EINVAL;
	*value = default_value;
	status = ralink_config_snapshot_text(
		transaction, key, text, sizeof(text));
	if (status != 0)
		return status;
	return wireless_radio_nvram_int_status(
		1, 0, text, default_value, value);
}

/*
 * Snapshot the selected WEP key and every key serialized into the driver
 * config. The legacy output path reread these values through nvram_safe_get(),
 * which made a backend failure indistinguishable from an empty credential.
 */
static int
ralink_config_snapshot_apcli_status(struct nvram_transaction *transaction,
				    int is_aband,
				    ralink_auth_config_snapshot_t *snapshot)
{
	int status;

	if (!transaction || !snapshot || (is_aband != 0 && is_aband != 1))
		return EINVAL;

	status = ralink_config_snapshot_text(
		transaction, is_aband ? "wl_sta_ssid" : "rt_sta_ssid",
		snapshot->sta_ssid, sizeof(snapshot->sta_ssid));
	if (status == 0)
		status = ralink_config_ssid_status(snapshot->sta_ssid);
	if (status == 0 && !snapshot->sta_ssid[0])
		return 0;
	if (status == 0)
		status = ralink_config_snapshot_text(
			transaction, is_aband ? "wl_sta_auth_mode" : "rt_sta_auth_mode",
			snapshot->sta_auth_mode, sizeof(snapshot->sta_auth_mode));
	if (status == 0)
		status = ralink_config_line_value_status(
			snapshot->sta_auth_mode, sizeof(snapshot->sta_auth_mode) - 1U);
	if (status == 0 &&
	    (!snapshot->sta_auth_mode[0] ||
	     strcmp(snapshot->sta_auth_mode, "open") == 0)) {
		/* WPA selectors and credentials are unused by an open AP-client. */
		snapshot->sta_wpa_mode = 2;
		return 0;
	}
	if (status == 0 && strcmp(snapshot->sta_auth_mode, "psk") != 0)
		status = EINVAL;
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			transaction, is_aband ? "wl_sta_wpa_mode" : "rt_sta_wpa_mode",
			2, &snapshot->sta_wpa_mode);
	if (status == 0)
		status = ralink_config_snapshot_text(
			transaction, is_aband ? "wl_sta_crypto" : "rt_sta_crypto",
			snapshot->sta_crypto, sizeof(snapshot->sta_crypto));
	if (status == 0)
		status = ralink_config_apcli_auth_selector_status(
			snapshot->sta_auth_mode, snapshot->sta_wpa_mode,
			snapshot->sta_crypto);
	if (status == 0)
		status = ralink_config_snapshot_text(
			transaction, is_aband ? "wl_sta_wpa_psk" : "rt_sta_wpa_psk",
			snapshot->sta_wpa_psk, sizeof(snapshot->sta_wpa_psk));
	if (status == 0)
		status = ralink_config_wpa_psk_auth_status(snapshot->sta_auth_mode, snapshot->sta_wpa_psk);

	return status;
}

/*
 * Auto-connect changes both AP-client enablement and channel auto-scan
 * behavior. Snapshot it with the remaining AP-client selectors so a
 * backend error or concurrent web update cannot be mistaken for disabled.
 * RT3352 MII 2.4 GHz intentionally skips this setting, matching the legacy
 * driver capability check in get_apcli_sta_auto().
 */
static int
ralink_config_snapshot_apcli_auto_status(
	struct nvram_transaction *transaction, int is_aband,
	ralink_auth_config_snapshot_t *snapshot)
{
	int status;

	if (!transaction || !snapshot || (is_aband != 0 && is_aband != 1))
		return EINVAL;
#if defined(USE_RT3352_MII)
	if (!is_aband) {
		snapshot->sta_auto = 0;
		return 0;
	}
#endif
	status = ralink_config_snapshot_int_default(
		transaction, is_aband ? "wl_sta_auto" : "rt_sta_auto",
		0, &snapshot->sta_auto);
	if (status == 0)
		status = ralink_config_bool_value_status(snapshot->sta_auto);
	return status;
}

/*
 * WDS peers are part of the driver configuration. Read the indexed list
 * through the existing auth transaction rather than mac_conv()/nvram_safe_get(),
 * and reject counts beyond the web UI's four-entry table.
 */
static int
ralink_config_wds_snapshot_list(struct nvram_transaction *transaction,
				int is_aband,
				ralink_auth_config_snapshot_t *snapshot)
{
	const char *prefix = is_aband ? "wl" : "rt";
	char key[32], raw[32], formatted[RALINK_CONFIG_ACL_MAC_SIZE];
	size_t list_length = 0;
	int key_length, include, status, i;

	if (!transaction || !snapshot || (is_aband != 0 && is_aband != 1))
		return EINVAL;

	status = ralink_config_snapshot_int_default(
		transaction, is_aband ? "wl_wdsnum_x" : "rt_wdsnum_x",
		0, &snapshot->wds_count);
	if (status != 0)
		return status;
	status = ralink_config_wds_count_status(snapshot->wds_count);
	if (status != 0)
		return status;

	for (i = 0; i < snapshot->wds_count; ++i) {
		key_length = snprintf(key, sizeof(key), "%s_wdslist_x%d", prefix, i);
		if (key_length < 0 || (size_t)key_length >= sizeof(key))
			return ENAMETOOLONG;

		status = ralink_config_snapshot_text(
			transaction, key, raw, sizeof(raw));
		if (status != 0)
			return status;
		status = ralink_config_acl_mac_format(
			raw, formatted, sizeof(formatted), &include);
		if (status != 0)
			return status;
		if (!include)
			continue;

		status = ralink_config_acl_list_append(
			snapshot->wds_list, sizeof(snapshot->wds_list),
			&list_length, formatted);
		if (status != 0)
			return status;
	}

	return 0;
}

/*
 * AP and guest forwarding/visibility values are access-control policy. A
 * failed read must not silently turn guest isolation off or reopen an SSID.
 */
static int
ralink_config_snapshot_isolation_status(
	struct nvram_transaction *transaction, int is_aband,
	ralink_auth_config_snapshot_t *snapshot)
{
	int status;

	if (!transaction || !snapshot || (is_aband != 0 && is_aband != 1))
		return EINVAL;

	status = ralink_config_snapshot_int_default(
		transaction, is_aband ? "wl_ap_isolate" : "rt_ap_isolate",
		0, &snapshot->ap_isolate);
	if (status == 0)
		status = ralink_config_bool_value_status(snapshot->ap_isolate);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			transaction, is_aband ? "wl_guest_ap_isolate" : "rt_guest_ap_isolate",
			1, &snapshot->guest_ap_isolate);
	if (status == 0)
		status = ralink_config_bool_value_status(snapshot->guest_ap_isolate);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			transaction, is_aband ? "wl_guest_lan_isolate" : "rt_guest_lan_isolate",
			1, &snapshot->guest_lan_isolate);
	if (status == 0)
		status = ralink_config_bool_value_status(snapshot->guest_lan_isolate);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			transaction, is_aband ? "wl_closed" : "rt_closed",
			0, &snapshot->closed);
	if (status == 0)
		status = ralink_config_bool_value_status(snapshot->closed);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			transaction, is_aband ? "wl_guest_closed" : "rt_guest_closed",
			0, &snapshot->guest_closed);
	if (status == 0)
		status = ralink_config_bool_value_status(snapshot->guest_closed);

	return status;
}

static int
ralink_config_snapshot_wep_status(struct nvram_transaction *transaction,
				   int is_aband,
				   ralink_auth_config_snapshot_t *snapshot)
{
	const char *prefix = is_aband ? "wl" : "rt";
	char key[32];
	int key_length, status, i, update_key_type = 0, resolved_key_type = 0;

	if (!transaction || !snapshot || (is_aband != 0 && is_aband != 1))
		return EINVAL;

	status = ralink_config_snapshot_int_default(
		transaction, is_aband ? "wl_key" : "rt_key", 1,
		&snapshot->wep_key_index);
	if (status != 0)
		return status;
	if (snapshot->wep_key_index < 1 || snapshot->wep_key_index > 4)
		snapshot->wep_key_index = 1;

	status = ralink_config_snapshot_int_default(
		transaction, is_aband ? "wl_key_type" : "rt_key_type", 0,
		&snapshot->wep_key_type);
	if (status != 0)
		return status;
	if (snapshot->wep_key_type != 0 && snapshot->wep_key_type != 1)
		return EINVAL;

	for (i = 0; i < 4; ++i) {
		key_length = snprintf(key, sizeof(key), "%s_key%d", prefix, i + 1);
		if (key_length < 0 || (size_t)key_length >= sizeof(key))
			return ENAMETOOLONG;

		status = ralink_config_snapshot_text(
			transaction, key, snapshot->wep_keys[i],
			sizeof(snapshot->wep_keys[i]));
		if (status != 0)
			return status;
		status = ralink_config_wep_key_value_status(
			snapshot->wep_keys[i]);
		if (status != 0)
			return status;
	}

	status = ralink_config_wep_key_auth_status(
		snapshot->wep_x, snapshot->auth_mode,
		snapshot->wep_keys[snapshot->wep_key_index - 1]);
	if (status != 0)
		return status;

	status = ralink_config_wep_key_type_resolve(
		1, 0, snapshot->wep_keys[snapshot->wep_key_index - 1],
		&update_key_type, &resolved_key_type);
	if (status != 0)
		return status;
	if (update_key_type) {
		snapshot->wep_key_type = resolved_key_type;
		snapshot->update_wep_key_type = 1;
	}

	return 0;
}

static int
ralink_config_snapshot_txpower_status(
	struct nvram_transaction *transaction, int is_aband, int *tx_power)
{
	const char *key;
	char *source = NULL;
	int read_result, read_errno;

	if (!transaction || !tx_power || (is_aband != 0 && is_aband != 1))
		return EINVAL;

	key = is_aband ? "wl_TxPower" : "rt_TxPower";
	errno = 0;
	read_result = nvram_transaction_get(transaction, key, &source);
	read_errno = errno;

	return wireless_txpower_nvram_resolve(
		read_result, read_errno, source, tx_power);
}

/*
 * Snapshot every configured ACL entry through the already-open transaction.
 * mac_conv() uses nvram_safe_get(), which cannot distinguish an empty slot
 * from a backend failure and also reads outside the selector snapshot.
 */
static int
ralink_config_acl_snapshot_list(struct nvram_transaction *transaction,
                                int is_aband,
                                ralink_auth_config_snapshot_t *snapshot)
{
    const char *prefix = is_aband ? "wl" : "rt";
    char key[32], raw[32], formatted[RALINK_CONFIG_ACL_MAC_SIZE];
    size_t list_length = 0;
    int key_length, include, status, i;

    if (!transaction || !snapshot || (is_aband != 0 && is_aband != 1))
        return EINVAL;

    for (i = 0; i < snapshot->mac_count; ++i) {
        key_length = snprintf(key, sizeof(key), "%s_maclist_x%d", prefix, i);
        if (key_length < 0 || (size_t)key_length >= sizeof(key))
            return ENAMETOOLONG;

        status = ralink_config_snapshot_text(
            transaction, key, raw, sizeof(raw));
        if (status != 0)
            return status;

        status = ralink_config_acl_mac_format(
            raw, formatted, sizeof(formatted), &include);
        if (status != 0)
            return status;
        if (!include)
            continue;

        status = ralink_config_acl_list_append(
            snapshot->mac_list, sizeof(snapshot->mac_list),
            &list_length, formatted);
        if (status != 0)
            return status;
    }

    return 0;
}

/*
 * Auth mode and cipher selectors must never use the lossy nvram_wlan_get()
 * fallback: an NVRAM I/O error otherwise looks like an empty auth_mode and
 * the legacy generator publishes OPEN/NONE. Read all selectors from one
 * transaction and refuse to replace the last-known-good .dat on any failure.
 */
static int
ralink_config_auth_snapshot_status(int is_aband,
				   ralink_auth_config_snapshot_t *snapshot)
{
	struct nvram_transaction transaction;
	int status = 0, end_status = 0, wds_list_required = 0;
	int snapshot_phy_mode = 0, ht_opmode_phy_mode_supported = 0;
	char bg_protection_value[16];

	if (!snapshot || (is_aband != 0 && is_aband != 1))
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	snapshot->bg_protection = 2; /* OFF unless mixed 2.4 GHz needs the selector */

	errno = 0;
	if (nvram_transaction_begin(&transaction) != 0) {
		status = errno > 0 ? errno : EIO;
		goto failed;
	}

	status = ralink_config_snapshot_int_default(
		&transaction, is_aband ? "wl_gmode" : "rt_gmode",
		0, &snapshot->gmode);
	if (status == 0)
		status = ralink_config_gmode_status(snapshot->gmode, is_aband);
	if (status == 0) {
		snapshot_phy_mode = calc_phy_mode(snapshot->gmode, is_aband);
		ht_opmode_phy_mode_supported =
			(!is_aband && snapshot_phy_mode == PHY_11N) ||
			(is_aband && (snapshot_phy_mode == PHY_11N_5G ||
			              snapshot_phy_mode == PHY_11VHT_N_MIXED));
	}
	if (status == 0 && !is_aband &&
	    (calc_phy_mode(snapshot->gmode, is_aband) == PHY_11BG_MIXED ||
	     calc_phy_mode(snapshot->gmode, is_aband) == PHY_11BGN_MIXED)) {
		status = ralink_config_snapshot_text(
			&transaction, "rt_gmode_protection",
			bg_protection_value, sizeof(bg_protection_value));
		if (status == 0)
			status = ralink_config_bg_protection_resolve(
				bg_protection_value, &snapshot->bg_protection);
	}
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_channel" : "rt_channel",
			0, &snapshot->channel);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_stream_tx" : "rt_stream_tx",
			1, &snapshot->stream_tx);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_stream_rx" : "rt_stream_rx",
			1, &snapshot->stream_rx);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_bcn" : "rt_bcn",
			100, &snapshot->beacon_period);
	if (status == 0)
		status = ralink_config_beacon_period_resolve(
			snapshot->beacon_period, &snapshot->beacon_period);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_dtim" : "rt_dtim",
			1, &snapshot->dtim_period);
	if (status == 0)
		status = ralink_config_dtim_period_resolve(
			snapshot->dtim_period, &snapshot->dtim_period);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_preamble" : "rt_preamble",
			0, &snapshot->tx_preamble);
	if (status == 0)
		status = ralink_config_tx_preamble_resolve(
			snapshot->tx_preamble, &snapshot->tx_preamble);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_rts" : "rt_rts",
			2347, &snapshot->rts_threshold);
	if (status == 0)
		status = ralink_config_rts_threshold_resolve(
			snapshot->rts_threshold, &snapshot->rts_threshold);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_frag" : "rt_frag",
			2346, &snapshot->frag_threshold);
	if (status == 0)
		status = ralink_config_frag_threshold_resolve(
			snapshot->frag_threshold, &snapshot->frag_threshold);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_TxBurst" : "rt_TxBurst",
			0, &snapshot->tx_burst);
	if (status == 0)
		status = ralink_config_nonzero_flag_resolve(
			snapshot->tx_burst, &snapshot->tx_burst);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_PktAggregate" : "rt_PktAggregate",
			0, &snapshot->pkt_aggregate);
	if (status == 0)
		status = ralink_config_nonzero_flag_resolve(
			snapshot->pkt_aggregate, &snapshot->pkt_aggregate);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_pmf" : "rt_pmf",
			0, &snapshot->pmf_required);
	if (status == 0)
		status = ralink_config_bool_value_status(snapshot->pmf_required);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_pmfsha256" : "rt_pmfsha256",
			0, &snapshot->pmf_sha256);
	if (status == 0)
		status = ralink_config_bool_value_status(snapshot->pmf_sha256);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_HT_BW" : "rt_HT_BW",
			0, &snapshot->ht_bw);
	if (status == 0)
		status = ralink_config_ht_bw_status(snapshot->ht_bw, is_aband);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_wme" : "rt_wme",
			0, &snapshot->wme);
	if (status == 0)
		status = ralink_config_bool_value_status(snapshot->wme);
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, is_aband ? "wl_wme_no_ack" : "rt_wme_no_ack",
			snapshot->wme_no_ack, sizeof(snapshot->wme_no_ack));
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_APSDCapable" : "rt_APSDCapable",
			0, &snapshot->apsd_capable);
	if (status == 0)
		status = ralink_config_apsd_capable_resolve(
			snapshot->apsd_capable, snapshot->wme,
			&snapshot->apsd_capable);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_HT_RDG" : "rt_HT_RDG",
			0, &snapshot->ht_rdg);
	if (status == 0)
		status = ralink_config_nonzero_flag_resolve(
			snapshot->ht_rdg, &snapshot->ht_rdg);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_HT_OpMode" : "rt_HT_OpMode",
			0, &snapshot->ht_opmode);
	if (status == 0)
		status = ralink_config_ht_opmode_resolve(
			snapshot->ht_opmode, ht_opmode_phy_mode_supported,
			&snapshot->ht_opmode);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_HT_MpduDensity" : "rt_HT_MpduDensity",
			0, &snapshot->ht_mpdu_density);
	if (status == 0)
		status = ralink_config_ht_mpdu_density_resolve(
			snapshot->ht_mpdu_density, &snapshot->ht_mpdu_density);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_HT_AutoBA" : "rt_HT_AutoBA",
			0, &snapshot->ht_auto_ba);
	if (status == 0)
		status = ralink_config_nonzero_flag_resolve(
			snapshot->ht_auto_ba, &snapshot->ht_auto_ba);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_HT_BAWinSize" : "rt_HT_BAWinSize",
			0, &snapshot->ht_ba_win_size);
	if (status == 0)
		status = ralink_config_ht_ba_win_size_resolve(
			snapshot->ht_ba_win_size, &snapshot->ht_ba_win_size);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_stbc" : "rt_stbc",
			0, &snapshot->ht_stbc);
	if (status == 0)
		status = ralink_config_stbc_resolve(
			snapshot->ht_stbc, &snapshot->ht_stbc, &snapshot->vht_stbc);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_ldpc" : "rt_ldpc",
			0, &snapshot->ht_ldpc);
	if (status == 0)
		status = ralink_config_ldpc_resolve(
			snapshot->ht_ldpc, &snapshot->ht_ldpc, &snapshot->vht_ldpc);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_greenap" : "rt_greenap",
			0, &snapshot->flag_greenap);
	if (status == 0)
		status = ralink_config_nonzero_flag_resolve(
			snapshot->flag_greenap, &snapshot->flag_greenap);
#if defined (USE_WID_2G) && (USE_WID_2G==7615 || USE_WID_2G==7915)
	if (status == 0 && !is_aband)
		status = ralink_config_snapshot_int_default(
			&transaction, "rt_turbo_qam", 0, &snapshot->turbo_qam);
#endif
#if defined (USE_WID_5G) && (USE_WID_5G==7615 || USE_WID_5G==7915)
	if (status == 0 && is_aband)
		status = ralink_config_snapshot_int_default(
			&transaction, "wl_mumimo", 0, &snapshot->mumimo);
	if (status == 0 && is_aband)
		status = ralink_config_nonzero_flag_resolve(
			snapshot->mumimo, &snapshot->mumimo);
	if (status == 0 && is_aband)
		status = ralink_config_snapshot_int_default(
			&transaction, "wl_band_steering", 0,
			&snapshot->band_steering);
	if (status == 0 && is_aband)
		status = ralink_config_nonzero_flag_resolve(
			snapshot->band_steering, &snapshot->band_steering);
#endif
	if (status == 0 && is_aband)
		status = ralink_config_snapshot_int_default(
			&transaction, "wl_txbf", 0, &snapshot->txbf);
	if (status == 0 && is_aband)
		status = ralink_config_snapshot_int_default(
			&transaction, "wl_txbf_en", 0, &snapshot->txbf_en);
	if (status == 0 && is_aband)
		status = ralink_config_txbf_resolve(
			snapshot->txbf, snapshot->txbf_en, &snapshot->txbf_enabled);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_mcs_mode" : "rt_mcs_mode",
			0, &snapshot->mcs_mode);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_guest_mcs_mode" : "rt_guest_mcs_mode",
			0, &snapshot->guest_mcs_mode);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_mrate" : "rt_mrate",
			0, &snapshot->mrate);
	if (status == 0 && !is_aband)
		status = ralink_config_snapshot_int_default(
			&transaction, "rt_HT_EXTCHA", 0, &snapshot->ht_extcha);
#if defined(USE_IGMP_SNOOP) || defined(USE_RT3352_MII)
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_IgmpSnEnable" : "rt_IgmpSnEnable",
			0, &snapshot->igmp_sn_enable);
	if (status == 0)
		status = ralink_config_nonzero_flag_resolve(
			snapshot->igmp_sn_enable, &snapshot->igmp_sn_enable);
#endif
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_HT_AMSDU" : "rt_HT_AMSDU",
			0, &snapshot->ht_amsdu);
	if (status == 0)
		status = ralink_config_bool_value_status(snapshot->ht_amsdu);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_HT_80211KV" : "rt_HT_80211KV",
			0, &snapshot->ht_80211kv);
	if (status == 0)
		status = ralink_config_bool_value_status(snapshot->ht_80211kv);
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_HT_80211R" : "rt_HT_80211R",
			0, &snapshot->ht_80211r);
	if (status == 0)
		status = ralink_config_bool_value_status(snapshot->ht_80211r);
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, is_aband ? "wl_auth_mode" : "rt_auth_mode",
			snapshot->auth_mode, sizeof(snapshot->auth_mode));
	if (status == 0)
		status = ralink_config_snapshot_int(
			&transaction, is_aband ? "wl_wpa_mode" : "rt_wpa_mode",
			&snapshot->wpa_mode);
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, is_aband ? "wl_guest_auth_mode" : "rt_guest_auth_mode",
			snapshot->guest_auth_mode, sizeof(snapshot->guest_auth_mode));
	if (status == 0)
		status = ralink_config_snapshot_int(
			&transaction, is_aband ? "wl_guest_wpa_mode" : "rt_guest_wpa_mode",
			&snapshot->guest_wpa_mode);
	if (status == 0)
		status = ralink_config_snapshot_int(
			&transaction, is_aband ? "wl_wep_x" : "rt_wep_x",
			&snapshot->wep_x);
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, is_aband ? "wl_crypto" : "rt_crypto",
			snapshot->crypto, sizeof(snapshot->crypto));
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, is_aband ? "wl_guest_crypto" : "rt_guest_crypto",
			snapshot->guest_crypto, sizeof(snapshot->guest_crypto));
	if (status == 0)
		status = ralink_config_auth_selector_status(
			snapshot->auth_mode, snapshot->wpa_mode,
			snapshot->wep_x, snapshot->crypto);
	if (status == 0)
		status = ralink_config_guest_auth_selector_status(
			snapshot->guest_auth_mode, snapshot->guest_wpa_mode,
			snapshot->guest_crypto);
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, is_aband ? "wl_wpa_psk" : "rt_wpa_psk",
			snapshot->wpa_psk, sizeof(snapshot->wpa_psk));
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, is_aband ? "wl_guest_wpa_psk" : "rt_guest_wpa_psk",
			snapshot->guest_wpa_psk, sizeof(snapshot->guest_wpa_psk));
	if (status == 0)
		status = ralink_config_wpa_psk_auth_status(snapshot->auth_mode, snapshot->wpa_psk);
	if (status == 0)
		status = ralink_config_wpa_psk_auth_status(snapshot->guest_auth_mode, snapshot->guest_wpa_psk);
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, is_aband ? "wl_ssid" : "rt_ssid",
			snapshot->ssid, sizeof(snapshot->ssid));
	if (status == 0)
		status = ralink_config_ssid_status(snapshot->ssid);
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, is_aband ? "wl_guest_ssid" : "rt_guest_ssid",
			snapshot->guest_ssid, sizeof(snapshot->guest_ssid));
	if (status == 0)
		status = ralink_config_ssid_status(snapshot->guest_ssid);
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, is_aband ? "wl_radius_ipaddr" : "rt_radius_ipaddr",
			snapshot->radius_ipaddr, sizeof(snapshot->radius_ipaddr));
	if (status == 0)
		status = ralink_config_radius_ipaddr_normalize(
			snapshot->radius_ipaddr, sizeof(snapshot->radius_ipaddr));
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_radius_port" : "rt_radius_port",
			1812, &snapshot->radius_port);
	if (status == 0)
		status = ralink_config_radius_port_status(snapshot->radius_port);
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, is_aband ? "wl_radius_key" : "rt_radius_key",
			snapshot->radius_key, sizeof(snapshot->radius_key));
	if (status == 0)
		status = ralink_config_radius_key_status(snapshot->radius_key);
	/*
	 * Ralink consumes own_ip_addr only for WPA/WPA2-Enterprise and direct
	 * 802.1X/RADIUS. Personal/open/shared modes must not depend on this
	 * runtime LAN address, but enterprise output requires a valid LAN IPv4.
	 */
	if (status == 0 &&
	    (!strcmp(snapshot->auth_mode, "wpa") ||
	     !strcmp(snapshot->auth_mode, "wpa2") ||
	     !strcmp(snapshot->auth_mode, "radius"))) {
		status = ralink_config_snapshot_text(
			&transaction, "lan_ipaddr_t",
			snapshot->own_ip_addr, sizeof(snapshot->own_ip_addr));
		if (status == 0)
			status = ralink_config_lan_ipaddr_normalize(
				snapshot->own_ip_addr, sizeof(snapshot->own_ip_addr));
	}
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_wpa_gtk_rekey" : "rt_wpa_gtk_rekey",
			3600, &snapshot->gtk_rekey);
	if (status == 0)
		status = ralink_config_gtk_rekey_status(snapshot->gtk_rekey);
	if (status == 0)
		status = ralink_config_snapshot_wep_status(
			&transaction, is_aband, snapshot);
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, "rt_country_code",
			snapshot->country_code_2g, sizeof(snapshot->country_code_2g));
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, "wl_country_code",
			snapshot->country_code_5g, sizeof(snapshot->country_code_5g));
	if (status == 0)
		status = ralink_config_snapshot_txpower_status(
			&transaction, is_aband, &snapshot->tx_power);
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, is_aband ? "wl_macmode" : "rt_macmode",
			snapshot->mac_mode, sizeof(snapshot->mac_mode));
	if (status == 0)
		status = ralink_config_acl_policy_resolve(
			0, snapshot->mac_mode, &snapshot->access_policy);
	if (status == 0 && snapshot->access_policy != 0) {
		int count_status, guest_status;

		count_status = ralink_config_snapshot_int(
			&transaction, is_aband ? "wl_macnum_x" : "rt_macnum_x",
			&snapshot->mac_count);
		guest_status = 0;
		if (count_status == 0)
			guest_status = ralink_config_snapshot_int(
				&transaction, is_aband ? "wl_guest_macrule" : "rt_guest_macrule",
				&snapshot->guest_macrule);
		status = ralink_config_acl_metadata_resolve(
			count_status, snapshot->mac_count, guest_status,
			snapshot->guest_macrule, MAX_NUMBER_OF_MAC,
			&snapshot->mac_count, &snapshot->guest_macrule);
		if (status == 0)
			status = ralink_config_acl_snapshot_list(
				&transaction, is_aband, snapshot);
	}
	if (status == 0)
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_mode_x" : "rt_mode_x",
			0, &snapshot->mode_x);
	if (status == 0 &&
	    (snapshot->mode_x == 3 || snapshot->mode_x == 4))
		status = ralink_config_snapshot_apcli_status(
			&transaction, is_aband, snapshot);
	if (status == 0 &&
	    (snapshot->mode_x == 3 || snapshot->mode_x == 4))
		status = ralink_config_snapshot_apcli_auto_status(
			&transaction, is_aband, snapshot);
	if (status == 0 &&
	    (snapshot->mode_x == 1 || snapshot->mode_x == 2))
		status = ralink_config_snapshot_int_default(
			&transaction, is_aband ? "wl_wdsapply_x" : "rt_wdsapply_x",
			0, &snapshot->wds_apply);
	if (status == 0)
		status = ralink_config_wds_peer_list_required(
			snapshot->mode_x, snapshot->wds_apply, &wds_list_required);
	if (status == 0 && wds_list_required)
		status = ralink_config_wds_snapshot_list(
			&transaction, is_aband, snapshot);
	if (status == 0)
		status = ralink_config_snapshot_text(
			&transaction, "secret_code",
			snapshot->wps_pin, sizeof(snapshot->wps_pin));
	if (status == 0)
		status = ralink_config_wps_pin_status(snapshot->wps_pin);
	if (status == 0)
		status = ralink_config_snapshot_isolation_status(
			&transaction, is_aband, snapshot);

	errno = 0;
	if (nvram_transaction_end(&transaction) != 0)
		end_status = errno > 0 ? errno : EIO;
	if (status == 0 && end_status != 0)
		status = end_status;
	if (status != 0)
		goto failed;

	return 0;

failed:
	memset(snapshot, 0, sizeof(*snapshot));
	errno = status;
	return status;
}

/*
 * Erase wireless credentials from the generator stack frame on every exit.
 * Volatile byte stores prevent the compiler from optimizing the wipe away.
 */
static int
ralink_config_sensitive_clear_return(void *buffer, size_t length,
                                     int return_value)
{
	volatile unsigned char *cursor = (volatile unsigned char *)buffer;

	while (length > 0) {
		*cursor++ = 0;
		--length;
	}

	return return_value;
}

static int
gen_ralink_config(int is_soc_ap, int is_aband, int disable_autoscan)
{
	FILE *fp = NULL;
	char temp_path[128];
	char list[RALINK_CONFIG_ACL_LIST_SIZE], *p_str, *c_val_mbss[2];
	int i_pmfr, i_pmfsha256;
	int i, i_num,  i_val, i_wmm;
	int i_mode_x, i_phy_mode, i_auth, i_encr, i_wep, i_wds;
	int i_ssid_num, i_channel, i_channel_max, i_HTBW_MAX;
	int i_stream_tx, i_stream_rx, i_mphy, i_mmcs, i_fphy[2], i_val_mbss[2];
	int user_config_status;
	int auth_snapshot_status;
	ralink_auth_config_snapshot_t auth_snapshot;
#if defined(USE_RT3352_MII)
	int is_ap_mode = 0;
	int ap_mode_status = 0;
	int mii_vlan_enabled = 0;
#endif
	int sku_transaction_active = 0;
	ralink_config_symlink_transaction_t sku_transaction;
	const char *dat_file, *sku_file, *prefix = (is_aband) ? "wl" : "rt";

	memset(&sku_transaction, 0, sizeof(sku_transaction));
#if defined(USE_RT3352_MII)
	/* The iNIC VLAN layout depends on router mode. Do not publish an AP
	 * fallback configuration when the mode NVRAM read is unavailable. */
	if (!is_aband) {
		ap_mode_status = get_ap_mode_status(&is_ap_mode);
		ap_mode_status = ralink_config_mii_vlan_enabled_status(
			ap_mode_status, is_ap_mode, &mii_vlan_enabled);
		if (ap_mode_status != 0) {
			errno = ap_mode_status;
			logmessage(LOGNAME,
				   "cannot determine router mode before generating iNIC wireless config (status=%d)",
				   ap_mode_status);
			return ralink_config_sensitive_clear_return(
				&auth_snapshot, sizeof(auth_snapshot), -1);
		}
	}
#endif
	i_ssid_num = 2; // AP+GuestAP
	i_channel_max = 13;

	if (is_soc_ap) {
		dat_file = "/etc/Wireless/RT2860/RT2860AP.dat";
		sku_file = "/etc/Wireless/RT2860/SingleSKU.dat";
	} else {
		dat_file = "/etc/Wireless/iNIC/iNIC_ap.dat";
		sku_file = "/etc/Wireless/iNIC/SingleSKU.dat";
	}

	/* A band without physical TX or RX chains is unsupported. */
	if ((is_aband ? BOARD_NUM_ANT_5G_TX : BOARD_NUM_ANT_2G_TX) == 0 ||
	    (is_aband ? BOARD_NUM_ANT_5G_RX : BOARD_NUM_ANT_2G_RX) == 0)
		return ralink_config_sensitive_clear_return(
			&auth_snapshot, sizeof(auth_snapshot), 1);

	auth_snapshot_status = ralink_config_auth_snapshot_status(
		is_aband, &auth_snapshot);
	if (auth_snapshot_status != 0) {
		errno = auth_snapshot_status;
		logmessage(LOGNAME,
			   "cannot read wireless authentication selectors before config publication (status=%d)",
			   auth_snapshot_status);
		return ralink_config_sensitive_clear_return(
			&auth_snapshot, sizeof(auth_snapshot), -1);
	}

	/* Keep the PHY chain counts in the same NVRAM generation as its selectors. */
	auth_snapshot_status = ralink_config_stream_count_resolve(
		auth_snapshot.stream_tx,
		is_aband ? BOARD_NUM_ANT_5G_TX : BOARD_NUM_ANT_2G_TX,
		&i_stream_tx);
	if (auth_snapshot_status == 0)
		auth_snapshot_status = ralink_config_stream_count_resolve(
			auth_snapshot.stream_rx,
			is_aband ? BOARD_NUM_ANT_5G_RX : BOARD_NUM_ANT_2G_RX,
			&i_stream_rx);
	if (auth_snapshot_status != 0) {
		errno = auth_snapshot_status;
		logmessage(LOGNAME,
			   "cannot resolve wireless TX/RX chain counts (status=%d)",
			   auth_snapshot_status);
		return ralink_config_sensitive_clear_return(
			&auth_snapshot, sizeof(auth_snapshot), -1);
	}
	if (i_stream_tx == 0 || i_stream_rx == 0)
		return ralink_config_sensitive_clear_return(
			&auth_snapshot, sizeof(auth_snapshot), 1); /* this band is not supported */

	i_phy_mode = calc_phy_mode(auth_snapshot.gmode, is_aband);
	i_mode_x = auth_snapshot.mode_x;

	if (ralink_config_open_atomic(dat_file, temp_path, sizeof(temp_path), &fp) < 0)
		return ralink_config_sensitive_clear_return(
			&auth_snapshot, sizeof(auth_snapshot), -1);

	fprintf(fp, "#The word of \"Default\" must not be removed\nDefault\n");

	//CountryRegion
	p_str = ralink_country_code_normalize(auth_snapshot.country_code_2g);
	i_val = get_country_region(p_str, 0);
	fprintf(fp, "CountryRegion=%d\n", i_val);

	if (!is_aband) {
		switch (i_val) {
		case 0:		// FCC/NCC
			i_channel_max = 11;
			break;
		case 5:		// Debug
			i_channel_max = 14;
			break;
		}
		
		if (symlink_sku_file(sku_file, "", p_str, i_val, 0,
				     &sku_transaction) != 0) {
			ralink_config_discard_atomic(&fp, temp_path);
			return ralink_config_sensitive_clear_return(
				&auth_snapshot, sizeof(auth_snapshot), -1);
		}
		sku_transaction_active = 1;
	}

	//CountryRegion for A band
	p_str = ralink_country_code_normalize(auth_snapshot.country_code_5g);
	i_val = get_country_region(p_str, 1);
	fprintf(fp, "CountryRegionABand=%d\n", i_val);

	if (is_aband) {
		if (symlink_sku_file(sku_file, "_5G", p_str, i_val, 1,
				     &sku_transaction) != 0) {
			ralink_config_discard_atomic(&fp, temp_path);
			return ralink_config_sensitive_clear_return(
				&auth_snapshot, sizeof(auth_snapshot), -1);
		}
		sku_transaction_active = 1;
	}

	//CountryCode
	p_str = ralink_country_code_normalize(
		is_aband ? auth_snapshot.country_code_5g :
			   auth_snapshot.country_code_2g);
	fprintf(fp, "CountryCode=%s\n", p_str);

	//ChannelGeography (Indoor+Outdoor)
	fprintf(fp, "ChannelGeography=%d\n", 2);

	//BssidNum
	fprintf(fp, "BssidNum=%d\n", i_ssid_num);

	//SSID
	fprintf(fp, "SSID%d=%s\n", 1, auth_snapshot.ssid);
	fprintf(fp, "SSID%d=%s\n", 2, auth_snapshot.guest_ssid);
	for (i = 3; i <= 8; i++)
		fprintf(fp, "SSID%d=%s\n", i, "");

	//Network Mode
	fprintf(fp, "WirelessMode=%d\n", i_phy_mode);

	//Channel
	i_channel = auth_snapshot.channel;
	if (i_channel == 0) {
		/* force disable autoscan when AP-Client in auto-connect mode */
		if ((i_mode_x == 3 || i_mode_x == 4) && !disable_autoscan) {
			if (auth_snapshot.sta_auto)
				disable_autoscan = 1;
		}
		
		if (disable_autoscan) {
			i_channel = (is_aband) ? 36 : 1;
		}
	}
	fprintf(fp, "Channel=%d\n", i_channel);

	//PMF Capbility and required
	i_pmfr = auth_snapshot.pmf_required;
	i_pmfsha256 = auth_snapshot.pmf_sha256;
	fprintf(fp, "PMFMFPC=%d\n", 1);
	fprintf(fp, "PMFMFPR=%d\n", i_pmfr);
	fprintf(fp, "PMFSHA256=%d\n", i_pmfsha256);

	fprintf(fp, "AutoProvisionEn=%d\n", 0);
	fprintf(fp, "CalCacheApply=%d\n", 0);
	fprintf(fp, "LoadCodeMethod=%d\n", 0);
	fprintf(fp, "VHT_Sec80_Channel=%d\n", 0);
	fprintf(fp, "WNMEnable=%d\n", 0);
	fprintf(fp, "SKUenable=%d\n", 0);
	fprintf(fp, "PowerUpenable=%d\n", 0);
	fprintf(fp, "VOW_Airtime_Fairness_En=%d\n", 0);
	fprintf(fp, "VOW_Airtime_Ctrl_En=%d\n", 0);
	fprintf(fp, "VOW_Rate_Ctrl_En=%d\n", 0);
	fprintf(fp, "VOW_WATF_Enable=%d\n", 0);
	fprintf(fp, "BandSteering=%d\n", 0);
	fprintf(fp, "BFBACKOFFenable=%d\n", 0);
	fprintf(fp, "DfsCalibration=%d\n", 0);
	fprintf(fp, "ITxBfTimeout=%d\n", 0);
	fprintf(fp, "ETxBfTimeout=%d\n", 0);
	fprintf(fp, "ETxBfNoncompress=%d\n", 0);
	fprintf(fp, "ETxBfIncapable=%d\n", 0);
	fprintf(fp, "PcieAspm=%d\n", 0);
	fprintf(fp, "ThermalRecal=%d\n", 0);
	fprintf(fp, "WCNTest=%d\n", 0);
	fprintf(fp, "WHNAT=%d\n", 0);
	fprintf(fp, "BandDisabled=%d\n", 0);
	fprintf(fp, "DfsDedicatedZeroWait=%d\n", 0);
	fprintf(fp, "DfsZeroWaitDefault=%d\n", 0);
//	fprintf(fp, "KernelRps=%d\n", 0);
	fprintf(fp, "RRMEnable=%d\n", 0);
	fprintf(fp, "MboSupport=%d\n", 0);

#if defined (USE_MT7615_AP) || defined (USE_MT7915_AP)
	fprintf(fp, "VOW_RX_En=%d\n", 1);
	fprintf(fp, "E2pAccessMode=%d\n", 2);
	fprintf(fp, "TxCmdMode=%d\n", 1);
	fprintf(fp, "AMSDU_NUM=%d\n", 4);
	fprintf(fp, "CP_SUPPORT=%d\n", 2);
	fprintf(fp, "RED_Enable=%d\n", 1);
#endif

#if defined (USE_WID_2G) && (USE_WID_2G==7615 || USE_WID_2G==7915)
	if (!is_aband) {
		fprintf(fp, "G_BAND_256QAM=%d\n", auth_snapshot.turbo_qam);
#if defined(BOARD_HAS_2G_11AX) && BOARD_HAS_2G_11AX
		if (i_phy_mode == PHY_11AX_24G) {
			/* 2.4g wifi6 mode */
			fprintf(fp, "TWTSupport=%d\n", 0);
			fprintf(fp, "PPEnable=%d\n", 0);
			fprintf(fp, "MuOfdmaDlEnable=%d\n", 1);
			fprintf(fp, "MuOfdmaUlEnable=%d\n", 0);
			fprintf(fp, "SREnable=%d\n", 1);
			fprintf(fp, "SRMode=%d\n", 0);
			fprintf(fp, "SRSDEnable=%d\n", 1);
		} else {
			fprintf(fp, "TWTSupport=%d\n", 0);
			fprintf(fp, "PPEnable=%d\n", 0);
			fprintf(fp, "MuOfdmaDlEnable=%d\n", 0);
			fprintf(fp, "MuOfdmaUlEnable=%d\n", 0);
			fprintf(fp, "SREnable=%d\n", 0);
			fprintf(fp, "SRMode=%d\n", 0);
			fprintf(fp, "SRSDEnable=%d\n", 0);
		}
#endif
	}
#endif

#if defined (USE_WID_5G) && (USE_WID_5G==7615 || USE_WID_5G==7915)
	if (is_aband) {
		/* 5g mumimo configs */
		fprintf(fp, "MUTxRxEnable=%d\n", auth_snapshot.mumimo);
		fprintf(fp, "MuMimoDlEnable=%d\n", auth_snapshot.mumimo);
		fprintf(fp, "MuMimoUlEnable=%d\n", 0);
		/* 5g bandsteering configs */
		fprintf(fp, "BandSteering=%d\n",
			auth_snapshot.band_steering);
#if defined(BOARD_HAS_5G_11AX) && BOARD_HAS_5G_11AX
		if (i_phy_mode == PHY_11AX_5G) {
			/* 5g wifi6 mode */
			fprintf(fp, "TWTSupport=%d\n", 0);
			fprintf(fp, "PPEnable=%d\n", 1);
			fprintf(fp, "MuOfdmaDlEnable=%d\n", 1);
			fprintf(fp, "MuOfdmaUlEnable=%d\n", 0);
			fprintf(fp, "SREnable=%d\n", 1);
			fprintf(fp, "SRMode=%d\n", 0);
			fprintf(fp, "SRSDEnable=%d\n", 1);
		} else {
			fprintf(fp, "TWTSupport=%d\n", 0);
			fprintf(fp, "PPEnable=%d\n", 0);
			fprintf(fp, "MuOfdmaDlEnable=%d\n", 0);
			fprintf(fp, "MuOfdmaUlEnable=%d\n", 0);
			fprintf(fp, "SREnable=%d\n", 0);
			fprintf(fp, "SRMode=%d\n", 0);
			fprintf(fp, "SRSDEnable=%d\n", 0);
		}
#endif
	}
#endif

#if defined (BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
	fprintf(fp, "DBDC_MODE=%d\n", 1);
#endif

/* range 0 - -100 dBm, reject assoc req due to weak signal, default 0 (off) */
//	fprintf(fp, "AssocReqRssiThres=%d\n", -90);

/* range 0 - -100 dBm, auto disonnect sta if rssi low (active clients), default 0 (off) */
//	fprintf(fp, "KickStaRssiLow=%d\n", -98);

	//AutoChannelSelect
	if (is_aband) {
#if defined(USE_WID_5G) && (USE_WID_5G==7915 || USE_WID_5G==7615)
	i_val = (i_channel == 0) ? 3 : 0;
#else
	i_val = (i_channel == 0) ? 2 : 0;
#endif
	} else {
#if defined(USE_WID_2G) && (USE_WID_2G==7915 || USE_WID_2G==7615)
	i_val = (i_channel == 0) ? 3 : 0;
#else
	i_val = (i_channel == 0) ? 2 : 0;
#endif
	}
	fprintf(fp, "AutoChannelSelect=%d\n", i_val);

	//AutoChannelSkipList
	if (!is_aband)
		sprintf(list, "%d", 14);
	else
		sprintf(list, "%d;%d;%d;%d", 52, 56, 60, 64);
	fprintf(fp, "AutoChannelSkipList=%s\n", list);

	//BasicRate
	if (!is_aband) {
		i_val = 15; // 1, 2, 5.5, 11 Mbps
		switch (i_phy_mode)
		{
		case PHY_11B:
			i_val = 3; // 1, 2 Mbps
			break;
		case PHY_11G:
		case PHY_11GN_MIXED:
			i_val = 351; // 1, 2, 5.5, 11, 6, 12, 24 Mbps
			break;
		}
	} else {
		i_val = 336; // 6, 12, 24 Mbps
	}
	fprintf(fp, "BasicRate=%d\n", i_val);

	//BeaconPeriod [20..1000], default 100 (checked snapshot)
	i_val = auth_snapshot.beacon_period;
	fprintf(fp, "BeaconPeriod=%d\n", i_val);

	//DTIM Period [1..255], default 1 (checked snapshot)
	i_val = auth_snapshot.dtim_period;
	fprintf(fp, "DtimPeriod=%d\n", i_val);

	//TxPower [0..100], default 100 (checked snapshot)
	i_val = auth_snapshot.tx_power;
	fprintf(fp, "TxPower=%d\n", i_val);

	//DisableOLBC
	fprintf(fp, "DisableOLBC=%d\n", 0);

	//BGProtection (checked snapshot; always OFF for 5GHz)
	fprintf(fp, "BGProtection=%d\n", auth_snapshot.bg_protection);

	//TxPreamble (0=Long, 1=Short, checked snapshot)
	fprintf(fp, "TxPreamble=%d\n", auth_snapshot.tx_preamble);

	//RTSThreshold [1..2347], default 2347 (checked snapshot)
	fprintf(fp, "RTSThreshold=%d\n", auth_snapshot.rts_threshold);

	//FragThreshold [256..2346], default 2346 (checked snapshot)
	fprintf(fp, "FragThreshold=%d\n", auth_snapshot.frag_threshold);

	//TxBurst (checked snapshot, any non-zero value means enabled)
	fprintf(fp, "TxBurst=%d\n", auth_snapshot.tx_burst);

	//PktAggregate (checked snapshot, any non-zero value means enabled)
	fprintf(fp, "PktAggregate=%d\n", auth_snapshot.pkt_aggregate);

	//FreqDelta
	fprintf(fp, "FreqDelta=%d\n", 0);

	//WmmCapable (MBSSID used)
	i_wmm = auth_snapshot.wme;
	fprintf(fp, "WmmCapable=%d;%d\n", i_wmm, i_wmm);

	fprintf(fp, "APAifsn=3;7;1;1\n");
	fprintf(fp, "APCwmin=4;4;3;2\n");
	fprintf(fp, "APCwmax=6;10;4;3\n");
	fprintf(fp, "APTxop=0;0;94;47\n");
	fprintf(fp, "APACM=0;0;0;0\n");
	fprintf(fp, "BSSAifsn=3;7;2;2\n");
	fprintf(fp, "BSSCwmin=4;4;3;2\n");
	fprintf(fp, "BSSCwmax=10;10;4;3\n");
	fprintf(fp, "BSSTxop=0;0;94;47\n");
	fprintf(fp, "BSSACM=0;0;0;0\n");

	//AckPolicy (checked text snapshot)
	p_str = auth_snapshot.wme_no_ack;
	i_val = (strcmp(p_str, "on")) ? 0 : 1;
	if (!i_wmm)
		i_val = 0;
	if (!is_aband) {
		if (i_phy_mode != PHY_11B && i_phy_mode != PHY_11BG_MIXED && i_phy_mode != PHY_11G)
			i_val = 0;
	} else {
		if (i_phy_mode != PHY_11A)
			i_val = 0;
	}
	list[0] = 0;
	for (i = 0; i < 4; i++)
		sprintf(list+strlen(list), "%d;", i_val);
	list[strlen(list) - 1] = '\0';
	fprintf(fp, "AckPolicy=%s\n", list);

	//APSDCapable (WME-gated checked snapshot)
	fprintf(fp, "APSDCapable=%d\n", auth_snapshot.apsd_capable);
	fprintf(fp, "UAPSDCapable=%d\n", auth_snapshot.apsd_capable);

	//DLSCapable (MBSSID used)
	fprintf(fp, "DLSCapable=%d;%d\n", 0, 0);

	//NoForwarding (MBSSID used)
	i_val_mbss[0] = auth_snapshot.ap_isolate;
	i_val_mbss[1] = auth_snapshot.guest_ap_isolate;
	fprintf(fp, "NoForwarding=%d;%d\n", i_val_mbss[0], i_val_mbss[1]);

	//NoForwardingMBCast (MBSSID used)
	fprintf(fp, "NoForwardingMBCast=%d;%d\n", i_val_mbss[0], i_val_mbss[1]);

	//NoForwardingBTNBSSID
#if defined(BOARD_MT7615_DBDC) || defined (BOARD_MT7915_DBDC)
	fprintf(fp, "NoForwardingBTNBSSID=%d\n", 0);
#else
	i_val = auth_snapshot.guest_lan_isolate;
	fprintf(fp, "NoForwardingBTNBSSID=%d\n", i_val);
#endif

	//HideSSID (MBSSID used)
	i_val_mbss[0] = auth_snapshot.closed;
	i_val_mbss[1] = auth_snapshot.guest_closed;
	fprintf(fp, "HideSSID=%d;%d\n", i_val_mbss[0], i_val_mbss[1]);

	//ShortSlot
	fprintf(fp, "ShortSlot=%d\n", 1);

	fprintf(fp, "IEEE80211H=%d\n", 0);
	fprintf(fp, "CarrierDetect=%d\n", 0);
	fprintf(fp, "PreAntSwitch=\n"); //set this to 1 for RM2100, only mt7615 4.4.2.1
	fprintf(fp, "PhyRateLimit=%d\n", 0);
	fprintf(fp, "DebugFlags=%d\n", 0);
	fprintf(fp, "FineAGC=%d\n", 0);
	fprintf(fp, "StreamMode=%d\n", (is_aband) ? 3 : 0);
	fprintf(fp, "StreamModeMac0=\n");
	fprintf(fp, "StreamModeMac1=\n");
	fprintf(fp, "StreamModeMac2=\n");
	fprintf(fp, "StreamModeMac3=\n");
	if (is_aband) {
#if defined (USE_WID_5G) && (USE_WID_5G==7615 || USE_WID_5G==7915)
		fprintf(fp, "CSPeriod=%d\n", 6);
#else
		fprintf(fp, "CSPeriod=%d\n", 10);
#endif
	} else {
#if defined (USE_WID_2G) && (USE_WID_2G==7615 || USE_WID_2G==7915)
		fprintf(fp, "CSPeriod=%d\n", 6);
#else
		fprintf(fp, "CSPeriod=%d\n", 10);
#endif
	}
	fprintf(fp, "RDRegion=%s\n", "FCC"); // used for Radar Detection
	fprintf(fp, "StationKeepAlive=%d;%d\n", 0, 0);
	fprintf(fp, "DfsLowerLimit=%d\n", 0);
	fprintf(fp, "DfsUpperLimit=%d\n", 0);
	fprintf(fp, "DfsIndoor=%d\n", 0);
	fprintf(fp, "DFSParamFromConfig=%d\n", 0);
	fprintf(fp, "DfsOutdoor=%d\n", 0);
	fprintf(fp, "DfsEnable=%d\n", 0);
	fprintf(fp, "FCCParamCh0=\n");
	fprintf(fp, "FCCParamCh1=\n");
	fprintf(fp, "FCCParamCh2=\n");
	fprintf(fp, "FCCParamCh3=\n");
	fprintf(fp, "CEParamCh0=\n");
	fprintf(fp, "CEParamCh1=\n");
	fprintf(fp, "CEParamCh2=\n");
	fprintf(fp, "CEParamCh3=\n");
	fprintf(fp, "JAPParamCh0=\n");
	fprintf(fp, "JAPParamCh1=\n");
	fprintf(fp, "JAPParamCh2=\n");
	fprintf(fp, "JAPParamCh3=\n");
	fprintf(fp, "JAPW53ParamCh0=\n");
	fprintf(fp, "JAPW53ParamCh1=\n");
	fprintf(fp, "JAPW53ParamCh2=\n");
	fprintf(fp, "JAPW53ParamCh3=\n");
	fprintf(fp, "FixDfsLimit=%d\n", 0);
	fprintf(fp, "LongPulseRadarTh=%d\n", 0);
	fprintf(fp, "AvgRssiReq=%d\n", 0);
	fprintf(fp, "DFS_R66=%d\n", 0);
	fprintf(fp, "BlockCh=\n");

	//GreenAP
		i_val = auth_snapshot.flag_greenap;
	fprintf(fp, "GreenAP=%d\n", i_val);

	//AuthMode (MBSSID used)
	i_auth = 0; // Open
	c_val_mbss[0] = "OPEN";
	c_val_mbss[1] = "OPEN";
	i_val = auth_snapshot.wpa_mode;
	p_str = auth_snapshot.auth_mode;
	if (!strcmp(p_str, "shared"))
	{
		i_auth = 1; // Shared
		c_val_mbss[0] = "SHARED";
	}
	else if (!strcmp(p_str, "psk"))
	{
		if (i_val == 1) {
			i_auth = 2; // WPA PSK
			c_val_mbss[0] = "WPAPSK";
		} else if (i_val == 2) {
			i_auth = 3; // WPA2 PSK
			c_val_mbss[0] = "WPA2PSK";
		} else {
			i_auth = 4; // WPA PSK or WPA2 PSK
			c_val_mbss[0] = "WPAPSKWPA2PSK";
		}
	}
	else if (!strcmp(p_str, "wpa"))
	{
		if (i_val == 3) {
			i_auth = 5; // WPA ENT
			c_val_mbss[0] = "WPA";
		} else {
			i_auth = 7; // WPA ENT or WPA2 ENT
			c_val_mbss[0] = "WPA1WPA2";
		}
	}
	else if (!strcmp(p_str, "wpa2"))
	{
		i_auth = 6; // WPA2 ENT
		c_val_mbss[0] = "WPA2";
	}
	else if (!strcmp(p_str, "radius"))
	{
		i_auth = 8; // 8021X EAP with Radius
	}

	i_val = auth_snapshot.guest_wpa_mode;
	p_str = auth_snapshot.guest_auth_mode;
	if (!strcmp(p_str, "psk"))
	{
		if (i_val == 1)
			c_val_mbss[1] = "WPAPSK";
		else if (i_val == 2)
			c_val_mbss[1] = "WPA2PSK";
		else
			c_val_mbss[1] = "WPAPSKWPA2PSK";
	}
	fprintf(fp, "AuthMode=%s;%s\n", c_val_mbss[0], c_val_mbss[1]);

	//EncrypType (MBSSID used)
	i_encr = 0;  // None
	c_val_mbss[0] = "NONE";
	c_val_mbss[1] = "NONE";
	i_wep = auth_snapshot.wep_x;
	if ((i_auth == 0 && i_wep != 0) || i_auth == 1 || i_auth == 8) {
		i_encr = 1;  // WEP
		c_val_mbss[0] = "WEP";
	} else if (i_auth != 0) {
		p_str = auth_snapshot.crypto;
		if (!strcmp(p_str, "tkip")) {
			i_encr = 2;  // TKIP
			c_val_mbss[0] = "TKIP";
		} else if (!strcmp(p_str, "aes")) {
			i_encr = 3;  // AES
			c_val_mbss[0] = "AES";
		} else if (!strcmp(p_str, "tkip+aes")) {
			i_encr = 4;  // TKIP or AES
			c_val_mbss[0] = "TKIPAES";
		}
	}
	p_str = auth_snapshot.guest_auth_mode;
	if (!strcmp(p_str, "psk")) {
		p_str = auth_snapshot.guest_crypto;
		if (!strcmp(p_str, "tkip"))
			c_val_mbss[1] = "TKIP";
		else if (!strcmp(p_str, "aes"))
			c_val_mbss[1] = "AES";
		else if (!strcmp(p_str, "tkip+aes"))
			c_val_mbss[1] = "TKIPAES";
	}
	fprintf(fp, "EncrypType=%s;%s\n", c_val_mbss[0], c_val_mbss[1]);

	//Wapi
	for (i = 1; i <= 8; i++)
	fprintf(fp, "WapiPsk%d=\n", i);
	fprintf(fp, "WapiPskType=\n");
	fprintf(fp, "Wapiifname=\n");
	fprintf(fp, "WapiAsCertPath=\n");
	fprintf(fp, "WapiUserCertPath=\n");
	fprintf(fp, "WapiAsIpAddr=\n");
	fprintf(fp, "WapiAsPort=\n");

	// Mesh
	fprintf(fp, "MeshAutoLink=%d\n", 0);
	fprintf(fp, "MeshAuthMode=\n");
	fprintf(fp, "MeshEncrypType=\n");
	fprintf(fp, "MeshDefaultkey=%d\n", 0);
	fprintf(fp, "MeshWEPKEY=\n");
	fprintf(fp, "MeshWPAKEY=\n");
	fprintf(fp, "MeshId=\n");

	//RekeyInterval (MBSSID used, auto copy to all BSSID)
	p_str = "TIME";
	i_val = auth_snapshot.gtk_rekey;
	if (i_val == 0)
		p_str = "DISABLE";
	fprintf(fp, "RekeyMethod=%s\n", p_str);
	fprintf(fp, "RekeyInterval=%d\n", i_val);

	//PMKCachePeriod
	fprintf(fp, "PMKCachePeriod=%d\n", 10);

	//WPAPSK (checked auth snapshot)
	fprintf(fp, "WPAPSK%d=%s\n", 1, auth_snapshot.wpa_psk);
	fprintf(fp, "WPAPSK%d=%s\n", 2, auth_snapshot.guest_wpa_psk);
	for (i = 3; i <= 8; i++)
		fprintf(fp, "WPAPSK%d=%s\n", i, "");

	//DefaultKeyID (checked WEP snapshot)
	i_val = auth_snapshot.wep_key_index;
	fprintf(fp, "DefaultKeyID=%d\n", i_val);

	sprintf(list, "%s_key%d", prefix, i_val);
	{
		int key_status = 0;

		if (auth_snapshot.update_wep_key_type)
			key_status = nvram_wlan_set_int_status(
				is_aband, "key_type", auth_snapshot.wep_key_type);
		if (key_status != 0) {
			int primary_status = key_status;

			logmessage(LOGNAME,
				   "cannot publish Ralink WEP key type for %s (status=%d)",
				   list, primary_status);
			errno = primary_status;
			ralink_config_discard_atomic(&fp, temp_path);
			if (sku_transaction_active &&
			    ralink_config_symlink_transaction_rollback(&sku_transaction) != 0) {
				logmessage(LOGNAME,
					   "wireless SKU rollback after WEP key type update failure was incomplete (status=%d)",
					   errno ? errno : EIO);
			}
			errno = primary_status;
			return ralink_config_sensitive_clear_return(
				&auth_snapshot, sizeof(auth_snapshot), -1);
		}
	}

	//Key1Type(0 -> Hex, 1->Ascii)
	fprintf(fp, "Key%dType=%d\n", 1, auth_snapshot.wep_key_type);
	//Key1Str
	fprintf(fp, "Key%dStr%d=%s\n", 1, 1, auth_snapshot.wep_keys[0]);
	for (i = 2; i <= 8; i++)
		fprintf(fp, "Key%dStr%d=%s\n", 1, i, "");

	//Key2Type
	fprintf(fp, "Key%dType=%d\n", 2, auth_snapshot.wep_key_type);
	//Key2Str
	fprintf(fp, "Key%dStr%d=%s\n", 2, 1, auth_snapshot.wep_keys[1]);
	for (i = 2; i <= 8; i++)
		fprintf(fp, "Key%dStr%d=%s\n", 2, i, "");

	//Key3Type
	fprintf(fp, "Key%dType=%d\n", 3, auth_snapshot.wep_key_type);
	//Key3Str
	fprintf(fp, "Key%dStr%d=%s\n", 3, 1, auth_snapshot.wep_keys[2]);
	for (i = 2; i <= 8; i++)
		fprintf(fp, "Key%dStr%d=%s\n", 3, i, "");

	//Key4Type
	fprintf(fp, "Key%dType=%d\n", 4, auth_snapshot.wep_key_type);
	//Key4Str
	fprintf(fp, "Key%dStr%d=%s\n", 4, 1, auth_snapshot.wep_keys[3]);
	for (i = 2; i <= 8; i++)
		fprintf(fp, "Key%dStr%d=%s\n", 4, i, "");

	fprintf(fp, "HSCounter=%d\n", 0);

	//HT_RDG (checked snapshot, shared by both driver flags)
	fprintf(fp, "HT_HTC=%d\n", auth_snapshot.ht_rdg);
	fprintf(fp, "HT_RDG=%d\n", auth_snapshot.ht_rdg);

	//HT_LinkAdapt
	fprintf(fp, "HT_LinkAdapt=%d\n", 0);

	//HT_OpMode (checked snapshot with legacy Greenfield PHY-mode gate)
	fprintf(fp, "HT_OpMode=%d;%d\n",
		auth_snapshot.ht_opmode, auth_snapshot.ht_opmode);

	//HT_MpduDensity (checked snapshot; legacy range [0,7], fallback 5)
	fprintf(fp, "HT_MpduDensity=%d\n", auth_snapshot.ht_mpdu_density);

	// HT_EXTCHA
	i_HTBW_MAX = 1;
	if (!is_aband) {
		int i_EXTCHA_MAX = 0;
		
		if ((i_channel >= 0) && (i_channel <= 7))
			i_EXTCHA_MAX = 1;
		else if ((i_channel >= 8) && (i_channel <= 13))
			i_EXTCHA_MAX = ((i_channel_max - i_channel) < 4) ? 0 : 1;
		else
			i_HTBW_MAX = 0; // Ch14 force BW=20
		
		i_val = auth_snapshot.ht_extcha;
		if (i_val) i_val = 1;
		if (i_channel >= 1 && i_channel <= 4)
			i_val = 1;
		else if (i_val > i_EXTCHA_MAX)
			i_val = 0;
		
		fprintf(fp, "HT_EXTCHA=%d\n", i_val);
	} else {
		int i_EXTCHA = 1;
		
		if (i_channel != 0)
		{
			switch (i_channel)
			{
			case 36:
			case 44:
			case 52:
			case 60:
			case 100:
			case 108:
			case 116:
			case 124:
			case 132:
			case 149:
			case 157:
				i_EXTCHA = 1;
				break;
			case 40:
			case 48:
			case 56:
			case 64:
			case 104:
			case 112:
			case 120:
			case 128:
			case 136:
			case 153:
			case 161:
				i_EXTCHA = 0;
				break;
			default:
				i_HTBW_MAX = 0;
				break;
			}
		}
		fprintf(fp, "HT_EXTCHA=%d\n", i_EXTCHA);
	}

	//HT_BW
	i_val = auth_snapshot.ht_bw;
	if (i_val > 1) i_val = 1;
	if (i_HTBW_MAX == 0) i_val = 0;
	fprintf(fp, "HT_BW=%d\n", i_val);

	//HT_BSSCoexistence
	fprintf(fp, "HT_BSSCoexistence=%d\n", 0);

	//HT_BSSCoexAPCntThr
	fprintf(fp, "HT_BSSCoexAPCntThr=%d\n", 10);

	//HT_AutoBA (checked snapshot)
	fprintf(fp, "HT_AutoBA=%d;%d\n",
		auth_snapshot.ht_auto_ba, auth_snapshot.ht_auto_ba);

	//HT_BADecline
	fprintf(fp, "HT_BADecline=%d\n", 0);

	//HT_AMSDU
	i_val = auth_snapshot.ht_amsdu;
	fprintf(fp, "HT_AMSDU=%d;%d\n", i_val, i_val);

	//HT_BAWinSize (checked snapshot; range [1,256], fallback 256)
	fprintf(fp, "HT_BAWinSize=%d\n", auth_snapshot.ht_ba_win_size);

	//802.11KVR
	i_val = auth_snapshot.ht_80211kv;
	fprintf(fp, "RRMEnable=%d;%d\n", i_val,i_val);
	fprintf(fp, "WNMEnable=%d;%d\n", i_val,i_val);
	i_val = auth_snapshot.ht_80211r;
	#if defined (BOARD_MT7915_DBDC)
	/* Both DBDC profile slots use the same checked 802.11r setting. */
	fprintf(fp, "FtSupport=%d;%d\n", i_val, i_val);
	fprintf(fp, "FtOtd=0;0\n");
	fprintf(fp, "FtRic=1;1\n");
	#else
	fprintf(fp, "FtSupport=%d\n",i_val);
	fprintf(fp, "FtOtd=0\n");
	fprintf(fp, "FtRic=1\n");
	#endif

	//HT_GI
	fprintf(fp, "HT_GI=%d;%d\n", 1, 1);

	//HT_STBC (checked snapshot; raw 1/3 enable HT STBC)
	fprintf(fp, "HT_STBC=%d;%d\n",
		auth_snapshot.ht_stbc, auth_snapshot.ht_stbc);

	i_fphy[0] = calc_fixed_tx_mode(auth_snapshot.mcs_mode, is_aband, i_phy_mode, &i_val_mbss[0]);
	i_fphy[1] = calc_fixed_tx_mode(auth_snapshot.guest_mcs_mode, is_aband, i_phy_mode, &i_val_mbss[1]);

	//FixedTxMode (MBSSID used)
	fprintf(fp, "FixedTxMode=%d;%d\n", i_fphy[0], i_fphy[1]);

	//HT_MCS (MBSSID used), force AUTO for Main
	fprintf(fp, "HT_MCS=%d;%d\n", i_val_mbss[0], i_val_mbss[1]);

	//HT_TxStream
	fprintf(fp, "HT_TxStream=%d\n", i_stream_tx);

	//HT_RxStream
	fprintf(fp, "HT_RxStream=%d\n", i_stream_rx);

	//HT_PROTECT
	fprintf(fp, "HT_PROTECT=%d\n", 1);

	//HT_DisallowTKIP
	fprintf(fp, "HT_DisallowTKIP=%d\n", 0);

	//HT_LDPC (checked snapshot; raw 1/3 enable HT LDPC)
	fprintf(fp, "HT_LDPC=%d;%d\n",
		auth_snapshot.ht_ldpc, auth_snapshot.ht_ldpc);

#if BOARD_HAS_5G_11AC
	if (is_aband) {
		int i_VHTBW_MAX = 0;
		
		if (i_phy_mode == PHY_11VHT_N_A_MIXED || i_phy_mode == PHY_11VHT_N_MIXED || i_phy_mode == PHY_11AX_5G)
			i_VHTBW_MAX = 1;
		//VHT_BW
		i_val = auth_snapshot.ht_bw;
#if (USE_WID_5G==7615 && !defined (BOARD_MT7615_DBDC)) || (USE_WID_5G==7915 && !defined (BOARD_MT7915_DBDC))
		if (i_val == 3) //160Mhz
			fprintf(fp, "VHT_BW=%d\n", 2);
		else
#endif
		{
			i_val = (i_val > 1) ? 1 : 0;
			if (i_HTBW_MAX == 0 || i_VHTBW_MAX == 0) i_val = 0;
			fprintf(fp, "VHT_BW=%d\n", i_val);
		}
		
		//VHT_SGI
		fprintf(fp, "VHT_SGI=%d\n", 1);
		
		//VHT_BW_SIGNAL
		fprintf(fp, "VHT_BW_SIGNAL=%d\n", 0);
		
		//VHT_DisallowNonVHT
		fprintf(fp, "VHT_DisallowNonVHT=%d\n", 0);
		
		//VHT_LDPC (same checked selector; raw 2/3 enable VHT LDPC)
		fprintf(fp, "VHT_LDPC=%d\n", auth_snapshot.vht_ldpc);
		
		//VHT_STBC (same checked raw selector; raw 2/3 enable VHT STBC)
		fprintf(fp, "VHT_STBC=%d\n", auth_snapshot.vht_stbc);
	}
#endif

	//Wsc
	fprintf(fp, "WscConfMode=%d\n", 0);
	fprintf(fp, "WscConfStatus=%d\n", 2);
	fprintf(fp, "WscVendorPinCode=%s\n", auth_snapshot.wps_pin);
	fprintf(fp, "WscManufacturer=%s\n", BOARD_VENDOR_NAME);
	fprintf(fp, "WscModelName=%s\n", "WPS Router");
	fprintf(fp, "WscDeviceName=%s\n", "WPS Router");
	fprintf(fp, "WscModelNumber=%s\n", BOARD_NAME);
	fprintf(fp, "WscSerialNumber=%s\n", "00000000");
	fprintf(fp, "WscV2Support=%d\n", 1);

	// ITxBfEn (checked 5 GHz snapshot; positive txbf and txbf_en == 1)
	if (is_aband) {
		fprintf(fp, "ITxBfEn=%d\n", auth_snapshot.txbf_enabled);
		fprintf(fp, "ETxBfEnCond=%d\n", auth_snapshot.txbf_enabled);
		fprintf(fp, "ITxBfEnCond=%d\n", auth_snapshot.txbf_enabled);
	}

	//AccessPolicy0
	i_val = auth_snapshot.access_policy;
	fprintf(fp, "AccessPolicy%d=%d\n", 0, i_val);

	memcpy(list, auth_snapshot.mac_list, sizeof(list));

	//AccessControlList0
	fprintf(fp, "AccessControlList%d=%s\n", 0, list);

	//AccessPolicy1
	//AccessControlList1
	if (auth_snapshot.guest_macrule == 1)
	{
		fprintf(fp, "AccessPolicy%d=%d\n", 1, i_val);
		fprintf(fp, "AccessControlList%d=%s\n", 1, list);
	}
	else
	{
		fprintf(fp, "AccessPolicy%d=%d\n", 1, 0);
		fprintf(fp, "AccessControlList%d=%s\n", 1, "");
	}

	for (i = 2; i <= 8; i++) {
		fprintf(fp, "AccessPolicy%d=%d\n", i, 0);
		fprintf(fp, "AccessControlList%d=%s\n", i, "");
	}

	//WdsEnable
	i_wds = WDS_DISABLE_MODE;
	if (i_mode_x == 1 || i_mode_x == 2) {
		// WDS support only OPEN+NONE, OPEN+WEP, WPAPSK+TKIP, WPA2PSK+AES
		if ((i_auth == 0) || (i_auth == 2 && i_encr == 2) || (i_auth == 3 && i_encr == 3)) {
			int i_wds_lazy = (auth_snapshot.wds_apply == 0);
			if (i_mode_x == 2) {
				i_wds = (i_wds_lazy) ? WDS_LAZY_MODE : WDS_REPEATER_MODE;
			} else {
				i_wds = (i_wds_lazy) ? WDS_LAZY_MODE : WDS_BRIDGE_MODE;
			}
		}
	}
	fprintf(fp, "WdsEnable=%d\n", i_wds);

	//WdsPhyMode
	p_str = "HTMIX";
	if (!is_aband) {
		if (i_phy_mode == PHY_11B)
			p_str = "CCK";
		else if (i_phy_mode == PHY_11BG_MIXED || i_phy_mode == PHY_11G)
			p_str = "OFDM";
		else if ((i_phy_mode == PHY_11N) && auth_snapshot.ht_opmode)
			p_str = "GREENFIELD";
	} else {
		if (i_phy_mode == PHY_11A)
			p_str = "OFDM";
		else if ((i_phy_mode == PHY_11N_5G || i_phy_mode == PHY_11VHT_N_MIXED) && auth_snapshot.ht_opmode)
			p_str = "GREENFIELD";
	}
	fprintf(fp, "WdsPhyMode=%s;%s;%s;%s\n", p_str, p_str, p_str, p_str);

	//WdsEncrypType
	p_str = "NONE";
	if (i_auth == 0 && i_wep != 0)
		p_str = "WEP";
	else if (i_auth == 2 && i_encr == 2)
		p_str = "TKIP";
	else if (i_auth == 3 && i_encr == 3)
		p_str = "AES";
	fprintf(fp, "WdsEncrypType=%s;%s;%s;%s\n", p_str, p_str, p_str, p_str);

	//WdsList (checked auth snapshot)
	list[0] = '\0';
	if (i_wds == 2 || i_wds == 3)
		memcpy(list, auth_snapshot.wds_list, sizeof(list));
	fprintf(fp, "WdsList=%s\n", list);

	//WdsKey
	p_str = "";
	if (i_auth == 0 && i_wep != 0) {
		i_val = auth_snapshot.wep_key_index;
		fprintf(fp, "WdsDefaultKeyID=%d;%d;%d;%d\n", i_val, i_val, i_val, i_val);
		p_str = auth_snapshot.wep_keys[i_val - 1];
	} else if ((i_auth == 2 && i_encr == 2) || (i_auth == 3 && i_encr == 3)) {
		p_str = auth_snapshot.wpa_psk;
	}

	for (i = 0; i < 4; i++)
		fprintf(fp, "Wds%dKey=%s\n", i, p_str);

	// RADIUS
	fprintf(fp, "session_timeout_interval=%d\n", 0);

	if (i_auth == 5 || i_auth == 6 || i_auth == 7 || i_auth == 8)
	{
		fprintf(fp, "own_ip_addr=%s\n", auth_snapshot.own_ip_addr);
		fprintf(fp, "EAPifname=%s\n", IFNAME_BR);
		fprintf(fp, "PreAuthifname=%s\n", IFNAME_BR);
	}
	else
	{
		fprintf(fp, "own_ip_addr=%s\n", "");
		fprintf(fp, "EAPifname=%s\n", "");
		fprintf(fp, "PreAuthifname=%s\n", "");
	}

	//PreAuth (MBSSID used)
	fprintf(fp, "PreAuth=0;0\n");

	//IEEE8021X (MBSSID used)
	i_val = 0;
	if (i_auth == 8)
		i_val = 1;
	fprintf(fp, "IEEE8021X=%d;%d\n", i_val, 0);

	//RADIUS_Server (MBSSID used)
	p_str = auth_snapshot.radius_ipaddr;
	fprintf(fp, "RADIUS_Server=%s;%s\n", p_str, p_str);

	//RADIUS_Port (MBSSID used)
	i_val = auth_snapshot.radius_port;
	fprintf(fp, "RADIUS_Port=%d;%d\n", i_val, i_val);

	//RADIUS_Key
	p_str = auth_snapshot.radius_key;
	fprintf(fp, "RADIUS_Key%d=%s\n", 1, p_str);
	fprintf(fp, "RADIUS_Key%d=%s\n", 2, p_str);
	for (i = 3; i <= 8; i++)
		fprintf(fp, "RADIUS_Key%d=%s\n", i, "");

	//WiFiTest
	fprintf(fp, "WiFiTest=%d\n", 0);

	//TGnWifiTest
	fprintf(fp, "TGnWifiTest=%d\n", 0);

	//ApCliEnable
	i_val = 0;
	p_str = auth_snapshot.sta_ssid;
	if ((i_mode_x == 3 || i_mode_x == 4) && strlen(p_str) > 0)
		i_val = 1;
	if (auth_snapshot.sta_auto)
		i_val = 0;

	fprintf(fp, "ApCliEnable=%d\n", i_val);
	fprintf(fp, "ApCliSsid=%s\n", p_str);
	fprintf(fp, "ApCliBssid=\n");

	p_str = auth_snapshot.sta_auth_mode;
	if (!strcmp(p_str, "psk"))
	{
		if (auth_snapshot.sta_wpa_mode == 1)
			fprintf(fp, "ApCliAuthMode=%s\n", "WPAPSK");
		else
			fprintf(fp, "ApCliAuthMode=%s\n", "WPA2PSK");

		//EncrypType
		p_str = auth_snapshot.sta_crypto;
		if (!strcmp(p_str, "tkip"))
			fprintf(fp, "ApCliEncrypType=%s\n", "TKIP");
		else
			fprintf(fp, "ApCliEncrypType=%s\n", "AES");

		fprintf(fp, "ApCliWPAPSK=%s\n", auth_snapshot.sta_wpa_psk);
	}
	else
	{
		fprintf(fp, "ApCliAuthMode=%s\n", "OPEN");
		fprintf(fp, "ApCliEncrypType=%s\n", "NONE");
		fprintf(fp, "ApCliWPAPSK=%s\n", "");
	}

	fprintf(fp, "ApCliDefaultKeyID=%d\n", 0);
	for (i = 1; i <= 4; i++) {
		fprintf(fp, "ApCliKey%dType=%d\n", i, 0);
		fprintf(fp, "ApCliKey%dStr=\n", i);
	}

	//ApCliAPSDCapable (same WME-gated checked snapshot)
	fprintf(fp, "ApCliAPSDCapable=%d\n", auth_snapshot.apsd_capable);

	fprintf(fp, "ApCliMuMimoDlEnable=%d\n", 0);
	fprintf(fp, "ApCliMuMimoUlEnable=%d\n", 0);
	fprintf(fp, "ApCliMuOfdmaUlEnable=%d\n", 0);
	fprintf(fp, "ApCliMuOfdmaDlEnable=%d\n", 0);
	fprintf(fp, "ApCliWirelessMode=%d\n", i_phy_mode);
	//RadioOn
	fprintf(fp, "RadioOn=%d\n", 1);

	// IgmpSnEnable (internal IGMP Snooping; checked snapshot)
	i_val = auth_snapshot.igmp_sn_enable;
	fprintf(fp, "IgmpSnEnable=%d;%d\n", i_val, i_val);

	i_mphy = calc_mcast_tx_mode(auth_snapshot.mrate, is_aband, &i_mmcs);
	fprintf(fp, "McastPhyMode=%d\n", i_mphy);
	fprintf(fp, "McastMcs=%d\n", i_mmcs);

#if defined (USE_RT3352_MII)
	if (!is_aband) {
		fprintf(fp, "ExtEEPROM=%d\n", 1);
		if (mii_vlan_enabled) {
			fprintf(fp, "VLAN_ID=%d;%d\n", 1, INIC_GUEST_VLAN_VID);
			fprintf(fp, "VLAN_TAG=%d;%d\n", 0, 0);
			fprintf(fp, "VLAN_Priority=%d;%d\n", 0, 0);
			fprintf(fp, "SwitchRemoveTag=1;1;1;1;1;0;0\n"); // RT3352 embedded switch
		}
	}
#endif

	user_config_status = load_user_config(
		fp, "/etc/storage/wlan", (is_aband) ? "AP_5G.dat" : "AP.dat", NULL);
	if (user_config_status != 0) {
		int primary_status = user_config_status;
		errno = primary_status;
		logmessage(LOGNAME,
			   "cannot append stored wireless configuration (status=%d)",
			   primary_status);
		ralink_config_discard_atomic(&fp, temp_path);
		if (sku_transaction_active &&
		    ralink_config_symlink_transaction_rollback(&sku_transaction) != 0) {
			logmessage(LOGNAME,
				   "wireless SKU rollback after config input failure was incomplete (status=%d)",
				   errno ? errno : EIO);
		}
		errno = primary_status;
		return ralink_config_sensitive_clear_return(
			&auth_snapshot, sizeof(auth_snapshot), -1);
	}

	if (ralink_config_publish_atomic(&fp, temp_path, dat_file) < 0) {
		int primary_status = errno ? errno : EIO;

		if (temp_path[0] != '\0') {
			logmessage(LOGNAME, "Failed to publish wireless configuration %s", dat_file);
			if (sku_transaction_active &&
			    ralink_config_symlink_transaction_rollback(&sku_transaction) != 0) {
				logmessage(LOGNAME,
					   "wireless SKU rollback after config publication failure was incomplete (status=%d)",
					   errno ? errno : EIO);
			}
		} else {
			/*
			 * rename() already published the .dat file. Keep the SKU link
			 * on the same generation even though directory durability is
			 * unconfirmed; never roll back only one side of the pair.
			 */
			logmessage(LOGNAME,
				   "wireless config %s is visible but parent directory durability is unconfirmed (status=%d)",
				   dat_file, primary_status);
			if (sku_transaction_active &&
			    ralink_config_symlink_transaction_commit(&sku_transaction) != 0) {
				logmessage(LOGNAME,
					   "wireless SKU link is visible but directory durability is unconfirmed (status=%d)",
					   errno ? errno : EIO);
			}
		}
		errno = primary_status;
		return ralink_config_sensitive_clear_return(
			&auth_snapshot, sizeof(auth_snapshot), -1);
	}

	if (sku_transaction_active &&
	    ralink_config_symlink_transaction_commit(&sku_transaction) != 0) {
		/* Do not roll back only the SKU link after the .dat rename succeeded. */
		int primary_status = errno ? errno : EIO;
		logmessage(LOGNAME,
			   "wireless config and SKU link published but directory durability is unconfirmed (status=%d)",
			   primary_status);
		errno = primary_status;
		return ralink_config_sensitive_clear_return(
			&auth_snapshot, sizeof(auth_snapshot), -1);
	}
	return ralink_config_sensitive_clear_return(
		&auth_snapshot, sizeof(auth_snapshot), 0);
}

int
gen_ralink_config_2g(int disable_autoscan)
{
	return gen_ralink_config(BOARD_2G_AS_WSOC, 0, disable_autoscan);
}

int
gen_ralink_config_5g(int disable_autoscan)
{
#if BOARD_HAS_5G_RADIO
	return gen_ralink_config(BOARD_5G_IN_SOC, 1, disable_autoscan);
#else
	return -1;
#endif
}

static int
wl_ioctl(const char *ifname, int cmd, struct iwreq *pwrq)
{
	int ret = 0;
	int s;
	int socket_errno;
	int ioctl_errno = 0;
	int close_ret;
	int close_errno = 0;
	size_t ifname_len;

	if (!ifname || !pwrq)
		return -1;
	ifname_len = strnlen(ifname, IFNAMSIZ);
	if (ifname_len == 0 || ifname_len >= IFNAMSIZ)
		return -1;

	/* open socket to kernel */
	if ((s = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
		socket_errno = errno;
		perror("socket");
		return wireless_ioctl_error_status(socket_errno);
	}

	/* do it */
	memset(pwrq->ifr_name, 0, sizeof(pwrq->ifr_name));
	memcpy(pwrq->ifr_name, ifname, ifname_len);
	ret = ioctl(s, cmd, pwrq);
	if (ret < 0) {
		ioctl_errno = errno;
		perror(pwrq->ifr_name);
	}

	/* cleanup: do not retry close() after an error on Linux. */
	close_ret = close(s);
	if (close_ret < 0) {
		close_errno = errno;
		perror("close wireless ioctl socket");
	}

	return wireless_ioctl_status(ret, ioctl_errno, close_ret, close_errno);
}

int
get_apcli_connected_status(const char *ifname, int *connected)
{
	struct iwreq wrq;
	int ioctl_status, status;
	size_t ifname_len;

	if (!connected)
		return EINVAL;
	*connected = 0;
	if (!ifname)
		return EINVAL;
	ifname_len = strnlen(ifname, IFNAMSIZ);
	if (ifname_len == 0 || ifname_len >= IFNAMSIZ)
		return EINVAL;

	memset(&wrq, 0, sizeof(struct iwreq));
	wrq.u.ap_addr.sa_family = ARPHRD_ETHER;
	ioctl_status = wl_ioctl(ifname, SIOCGIWAP, &wrq);
	status = wireless_apcli_connected_status(
		ioctl_status,
		(const unsigned char *)wrq.u.ap_addr.sa_data,
		6, connected);
	if (status != 0)
		errno = status;
	else
		errno = 0;
	return status;
}


int
get_apcli_connected(const char *ifname)
{
	int connected = 0;
	int status;

	status = get_apcli_connected_status(ifname, &connected);
	if (status != 0) {
		errno = status;
		return 0;
	}
	return connected;
}
