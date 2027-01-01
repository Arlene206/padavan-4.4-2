#ifndef PADAVAN_WAN_DNS_STATIC_SNAPSHOT_POLICY_H
#define PADAVAN_WAN_DNS_STATIC_SNAPSHOT_POLICY_H

#include <errno.h>
#include <stdio.h>
#include <string.h>

#include "wan_nvram_status_policy.h"
#include "wan_ipv4_startup_snapshot_policy.h"
#if defined(USE_USB_SUPPORT)
#include <usb_modem_wan_policy.h>
#endif

/*
 * DNS mode and its selector inputs are one WAN configuration generation.
 * Reading modem ownership, protocol and dnsenable_x in separate NVRAM calls
 * can classify an old wired WAN and apply the DNS policy for a newer modem
 * or vice versa. Keep all required reads inside one transaction.
 */
static inline int
wan_dns_static_snapshot_read_with(
	int unit,
	int pppoe_proto, int pptp_proto, int l2tp_proto,
	int dhcp_proto, int static_proto,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction,
	void *context,
	int *is_static)
{
	char proto_name[64], dns_enabled_name[64];
	char proto_text[32], dns_enabled_text[16];
	int length, status, api_result, saved_errno, end_status;
	int wan_proto = 0, dns_enabled = 0;
	int candidate_is_static = 0;
#if defined(USE_USB_SUPPORT)
	char modem_dev_name[64], modem_dev_text[32], modem_dnsa_text[16];
	int modem_devnum = 0;
#endif

	if (!is_static)
		return EINVAL;
	*is_static = 0;
	if (unit < 0 || !begin_transaction || !get_value ||
	    !end_transaction)
		return EINVAL;

#if defined(USE_USB_SUPPORT)
	length = snprintf(modem_dev_name, sizeof(modem_dev_name),
			  "wan%d_modem_dev", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(modem_dev_name))
		return ENAMETOOLONG;
#endif
	length = snprintf(proto_name, sizeof(proto_name), "wan%d_proto", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(proto_name))
		return ENAMETOOLONG;
	length = snprintf(dns_enabled_name, sizeof(dns_enabled_name),
			  "wan%d_dnsenable_x", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(dns_enabled_name))
		return ENAMETOOLONG;

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

#if defined(USE_USB_SUPPORT)
	status = rc_wan_nvram_copy_value(
		get_value, context, modem_dev_name,
		modem_dev_text, sizeof(modem_dev_text));
	if (status == 0)
		status = usb_modem_wan_parse_devnum_status(
			1, 0, modem_dev_text, &modem_devnum);
	if (status == 0 && modem_devnum != 0) {
		/* Preserve nvram_match("modem_dnsa", "0") false-on-missing semantics. */
		status = rc_wan_nvram_copy_value(
			get_value, context, "modem_dnsa",
			modem_dnsa_text, sizeof(modem_dnsa_text));
		if (status == 0)
			candidate_is_static = (strcmp(modem_dnsa_text, "0") == 0);
	} else
#endif
	if (status == 0) {
		status = rc_wan_nvram_copy_value(
			get_value, context, proto_name,
			proto_text, sizeof(proto_text));
		if (status == 0)
			status = wan_ipv4_startup_protocol_parse(
				proto_text, pppoe_proto, pptp_proto, l2tp_proto,
				dhcp_proto, static_proto, &wan_proto);
		if (status == 0 && wan_proto == static_proto) {
			candidate_is_static = 1;
		} else if (status == 0) {
			status = rc_wan_nvram_copy_value(
				get_value, context, dns_enabled_name,
				dns_enabled_text, sizeof(dns_enabled_text));
			if (status == 0)
				status = rc_wan_nvram_parse_int_value(
					dns_enabled_text, &dns_enabled);
			if (status == 0)
				candidate_is_static = (dns_enabled < 1);
		}
	}

	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;

	if (status == 0)
		*is_static = candidate_is_static;
	else
		*is_static = 0;
	return status;
}

#endif /* PADAVAN_WAN_DNS_STATIC_SNAPSHOT_POLICY_H */
