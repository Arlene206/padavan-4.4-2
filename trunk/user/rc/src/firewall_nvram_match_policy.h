#ifndef PADAVAN_FIREWALL_NVRAM_MATCH_POLICY_H
#define PADAVAN_FIREWALL_NVRAM_MATCH_POLICY_H

#include <arpa/inet.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

/* A VPN subnet is passed to ip2class(), which cannot report inet_addr()
 * parse errors. Validate the entire NVRAM token before using it as an address. */
static inline int
firewall_nvram_ipv4_address_is_valid(const char *value)
{
	struct in_addr address;

	return value && inet_pton(AF_INET, value, &address) == 1;
}

/* nvram_get_checked(): 1=value present, 0=key absent, -1=read/backend error.
 * Missing values use the explicit legacy default; errors never become false. */
static inline int
firewall_nvram_match_status(int api_result, int saved_errno,
			    const char *value, const char *expected,
			    int missing_match, int *matches)
{
	if (!expected || !matches)
		return EINVAL;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0) {
		if (value)
			return EIO;
		*matches = missing_match != 0;
		return 0;
	}
	if (api_result != 1 || !value)
		return EIO;

	*matches = strcmp(value, expected) == 0;
	return 0;
}

/* Interpret the paired flags only after their shared NVRAM transaction closes.
 * Missing or non-"1" legacy values disable the respective feature. A failed
 * snapshot must install restrictive firewall defaults, never ACCEPT policies. */
static inline int
firewall_nvram_boot_enabled_snapshot_status(
	int snapshot_status, const char *firewall_value, const char *nat_value,
	int *firewall_enabled, int *nat_required)
{
	if (!firewall_enabled || !nat_required)
		return EINVAL;
	/* Backend and malformed-result failures keep INPUT/FORWARD on DROP. */
	*firewall_enabled = 1;
	*nat_required = 0;
	if (snapshot_status != 0)
		return snapshot_status > 0 ? snapshot_status : EIO;
	if (!firewall_value || !nat_value)
		return EIO;

	*firewall_enabled = (strcmp(firewall_value, "1") == 0);
	*nat_required = (strcmp(nat_value, "1") == 0);
	return 0;
}

/* Strict integer counterpart for numeric firewall modes such as macfilter. */
static inline int
firewall_nvram_int_status(int api_result, int saved_errno,
			  const char *value, int missing_value, int *number)
{
	char *end;
	long parsed;

	if (!number)
		return EINVAL;
	if (api_result < 0)
		return saved_errno > 0 ? saved_errno : EIO;
	if (api_result == 0) {
		if (value)
			return EIO;
		*number = missing_value;
		return 0;
	}
	if (api_result != 1 || !value || !value[0])
		return EIO;

	errno = 0;
	parsed = strtol(value, &end, 10);
	if (errno == ERANGE || parsed < INT_MIN || parsed > INT_MAX)
		return ERANGE;
	if (errno != 0)
		return errno;
	if (end == value || *end != '\0')
		return EINVAL;

	*number = (int)parsed;
	return 0;
}

/* Checked counterpart of legacy nvram_invmatch(key, "0"): an absent
 * value remains enabled, while backend/close and malformed-result errors
 * are propagated instead of being mistaken for an enabled setting. */
static inline int
firewall_nvram_not_zero_status(int api_result, int saved_errno,
                               const char *value, int missing_enabled,
                               int *enabled)
{
    int matches_zero, status;

    if (!enabled)
        return EINVAL;
    status = firewall_nvram_match_status(api_result, saved_errno,
                                         value, "0",
                                         missing_enabled ? 0 : 1,
                                         &matches_zero);
    if (status != 0)
        return status;

    *enabled = !matches_zero;
    return 0;
}

/* Classify nvram_get_checked() results without converting an ioctl/close
 * failure into a legacy empty-string value. Missing keys remain valid. */
static inline int
firewall_nvram_read_status(int api_result, int saved_errno, const char *value)
{
    if (api_result < 0)
        return saved_errno ? saved_errno : EIO;
    if (api_result == 0)
        return value ? EIO : 0;
    if (api_result != 1 || !value)
        return EIO;
    return 0;
}

/* The PPPoE manual-interface selector also changes which WAN path receives
 * generated firewall rules. Preserve a failed checked integer read instead
 * of interpreting it as the legacy disabled default. */
static inline int
firewall_nvram_pppoe_man_status(int read_status, int configured_value,
                                int *enabled)
{
    if (!enabled)
        return EINVAL;
    if (read_status != 0)
        return read_status > 0 ? read_status : EIO;
    *enabled = configured_value > 0;
    return 0;
}

/* A firewall protocol is a rule-selection input, not an optional display
 * value. Preserve the checked reader error and reject an invalid legacy result
 * before any firewall rules or host networking state are changed. */
static inline int
firewall_nvram_wan_proto_status(int read_status, int read_value,
                                int *wan_proto)
{
    if (!wan_proto)
        return EINVAL;
    if (read_status != 0)
        return read_status > 0 ? read_status : EIO;
    if (read_value < 0)
        return EINVAL;
    *wan_proto = read_value;
    return 0;
}

/* Resolve checked NVRAM strings while keeping a missing key distinct from
 * transport errors. Missing keys retain the legacy empty-string behavior. */
static inline int
firewall_nvram_string_value_status(int api_result, int saved_errno,
                                   const char *value,
                                   const char **resolved_value)
{
    int status;

    if (!resolved_value)
        return EINVAL;
    *resolved_value = NULL;

    status = firewall_nvram_read_status(api_result, saved_errno, value);
    if (status != 0)
        return status;

    *resolved_value = api_result == 0 ? "" : value;
    return 0;
}

/* Derive all firewall log flags from one checked value so a concurrent NVRAM
 * update cannot produce a combination that was never configured. */
static inline int
firewall_nvram_log_mode_status(int api_result, int saved_errno,
                               const char *value, int *accept,
                               int *drop, int *both)
{
    const char *resolved_value;
    int status;

    if (!accept || !drop || !both)
        return EINVAL;

    status = firewall_nvram_string_value_status(
        api_result, saved_errno, value, &resolved_value);
    if (status != 0)
        return status;

    *accept = strcmp(resolved_value, "accept") == 0;
    *drop = strcmp(resolved_value, "drop") == 0;
    *both = strcmp(resolved_value, "both") == 0;
    return 0;
}

/* Copy a checked string while the shared NVRAM cache pointer is still valid.
 * A missing key retains the empty-string default; read failures and truncation
 * remain distinguishable from a genuinely empty setting. */
static inline int
firewall_nvram_copy_string_status(int api_result, int saved_errno,
                                  const char *value, char *destination,
                                  size_t destination_size)
{
    const char *source;
    size_t length;
    int status;

    if (!destination || destination_size == 0)
        return EINVAL;
    destination[0] = '\0';

    status = firewall_nvram_read_status(api_result, saved_errno, value);
    if (status != 0)
        return status;

    source = (api_result == 0) ? "" : value;
    length = strlen(source);
    if (length >= destination_size)
        return ENAMETOOLONG;

    memcpy(destination, source, length + 1);
    return 0;
}

/* Copy an optional IPv4 NVRAM value without losing backend errors. Missing
 * or overlong values remain disabled, matching the legacy DMZ address gate. */
static inline int
firewall_nvram_optional_ipv4_copy_status(int api_result, int saved_errno,
					 const char *value, char *destination,
					 size_t destination_size)
{
	int status;
	size_t value_length;

	if (!destination || destination_size == 0)
		return EINVAL;
	destination[0] = '\0';

	status = firewall_nvram_read_status(api_result, saved_errno, value);
	if (status != 0 || api_result == 0)
		return status;

	value_length = strlen(value);
	if (value_length >= destination_size)
		return 0;
	memcpy(destination, value, value_length + 1);
	return 0;
}

/* Accept only the exact protocol tokens emitted by the VTS UI. */
static inline const char *
firewall_vts_protocol_name(const char *value)
{
    if (!value)
        return NULL;
    if (!strcasecmp(value, "Both"))
        return "both";
    if (!strcasecmp(value, "TCP"))
        return "tcp";
    if (!strcasecmp(value, "UDP"))
        return "udp";
    if (!strcasecmp(value, "OTHER"))
        return "other";
    return "tcp";
}
#endif /* PADAVAN_FIREWALL_NVRAM_MATCH_POLICY_H */
