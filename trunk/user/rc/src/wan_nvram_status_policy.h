#ifndef PADAVAN_WAN_NVRAM_STATUS_POLICY_H
#define PADAVAN_WAN_NVRAM_STATUS_POLICY_H

#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* NVRAM APIs use 0/-1 and report the concrete failure through errno. */
static int
rc_wan_nvram_write_status(int api_result, int saved_errno)
{
	if (api_result == 0)
		return 0;
	return saved_errno > 0 ? saved_errno : EIO;
}


/* Checked NVRAM reads distinguish an absent key from a backend failure. */
static int
rc_wan_nvram_read_status(int api_result, int saved_errno)
{
	if (api_result == 0 || api_result == 1)
		return 0;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	return EIO;
}

/*
 * Match a successfully read NVRAM string exactly. The caller supplies an
 * empty value for a missing key to preserve nvram_match()'s false default.
 */
static inline int
rc_wan_nvram_match_status(int read_status, const char *value,
			  const char *expected, int *matches)
{
	if (!matches || !expected)
		return EINVAL;
	*matches = 0;
	if (read_status != 0)
		return read_status;
	if (!value)
		return EIO;
	*matches = (strcmp(value, expected) == 0);
	return 0;
}

/* Do not collapse an unreadable MAN interface into a non-WISP result. */
static inline int
rc_wan_nvram_wisp_active_status(int read_status, int validation_status,
				int is_wisp, int *active)
{
	if (!active)
		return EINVAL;
	*active = 0;
	if (read_status != 0)
		return read_status;
	if (validation_status != 0)
		return validation_status;
	*active = (is_wisp != 0);
	return 0;
}

/*
 * DHCP renew callbacks must not use the MAN NVRAM namespace when WAN protocol
 * identity is unreadable. A confirmed modem interface always uses its WAN
 * unit namespace and does not require a PPP protocol lookup.
 */
static inline int
rc_wan_nvram_dhcp_manual_status(int modem_status, int modem_unit_id,
				int protocol_status, int manual_protocol,
				int *is_manual)
{
	if (!is_manual)
		return EINVAL;
	*is_manual = 0;
	if (modem_status != 0)
		return modem_status;
	if (modem_unit_id != 0)
		return 0;
	if (protocol_status != 0)
		return protocol_status;
	*is_manual = (manual_protocol != 0);
	return 0;
}


/*
 * WAN DHCP deconfig must use one checked protocol sample for both MAN
 * classification and underlay preservation. A read failure is conservative:
 * keep the address and route rather than tearing down an unknown PPP underlay.
 */
static inline int
rc_wan_nvram_manual_underlay_required(
	int protocol_status, int is_usbnet, int wan_proto,
	int pppoe_proto, int pptp_proto, int l2tp_proto)
{
	if (protocol_status != 0)
		return 1;
	if (is_usbnet)
		return 0;
	return wan_proto == pppoe_proto ||
		wan_proto == pptp_proto ||
		wan_proto == l2tp_proto;
}


/* Parse one complete decimal integer without atoi() overflow/prefix loss. */
static inline int
rc_wan_nvram_parse_int_value(const char *text, int *value)
{
	char *end;
	long parsed;

	if (!text || !value)
		return EINVAL;

	end = (char *)text;
	while (*end && isspace((unsigned char)*end))
		++end;
	if (!*end) {
		/* Preserve atoi()'s zero result for empty/whitespace NVRAM values. */
		*value = 0;
		return 0;
	}

	errno = 0;
	parsed = strtol(text, &end, 10);
	if (end == text)
		return EINVAL;
	if (errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX)
		return ERANGE;
	while (*end && isspace((unsigned char)*end))
		++end;
	if (*end)
		return EINVAL;

	*value = (int)parsed;
	return 0;
}

/*
 * Parse a transactionally copied integer tuple. Do not expose a partially
 * decoded configuration when one member is malformed or overflows.
 */
/*
 * VPN DNS policy is a strict three-state selector: 0 disables pushed DNS,
 * 1 adds it to WAN DNS, and 2 replaces WAN DNS when at least one VPN server
 * is usable. Unlike legacy selectors, out-of-range values must not silently
 * fall back to another mode.
 */
static inline int
rc_wan_nvram_vpn_dns_mode_status(int read_status, int configured_mode,
				 int *effective_mode)
{
	if (!effective_mode)
		return EINVAL;
	if (read_status != 0)
		return read_status;
	if (configured_mode < 0 || configured_mode > 2)
		return EINVAL;

	*effective_mode = configured_mode;
	return 0;
}


/*
 * PPPoE physical-interface setup has three documented selector states:
 * 0 leaves the WAN underlay automatic, 1 configures a static MAN endpoint,
 * and 2 uses the ZCIP MAN path. Do not treat unknown NVRAM values as mode 0.
 */
static inline int
rc_wan_nvram_pppoe_manual_mode_status(int read_status, int configured_mode,
                                      int *effective_mode)
{
	if (!effective_mode)
		return EINVAL;
	if (read_status != 0)
		return read_status;
	if (configured_mode < 0 || configured_mode > 2)
		return EINVAL;

	*effective_mode = configured_mode;
	return 0;
}


/*
 * The WAN UI exposes 0/1 as legacy auth modes and 2..7 as EAP methods.
 * Reject malformed selectors instead of silently bypassing configured auth.
 */
static inline int
rc_wan_nvram_auth_mode_status(int read_status, int configured_mode,
                               int *effective_mode)
{
	if (!effective_mode)
		return EINVAL;
	if (read_status != 0)
		return read_status;
	if (configured_mode < 0 || configured_mode > 7)
		return EINVAL;

	*effective_mode = configured_mode;
	return 0;
}


static inline int
rc_wan_nvram_parse_int_snapshot(const char *const *texts,
				unsigned int count, int *values)
{
	unsigned int i, j;
	int status;

	if (!texts || count == 0 || !values)
		return EINVAL;
	for (i = 0; i < count; ++i)
		values[i] = 0;

	for (i = 0; i < count; ++i) {
		status = rc_wan_nvram_parse_int_value(texts[i], &values[i]);
		if (status != 0) {
			for (j = 0; j < count; ++j)
				values[j] = 0;
			return status;
		}
	}

	return 0;
}

/*
 * nvram_get_checked() returns 0 for a missing key and -1 for a backend error.
 * Keep those states distinct while retaining the caller's legacy default.
 */
static inline int
rc_wan_nvram_read_int_status(int api_result, int saved_errno,
			     const char *text, int missing_value, int *value)
{
	int status;

	if (!value)
		return EINVAL;
	status = rc_wan_nvram_read_status(api_result, saved_errno);
	if (status != 0)
		return status;
	if (api_result == 0) {
		*value = missing_value;
		return 0;
	}
	if (!text)
		return EIO;

	return rc_wan_nvram_parse_int_value(text, value);
}

/*
 * The WAN IPv6 interface selector defaults to zero (PPP) when absent.
 * Preserve that default while keeping malformed/backend failures distinct.
 */
static inline int
rc_wan_nvram_ipv6_if_ppp_status(int api_result, int saved_errno,
				const char *text, int *is_ppp)
{
	int mode = 0;
	int status;

	if (!is_ppp)
		return EINVAL;
	*is_ppp = -1;
	status = rc_wan_nvram_read_int_status(api_result, saved_errno,
					      text, 0, &mode);
	if (status != 0)
		return status;
	*is_ppp = (mode == 0);
	return 0;
}

/*
 * Normalize a successfully read integer setting to its supported domain.
 * Read errors are returned unchanged; only readable out-of-range values use
 * the caller's historical fallback.
 */
static inline int
rc_wan_nvram_int_range_status(int read_status, int value,
			      int minimum, int maximum, int fallback,
			      int *normalized)
{
	if (!normalized || minimum > maximum ||
	    fallback < minimum || fallback > maximum)
		return EINVAL;
	if (read_status != 0)
		return read_status;

	if (value < minimum || value > maximum)
		value = fallback;
	*normalized = value;
	return 0;
}

/*
 * Checked counterpart of nvram_safe_get_int(). Preserve its historic
 * atoi()+range-fallback behavior for present or missing values, but do not
 * turn a failed NVRAM open/read/close into an ordinary zero/default.
 */
static inline int
rc_wan_nvram_legacy_int_range_status(int api_result, int saved_errno,
                                     const char *text, int minimum,
                                     int maximum, int fallback,
                                     int *normalized)
{
    int status, configured_value = 0;
    int parse_errno, previous_errno;
    char *end;
    long parsed;

    if (!normalized || minimum > maximum ||
        fallback < minimum || fallback > maximum)
        return EINVAL;

    status = rc_wan_nvram_read_status(api_result, saved_errno);
    if (status != 0)
        return status;

    if (api_result == 1) {
        if (!text)
            return EIO;

        previous_errno = errno;
        errno = 0;
        end = (char *)text;
        parsed = strtol(text, &end, 10);
        parse_errno = errno;
        errno = previous_errno;

        /* Match atoi() for non-numeric and numeric-prefix values. */
        if (end == text)
            configured_value = 0;
        else if (parse_errno == ERANGE ||
                 parsed < INT_MIN || parsed > INT_MAX)
            configured_value = fallback;
        else
            configured_value = (int)parsed;
    }

    return rc_wan_nvram_int_range_status(
        0, configured_value, minimum, maximum, fallback, normalized);
}



/*
 * Transport selection affects both the PPP/NDIS stop path and interface
 * identity. Never map an NVRAM backend error to the legacy RAS default.
 */
static inline int
rc_wan_nvram_modem_is_ndis_status(int read_status, int modem_type,
				  int *is_ndis)
{
	if (!is_ndis)
		return EINVAL;
	if (read_status != 0)
		return read_status;
	*is_ndis = (modem_type == 3);
	return 0;
}


typedef int (*rc_wan_nvram_get_fn)(void *context,
					 const char *param_name,
					 char **value);

/*
 * Copy a cache-backed or caller-owned string into stable storage before an
 * NVRAM write can invalidate the source. A missing value is an empty string;
 * never truncate a value into a different network address or identifier.
 */
static inline int
rc_wan_nvram_copy_text(const char *source, char *destination,
		       size_t destination_size)
{
	size_t length;

	if (!destination || destination_size == 0)
		return EINVAL;
	if (!source)
		source = "";

	length = strlen(source);
	if (length >= destination_size) {
		destination[0] = '\0';
		return ENAMETOOLONG;
	}

	memmove(destination, source, length + 1);
	return 0;
}


/*
 * Reproduce mac_conv() formatting and fallback markers for a 12-character
 * custom WAN MAC. Historical behavior does not validate hexadecimal digits;
 * keep that compatibility while avoiding a lossy NVRAM read at the call site.
 */
static inline int
rc_wan_nvram_format_mac_override(const char *source, char *destination,
				 size_t destination_size)
{
	size_t i, output_index;
	int all_zero = 1, all_ff = 1;

	if (!destination || destination_size == 0)
		return EINVAL;
	destination[0] = '\0';
	if (!source || strlen(source) != 12)
		return 0;
	if (destination_size < 18)
		return ENAMETOOLONG;

	for (i = 0, output_index = 0; i < 12; ++i) {
		if (i != 0 && (i % 2) == 0)
			destination[output_index++] = ':';
		destination[output_index++] = source[i];
		if (source[i] != '0')
			all_zero = 0;
		if (toupper((unsigned char)source[i]) != 'F')
			all_ff = 0;
	}
	destination[output_index] = '\0';
	if (all_zero || all_ff)
		destination[0] = '\0';

	return 0;
}


/*
 * Copy one checked value before the next cache-backed NVRAM read. A missing
 * key is an empty setting; a backend failure or truncation is never hidden.
 * Callers that need a coherent tuple must hold a transaction around the reads.
 */
static inline int
rc_wan_nvram_copy_value(rc_wan_nvram_get_fn get_value, void *context,
			const char *param_name, char *destination,
			size_t destination_size)
{
	char *source = NULL;
	size_t length;
	int read_result, saved_errno, status;

	if (!get_value || !param_name || !param_name[0] ||
	    !destination || destination_size == 0)
		return EINVAL;
	destination[0] = '\0';

	errno = 0;
	read_result = get_value(context, param_name, &source);
	saved_errno = errno;
	status = rc_wan_nvram_read_status(read_result, saved_errno);
	if (status != 0)
		return status;
	if (read_result == 0)
		source = "";
	else if (!source)
		return EIO;

	length = strlen(source);
	if (length >= destination_size)
		return ENAMETOOLONG;
	memcpy(destination, source, length + 1);
	return 0;
}



typedef int (*rc_wan_nvram_get_owned_fn)(void *context,
					 const char *param_name,
					 char **value, int *present);
typedef int (*rc_wan_nvram_set_default_fn)(void *context,
					   const char *param_name,
					   const char *value);

/*
 * Seed one WAN default only when its unit-specific override is truly absent.
 * Get callbacks return an owned value (or NULL when absent) and an errno-style
 * status. This avoids lossy nvram_get() and protects cache-backed values until
 * the setter consumes them.
 */
static inline int
rc_wan_nvram_copy_missing_default(rc_wan_nvram_get_owned_fn get_owned,
				  rc_wan_nvram_set_default_fn set_default,
				  void *context, const char *target_name,
				  const char *source_name,
				  const char *fallback)
{
	char *target_value = NULL;
	char *source_value = NULL;
	const char *value;
	int present = 0;
	int status;

	if (!get_owned || !set_default || !target_name || !target_name[0] ||
	    !source_name || !source_name[0])
		return EINVAL;

	status = get_owned(context, target_name, &target_value, &present);
	if (status != 0)
		goto done;
	if (present != 0 && present != 1) {
		status = EIO;
		goto done;
	}
	if (present == 1) {
		status = target_value ? 0 : EIO;
		goto done;
	}
	if (target_value) {
		status = EIO;
		goto done;
	}

	present = 0;
	status = get_owned(context, source_name, &source_value, &present);
	if (status != 0)
		goto done;
	if (present != 0 && present != 1) {
		status = EIO;
		goto done;
	}
	if (present == 1) {
		if (!source_value) {
			status = EIO;
			goto done;
		}
		value = source_value;
	} else {
		if (source_value) {
			status = EIO;
			goto done;
		}
		value = fallback ? fallback : "";
	}

	status = set_default(context, target_name, value);

done:
	free(target_value);
	free(source_value);
	return status;
}

typedef int (*rc_wan_nvram_transaction_fn)(void *context);

struct rc_wan_nvram_snapshot_field {
	const char *param_name;
	char *destination;
	size_t destination_size;
};

/*
 * Read a bounded configuration tuple while one transaction is held.
 * Validate every field before opening the lock, copy each cache-backed value
 * before the next read, release the lock after the first read error, and
 * invalidate the whole tuple if either reading or closing fails.
 */
static inline int
rc_wan_nvram_copy_snapshot(const struct rc_wan_nvram_snapshot_field *fields,
			   unsigned int count,
			   rc_wan_nvram_transaction_fn begin_transaction,
			   rc_wan_nvram_get_fn get_value,
			   rc_wan_nvram_transaction_fn end_transaction,
			   void *context)
{
	unsigned int i;
	int api_result, saved_errno, status, end_status;

	if (!fields || count == 0 || !begin_transaction || !get_value ||
	    !end_transaction)
		return EINVAL;
	for (i = 0; i < count; ++i) {
		if (!fields[i].param_name || !fields[i].param_name[0] ||
		    !fields[i].destination || fields[i].destination_size == 0)
			return EINVAL;
	}
	for (i = 0; i < count; ++i)
		fields[i].destination[0] = '\0';

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		return status;

	status = 0;
	for (i = 0; i < count; ++i) {
		status = rc_wan_nvram_copy_value(
			get_value, context, fields[i].param_name,
			fields[i].destination, fields[i].destination_size);
		if (status != 0)
			break;
	}

	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;

	if (status != 0) {
		for (i = 0; i < count; ++i)
			fields[i].destination[0] = '\0';
	}
	return status;
}


/*
 * WAN teardown decisions span modem identity, manual/transport interfaces,
 * IPTV DHCP identity and protocol selection. Read them under one NVRAM
 * transaction so a configuration writer cannot interleave generations.
 */
#define RC_WAN_TEARDOWN_MODEM_TEXT_SIZE 32
#define RC_WAN_TEARDOWN_IFNAME_SIZE 16
#define RC_WAN_TEARDOWN_VIPTV_IFNAME_SIZE 24
#define RC_WAN_TEARDOWN_PROTO_TEXT_SIZE 32

struct rc_wan_nvram_wan_teardown_snapshot {
	char modem_dev[RC_WAN_TEARDOWN_MODEM_TEXT_SIZE];
	char modem_type[RC_WAN_TEARDOWN_MODEM_TEXT_SIZE];
	char manual_ifname[RC_WAN_TEARDOWN_IFNAME_SIZE];
	char transport_ifname[RC_WAN_TEARDOWN_IFNAME_SIZE];
	char viptv_ifname[RC_WAN_TEARDOWN_VIPTV_IFNAME_SIZE];
	char proto[RC_WAN_TEARDOWN_PROTO_TEXT_SIZE];
};

static inline int
rc_wan_nvram_wan_teardown_snapshot_read_with(
	int unit, struct rc_wan_nvram_wan_teardown_snapshot *snapshot,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context)
{
	struct rc_wan_nvram_wan_teardown_snapshot candidate;
	struct rc_wan_nvram_snapshot_field fields[6];
	char modem_dev_name[32], manual_ifname_name[32];
	char transport_ifname_name[32], proto_name[32];
	int length, status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if (unit < 0 || !begin_transaction || !get_value ||
	    !end_transaction)
		return EINVAL;

	length = snprintf(modem_dev_name, sizeof(modem_dev_name),
			  "wan%d_modem_dev", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(modem_dev_name))
		return ENAMETOOLONG;
	length = snprintf(manual_ifname_name, sizeof(manual_ifname_name),
			  "wan%d_ifname", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(manual_ifname_name))
		return ENAMETOOLONG;
	length = snprintf(transport_ifname_name, sizeof(transport_ifname_name),
			  "wan%d_ifname_t", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(transport_ifname_name))
		return ENAMETOOLONG;
	length = snprintf(proto_name, sizeof(proto_name), "wan%d_proto", unit);
	if (length < 0)
		return errno > 0 ? errno : EIO;
	if ((size_t)length >= sizeof(proto_name))
		return ENAMETOOLONG;

	memset(&candidate, 0, sizeof(candidate));
	fields[0].param_name = modem_dev_name;
	fields[0].destination = candidate.modem_dev;
	fields[0].destination_size = sizeof(candidate.modem_dev);
	fields[1].param_name = "modem_type";
	fields[1].destination = candidate.modem_type;
	fields[1].destination_size = sizeof(candidate.modem_type);
	fields[2].param_name = manual_ifname_name;
	fields[2].destination = candidate.manual_ifname;
	fields[2].destination_size = sizeof(candidate.manual_ifname);
	fields[3].param_name = transport_ifname_name;
	fields[3].destination = candidate.transport_ifname;
	fields[3].destination_size = sizeof(candidate.transport_ifname);
	fields[4].param_name = "viptv_ifname";
	fields[4].destination = candidate.viptv_ifname;
	fields[4].destination_size = sizeof(candidate.viptv_ifname);
	fields[5].param_name = proto_name;
	fields[5].destination = candidate.proto;
	fields[5].destination_size = sizeof(candidate.proto);

	status = rc_wan_nvram_copy_snapshot(
		fields, (unsigned int)(sizeof(fields) / sizeof(fields[0])),
		begin_transaction, get_value, end_transaction, context);
	if (status != 0)
		return status;
	*snapshot = candidate;
	return 0;
}


#define RC_WAN_UDHCPC_OPTION_TEXT_SIZE 256

struct rc_wan_udhcpc_option_snapshot {
	char hostname[RC_WAN_UDHCPC_OPTION_TEXT_SIZE];
	char vendor_class[RC_WAN_UDHCPC_OPTION_TEXT_SIZE];
	int request_dynamic_routes;
	int request_6rd_options;
};

/*
 * Hostname, vendor class, dynamic-route request and optional IPv6 service
 * selector are one DHCP startup decision. When IPv6 is not built, pass a
 * NULL selector name and preserve the three-field IPv4-only snapshot.
 */
static inline int
rc_wan_udhcpc_option_snapshot_read_with(
	const char *hostname_param_name, const char *vendor_class_param_name,
	const char *dynamic_routes_param_name, const char *ipv6_service_param_name,
	struct rc_wan_udhcpc_option_snapshot *snapshot,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context)
{
	char dynamic_routes_text[RC_WAN_UDHCPC_OPTION_TEXT_SIZE];
	char ipv6_service_text[RC_WAN_UDHCPC_OPTION_TEXT_SIZE] = {0};
	struct rc_wan_nvram_snapshot_field fields[4];
	unsigned int field_count = 3U;
	int request_dynamic_routes, request_6rd_options = 0, status;

	if (!snapshot)
		return EINVAL;
	memset(snapshot, 0, sizeof(*snapshot));
	if (!hostname_param_name || !hostname_param_name[0] ||
	    !vendor_class_param_name || !vendor_class_param_name[0] ||
	    !dynamic_routes_param_name || !dynamic_routes_param_name[0] ||
	    strcmp(hostname_param_name, vendor_class_param_name) == 0 ||
	    strcmp(hostname_param_name, dynamic_routes_param_name) == 0 ||
	    strcmp(vendor_class_param_name, dynamic_routes_param_name) == 0)
		return EINVAL;
	if (ipv6_service_param_name &&
	    (!ipv6_service_param_name[0] ||
	     strcmp(ipv6_service_param_name, hostname_param_name) == 0 ||
	     strcmp(ipv6_service_param_name, vendor_class_param_name) == 0 ||
	     strcmp(ipv6_service_param_name, dynamic_routes_param_name) == 0))
		return EINVAL;

	fields[0].param_name = hostname_param_name;
	fields[0].destination = snapshot->hostname;
	fields[0].destination_size = sizeof(snapshot->hostname);
	fields[1].param_name = vendor_class_param_name;
	fields[1].destination = snapshot->vendor_class;
	fields[1].destination_size = sizeof(snapshot->vendor_class);
	fields[2].param_name = dynamic_routes_param_name;
	fields[2].destination = dynamic_routes_text;
	fields[2].destination_size = sizeof(dynamic_routes_text);
	if (ipv6_service_param_name) {
		fields[3].param_name = ipv6_service_param_name;
		fields[3].destination = ipv6_service_text;
		fields[3].destination_size = sizeof(ipv6_service_text);
		field_count = 4U;
	}

	status = rc_wan_nvram_copy_snapshot(
		fields, field_count, begin_transaction, get_value, end_transaction, context);
	if (status != 0)
		return status;

	status = rc_wan_nvram_match_status(
		0, dynamic_routes_text, "1", &request_dynamic_routes);
	if (status == 0 && ipv6_service_param_name)
		status = rc_wan_nvram_match_status(
			0, ipv6_service_text, "6rd", &request_6rd_options);
	if (status != 0) {
		memset(snapshot, 0, sizeof(*snapshot));
		return status;
	}
	snapshot->request_dynamic_routes = request_dynamic_routes;
	snapshot->request_6rd_options = request_6rd_options;
	return 0;
}


/*
 * Decode an integer member only after its complete tuple has been copied.
 * A malformed or overflowing member invalidates every copied field, because
 * the remaining strings must never be consumed without their numeric peer.
 */
static inline int
rc_wan_nvram_parse_snapshot_int_field(
	const struct rc_wan_nvram_snapshot_field *fields,
	unsigned int count, unsigned int field_index, int *value)
{
	unsigned int i;
	int status;

	if (!fields || count == 0 || field_index >= count || !value)
		return EINVAL;
	for (i = 0; i < count; ++i) {
		if (!fields[i].param_name || !fields[i].destination ||
		    fields[i].destination_size == 0)
			return EINVAL;
	}

	*value = 0;
	status = rc_wan_nvram_parse_int_value(
		fields[field_index].destination, value);
	if (status != 0) {
		for (i = 0; i < count; ++i)
			fields[i].destination[0] = '\0';
		*value = 0;
	}
	return status;
}


typedef int (*rc_wan_nvram_set_fn)(void *context,
				       const char *param_name,
				       const char *value, int is_temp);

struct rc_wan_nvram_param_stage {
	const char *source_name;
	const char *target_name;
	char *source_value;
	size_t source_value_size;
	char *previous_value;
	size_t previous_value_size;
	int previous_present;
};

/*
 * Copy a small related group of shared WAN values into per-unit keys while
 * one NVRAM transaction excludes concurrent UI updates. Snapshot old targets
 * first; if a write fails, roll back attempted target writes in reverse order.
 */
static inline int
rc_wan_nvram_stage_param_group(
	struct rc_wan_nvram_param_stage *fields, unsigned int count,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value, rc_wan_nvram_set_fn set_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context)
{
	unsigned int i, j;
	int api_result, saved_errno, status, end_status;
	int set_status, rollback_failed;
	unsigned char attempted[16];

	if (!fields || count == 0 || count > sizeof(attempted) ||
	    !begin_transaction || !get_value || !set_value || !end_transaction)
		return EINVAL;
	memset(attempted, 0, sizeof(attempted));
	for (i = 0; i < count; ++i) {
		if (!fields[i].source_name || !fields[i].source_name[0] ||
		    !fields[i].target_name || !fields[i].target_name[0] ||
		    !fields[i].source_value || fields[i].source_value_size == 0 ||
		    !fields[i].previous_value || fields[i].previous_value_size == 0 ||
		    strcmp(fields[i].source_name, fields[i].target_name) == 0)
			return EINVAL;
		for (j = 0; j < i; ++j) {
			if (strcmp(fields[i].source_name, fields[j].source_name) == 0 ||
			    strcmp(fields[i].target_name, fields[j].target_name) == 0)
				return EINVAL;
		}
		fields[i].source_value[0] = '\0';
		fields[i].previous_value[0] = '\0';
		fields[i].previous_present = 0;
	}

	errno = 0;
	api_result = begin_transaction(context);
	saved_errno = errno;
	status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status != 0)
		goto done;

	/* Capture every source and prior destination before any write occurs. */
	for (i = 0; i < count; ++i) {
		char *value = NULL;
		int present;

		errno = 0;
		api_result = get_value(context, fields[i].source_name, &value);
		saved_errno = errno;
		status = rc_wan_nvram_read_status(api_result, saved_errno);
		if (status != 0)
			goto finish;
		if (api_result == 1 && !value) {
			status = EIO;
			goto finish;
		}
		present = (api_result == 1);
		status = rc_wan_nvram_copy_text(
			present ? value : "", fields[i].source_value,
			fields[i].source_value_size);
		if (status != 0)
			goto finish;

		value = NULL;
		errno = 0;
		api_result = get_value(context, fields[i].target_name, &value);
		saved_errno = errno;
		status = rc_wan_nvram_read_status(api_result, saved_errno);
		if (status != 0)
			goto finish;
		if (api_result == 1 && !value) {
			status = EIO;
			goto finish;
		}
		fields[i].previous_present = (api_result == 1);
		status = rc_wan_nvram_copy_text(
			fields[i].previous_present ? value : "",
			fields[i].previous_value, fields[i].previous_value_size);
		if (status != 0)
			goto finish;
	}

	for (i = 0; i < count; ++i) {
		attempted[i] = 1;
		errno = 0;
		set_status = set_value(context, fields[i].target_name,
				       fields[i].source_value, 1);
		saved_errno = errno;
		status = rc_wan_nvram_write_status(set_status, saved_errno);
		if (status != 0) {
			int primary_status = status;

			rollback_failed = 0;
			for (j = i + 1; j > 0; --j) {
				if (!attempted[j - 1])
					continue;
				errno = 0;
				set_status = set_value(
					context, fields[j - 1].target_name,
					fields[j - 1].previous_present ?
						fields[j - 1].previous_value : NULL, 1);
				if (rc_wan_nvram_write_status(
					set_status, errno) != 0)
					rollback_failed = 1;
			}
			status = rollback_failed ? EIO : primary_status;
			goto finish;
		}
	}

finish:
	errno = 0;
	api_result = end_transaction(context);
	saved_errno = errno;
	end_status = rc_wan_nvram_write_status(api_result, saved_errno);
	if (status == 0)
		status = end_status;

done:
	for (i = 0; i < count; ++i) {
		if (fields[i].source_value)
			memset(fields[i].source_value, 0,
			       fields[i].source_value_size);
		if (fields[i].previous_value)
			memset(fields[i].previous_value, 0,
			       fields[i].previous_value_size);
		fields[i].previous_present = 0;
	}
	memset(attempted, 0, sizeof(attempted));
	return status;
}

/*
 * Read an integer selector and its associated text from one NVRAM generation.
 * Parse only after the transaction closes; expose neither member if a read,
 * close or parse step fails.
 */
static inline int
rc_wan_nvram_copy_int_text_snapshot(
	const char *integer_param_name, const char *text_param_name,
	int *integer_value, char *text_value, size_t text_value_size,
	rc_wan_nvram_transaction_fn begin_transaction,
	rc_wan_nvram_get_fn get_value,
	rc_wan_nvram_transaction_fn end_transaction, void *context)
{
	char integer_text[32] = {0};
	const char *integer_texts[1];
	struct rc_wan_nvram_snapshot_field fields[2];
	int parsed_value, status;

	if (!integer_value || !text_value || text_value_size == 0)
		return EINVAL;
	*integer_value = 0;
	text_value[0] = '\0';
	if (!integer_param_name || !integer_param_name[0] ||
	    !text_param_name || !text_param_name[0])
		return EINVAL;

	fields[0].param_name = integer_param_name;
	fields[0].destination = integer_text;
	fields[0].destination_size = sizeof(integer_text);
	fields[1].param_name = text_param_name;
	fields[1].destination = text_value;
	fields[1].destination_size = text_value_size;
	status = rc_wan_nvram_copy_snapshot(
		fields, 2, begin_transaction, get_value, end_transaction, context);
	if (status != 0)
		return status;

	integer_texts[0] = integer_text;
	status = rc_wan_nvram_parse_int_snapshot(
		integer_texts, 1, &parsed_value);
	if (status != 0) {
		text_value[0] = '\0';
		return status;
	}
	*integer_value = parsed_value;
	return 0;
}
/* Preserve the bounded 0..3 action selector without collapsing read errors. */
static inline int
rc_wan_internet_loss_action_status(int read_status, int configured_action,
				  int *effective_action)
{
	if (!effective_action)
		return EINVAL;
	*effective_action = 0;
	if (read_status != 0)
		return read_status;
	if (configured_action >= 0 && configured_action <= 3)
		*effective_action = configured_action;
	return 0;
}
typedef int (*rc_wan_nvram_param_set_fn)(void *context,
					 const char *param_name);

/*
 * Copy a required configuration tuple in order. Stop at the first failure so
 * callers can prevent activation with a partially refreshed WAN snapshot.
 */
static inline int
rc_wan_nvram_set_required_params(const char *const *param_names,
				 unsigned int count,
				 rc_wan_nvram_param_set_fn set_param,
				 void *context)
{
	unsigned int i;
	int status;

	if ((!param_names && count != 0) || !set_param)
		return EINVAL;

	for (i = 0; i < count; ++i) {
		if (!param_names[i] || !param_names[i][0])
			return EINVAL;
		status = set_param(context, param_names[i]);
		if (status != 0)
			return status;
	}

	return 0;
}


static inline int
rc_wan_nvram_set_all_params(const char *const *param_names,
			    unsigned int count,
			    rc_wan_nvram_param_set_fn set_param,
			    void *context)
{
	unsigned int i;
	int status, first_status = 0;

	if ((!param_names && count != 0) || !set_param)
		return EINVAL;

	/* Validate the complete cleanup list before mutating any key. */
	for (i = 0; i < count; ++i) {
		if (!param_names[i] || !param_names[i][0])
			return EINVAL;
	}

	for (i = 0; i < count; ++i) {
		status = set_param(context, param_names[i]);
		if (first_status == 0 && status != 0)
			first_status = status;
	}

	return first_status;
}


struct rc_wan_nvram_value {
	const char *param_name;
	const char *value;
};

typedef int (*rc_wan_nvram_value_set_fn)(void *context,
					 const char *param_name,
					 const char *value);

/* Clear or seed a required runtime snapshot in order, stopping at first error. */
static inline int
rc_wan_nvram_set_required_values(const struct rc_wan_nvram_value *values,
				 unsigned int count,
				 rc_wan_nvram_value_set_fn set_value,
				 void *context)
{
	unsigned int i;
	int status;

	if ((!values && count != 0) || !set_value)
		return EINVAL;

	for (i = 0; i < count; ++i) {
		if (!values[i].param_name || !values[i].param_name[0] ||
		    !values[i].value)
			return EINVAL;
		status = set_value(context, values[i].param_name, values[i].value);
		if (status != 0)
			return status;
	}

	return 0;
}


/*
 * Publish the protocol marker before the active interface identity. If the
 * protocol write fails, do not publish an interface that would imply a usable
 * WAN configuration with stale protocol metadata.
 */
static inline int
rc_wan_nvram_publish_runtime_identity(rc_wan_nvram_value_set_fn set_value,
				      void *context, const char *protocol,
				      const char *ifname)
{
	static const char protocol_name[] = "proto_t";
	static const char ifname_name[] = "ifname_t";
	struct rc_wan_nvram_value values[2];

	if (!set_value || !protocol || !protocol[0] || !ifname || !ifname[0])
		return EINVAL;

	values[0].param_name = protocol_name;
	values[0].value = protocol;
	values[1].param_name = ifname_name;
	values[1].value = ifname;

	return rc_wan_nvram_set_required_values(
		values, (unsigned int)(sizeof(values) / sizeof(values[0])),
		set_value, context);
}


/*
 * Clear independent runtime fields even after one write fails. Teardown must
 * still discard every stale route/DNS field while reporting the first error.
 */
static inline int
rc_wan_nvram_set_all_values(const struct rc_wan_nvram_value *values,
			    unsigned int count,
			    rc_wan_nvram_value_set_fn set_value,
			    void *context)
{
	unsigned int i;
	int status, first_status = 0;

	if ((!values && count != 0) || !set_value)
		return EINVAL;
	for (i = 0; i < count; ++i) {
		if (!values[i].param_name || !values[i].param_name[0] ||
		    !values[i].value)
			return EINVAL;
	}
	for (i = 0; i < count; ++i) {
		status = set_value(context, values[i].param_name, values[i].value);
		if (first_status == 0 && status != 0)
			first_status = status;
	}
	return first_status;
}



/*
 * get_wan_ip4() returns INADDR_ANY for both a genuinely absent address and
 * checked NVRAM/interface lookup failures (the latter are carried in errno).
 * Keep those outcomes distinct before a PID 1 notification decides to skip
 * its Internet-detection refresh.
 */
static inline int
rc_wan_ip4_lookup_status(int lookup_status, int address_is_available,
			 int *available)
{
	if (!available)
		return EINVAL;
	*available = 0;
	if (lookup_status == EADDRNOTAVAIL)
		return 0;
	if (lookup_status != 0)
		return lookup_status > 0 ? lookup_status : EIO;
	if (address_is_available != 0 && address_is_available != 1)
		return EINVAL;
	*available = address_is_available;
	return 0;
}

#endif /* PADAVAN_WAN_NVRAM_STATUS_POLICY_H */
